
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

#include "FreeRTOS.h"
#include "task.h"

#include "lwip/sockets.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"

#include "wifi_config.h"
#include "web_server.h"
#include "web_page.h"
#include "fall_status.h"
#include "event_log.h"
#include <sys/time.h>

#define HTTP_PORT 80


void web_server_print_address(void)
{
    const struct netif *network = netif_default;

    if (network != NULL && !ip4_addr_isany_val(*netif_ip4_addr(network)))
    {
        printf("Website: http://%s\n",
               ip4addr_ntoa(netif_ip4_addr(network)));
    }
    else
    {
        printf("Website not available yet (no Wi-Fi connection).\n");
    }
}

// Send all response bytes.
static bool send_all(int client, const void *data, size_t length)
{
    const unsigned char *ptr = (const unsigned char *)data;

    while (length > 0)
    {
        int sent = lwip_send(client, ptr, length, 0);

        if (sent <= 0)
        {
            return false;
        }

        ptr += sent;
        length -= (size_t)sent;
    }

    return true;
}

// Send an HTTP response.
static void send_response(
    int client,
    const char *content_type,
    const void *body,
    size_t body_length
)
{
    char header[256];

    int header_length = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %u\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n"
        "\r\n",
        content_type,
        (unsigned int)body_length
    );

    if (header_length < 0 ||
        header_length >= (int)sizeof(header))
    {
        return;
    }

    if (send_all(client, header, (size_t)header_length))
    {
        send_all(client, body, body_length);
    }
}

// Handle an incoming HTTP request.
static void handle_client(int client)
{
    char request[512];

    int received = lwip_recv(
        client,
        request,
        sizeof(request) - 1,
        0
    );

    if (received <= 0)
    {
        return;
    }

    request[received] = '\0';

    if (strncmp(request, "GET /status ", 12) == 0)
    {
        fall_status_t status = fall_status_get();

        bool countdown_active = false;
        uint32_t remaining_ms = 0;

        fall_countdown_get(&countdown_active, &remaining_ms);

        const char *state;
        const char *source;

        if (status == FALL_STATUS_FALL)
        {
            state = "fall";
            source = "fall";
        }
        else if (status == FALL_STATUS_MANUAL)
        {
            state = "manual";
            source = "manual";
        }
        else if (countdown_active)
        {
            state = "countdown";
            source = "fall";
        }
        else
        {
            state = "normal";
            source = "none";
        }

        bool fall_detected = (status != FALL_STATUS_NONE);

        char json[160];

        int length = snprintf(
            json,
            sizeof(json),
            "{\"fall_detected\":%s,"
            "\"source\":\"%s\","
            "\"state\":\"%s\","
            "\"remaining_ms\":%lu}",
            fall_detected ? "true" : "false",
            source,
            state,
            (unsigned long)remaining_ms
        );

        if (length > 0 && length < (int)sizeof(json))
        {
            send_response(
                client,
                "application/json",
                json,
                (size_t)length
            );
        }
    }
    else if (strncmp(request, "GET /events ", 12) == 0)
    {
        char json[1024];
        size_t length = event_log_json(json, sizeof(json));

        if (length > 0)
        {
            send_response(
                client,
                "application/json",
                json,
                length
            );
        }
    }
    else if (
        strncmp(request, "GET / ", 6) == 0 ||
        strncmp(request, "GET /index.html ", 16) == 0
    )
    {
        send_response(
            client,
            "text/html; charset=utf-8",
            WEB_PAGE,
            WEB_PAGE_LEN
        );
    }
    else
    {
        const char *message = "404 Not Found";

        const char *response =
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Length: 13\r\n"
            "Connection: close\r\n"
            "\r\n"
            "404 Not Found";

        (void)message;
        send_all(client, response, strlen(response));
    }
}

// FreeRTOS Web Server Task.
void web_server_task(void *params)
{
    (void)params;

    printf("Initializing Wi-Fi...\n");

    if (cyw43_arch_init() != 0)
    {
        printf("Wi-Fi initialization failed.\n");
        vTaskDelete(NULL);
        return;
    }

    cyw43_arch_enable_sta_mode();

    printf("Connecting to Wi-Fi...\n");

    int result = cyw43_arch_wifi_connect_timeout_ms(
        WIFI_SSID,
        WIFI_PASSWORD,
        CYW43_AUTH_WPA2_AES_PSK,
        30000
    );

    if (result != 0)
    {
        printf("Wi-Fi connection failed: %d\n", result);
        cyw43_arch_deinit();
        vTaskDelete(NULL);
        return;
    }

    printf("Wi-Fi connected.\n");

    web_server_print_address();

    int server = lwip_socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (server < 0)
    {
        printf("Socket creation failed.\n");
        vTaskDelete(NULL);
        return;
    }

    struct sockaddr_in address = {0};

    address.sin_family = AF_INET;
    address.sin_port = PP_HTONS(HTTP_PORT);
    address.sin_addr.s_addr = PP_HTONL(INADDR_ANY);

    if (lwip_bind(
        server,
        (struct sockaddr *)&address,
        sizeof(address)
    ) < 0)
    {
        printf("Socket bind failed.\n");
        lwip_close(server);
        vTaskDelete(NULL);
        return;
    }

    if (lwip_listen(server, 4) < 0)
    {
        printf("Socket listen failed.\n");
        lwip_close(server);
        vTaskDelete(NULL);
        return;
    }

    printf("HTTP Server started on port 80.\n");

    while (1)
    {
        int client = lwip_accept(server, NULL, NULL);

        if (client >= 0)
        {
             // Give up on silent connections after 2 s
            struct timeval timeout = { .tv_sec = 2, .tv_usec = 0 };
            lwip_setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
            handle_client(client);
            lwip_close(client);
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

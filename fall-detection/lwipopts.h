
#ifndef LWIPOPTS_H
#define LWIPOPTS_H

// FreeRTOS integration
#define NO_SYS                          0
#define SYS_LIGHTWEIGHT_PROT            1

// Memory configuration
#define MEM_ALIGNMENT                   4
#define MEM_SIZE                        16000

#define MEMP_NUM_TCP_PCB                10
#define MEMP_NUM_TCP_PCB_LISTEN         4
#define MEMP_NUM_TCP_SEG                32

// Network protocols
#define LWIP_ARP                        1
#define LWIP_ETHERNET                   1
#define LWIP_ICMP                       1
#define LWIP_DHCP                       1
#define LWIP_DNS                        1
#define LWIP_TCP                        1
#define LWIP_UDP                        1

// TCP configuration
#define TCP_MSS                         1460
#define TCP_WND                         (4 * TCP_MSS)
#define TCP_SND_BUF                     (4 * TCP_MSS)

// Network interface
#define LWIP_NETIF_STATUS_CALLBACK      1
#define LWIP_NETIF_LINK_CALLBACK        1

// FreeRTOS thread settings
#define TCPIP_THREAD_STACKSIZE          1024
#define TCPIP_THREAD_PRIO               3

#define DEFAULT_THREAD_STACKSIZE        1024
#define DEFAULT_THREAD_PRIO             3

// Sequential API
#define LWIP_NETCONN                     1
#define LWIP_SOCKET                      1
#define LWIP_SO_RCVTIMEO                 1

// Use the system-provided timeval structure
#define LWIP_TIMEVAL_PRIVATE 0

// Statistics
#define LWIP_STATS                       0

// Message queue sizes (the default of 0 crashes with FreeRTOS)
#define TCPIP_MBOX_SIZE                 8
#define DEFAULT_TCP_RECVMBOX_SIZE       8
#define DEFAULT_UDP_RECVMBOX_SIZE       8
#define DEFAULT_RAW_RECVMBOX_SIZE       8
#define DEFAULT_ACCEPTMBOX_SIZE         8

#endif

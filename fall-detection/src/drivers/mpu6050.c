
#include "mpu6050.h"

#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include <stdio.h>

// I2C configuration
#define I2C_PORT       i2c0
#define I2C_SDA        4
#define I2C_SCL        5
#define I2C_FREQUENCY  100000

// MPU-6050 configuration
#define MPU6050_ADDR       0x68

// MPU-6050 registers
#define REG_SMPLRT_DIV     0x19
#define REG_CONFIG         0x1A
#define REG_GYRO_CONFIG    0x1B
#define REG_ACCEL_CONFIG   0x1C
#define REG_ACCEL_CONFIG2  0x1D
#define REG_ACCEL_XOUT_H   0x3B
#define REG_PWR_MGMT_1     0x6B
#define REG_WHO_AM_I       0x75


// --------------------------------------------------
// Private helper functions
// --------------------------------------------------

static bool write_register(uint8_t reg, uint8_t value)
{
    uint8_t buffer[2] = {reg, value};

    int ret = i2c_write_blocking(
        I2C_PORT,
        MPU6050_ADDR,
        buffer,
        2,
        false
    );

    return ret == 2;
}


static bool read_registers(uint8_t reg, uint8_t *buffer, uint8_t length)
{
    // Select register
    int ret = i2c_write_blocking(
        I2C_PORT,
        MPU6050_ADDR,
        &reg,
        1,
        true
    );

    if (ret != 1)
        return false;

    // Read register contents
    ret = i2c_read_blocking(
        I2C_PORT,
        MPU6050_ADDR,
        buffer,
        length,
        false
    );

    return ret == length;
}


// --------------------------------------------------
// Public functions
// --------------------------------------------------

/*bool mpu6050_init(void)
{
    // Initialize I2C
    i2c_init(I2C_PORT, I2C_FREQUENCY);

    // Configure GPIO pins for I2C
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);

    // Enable pull-ups
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    // Small delay after initialization
    sleep_ms(100);

    // Check sensor identity
    uint8_t identity;

    if (!read_registers(REG_WHO_AM_I, &identity, 1))
        return false;

    if (identity != 0x68)
        return false;

    // Wake up MPU-6050
    if (!write_register(REG_PWR_MGMT_1, 0x00))
        return false;

    sleep_ms(100);

    // Configure digital low-pass filter
    // DLPF_CFG = 3
    if (!write_register(REG_CONFIG, 0x03))
        return false;

    // Sample rate divider = 9
    // 1000 Hz / (1 + 9) = 100 Hz
    if (!write_register(REG_SMPLRT_DIV, 0x09))
        return false;

    // Gyroscope: +/- 250 degrees/s
    if (!write_register(REG_GYRO_CONFIG, 0x00))
        return false;

    // Accelerometer: +/- 2g
    if (!write_register(REG_ACCEL_CONFIG, 0x00))
        return false;

    return true;
}*/


bool mpu6050_init(void)
{
    printf("Initializing I2C...\n");

    i2c_init(i2c0, 100 * 1000);

    gpio_set_function(4, GPIO_FUNC_I2C);
    gpio_set_function(5, GPIO_FUNC_I2C);

    gpio_pull_up(4);
    gpio_pull_up(5);

    printf("Checking MPU-6050 address...\n");

    uint8_t reg = 0x75;
    uint8_t who_am_i = 0;

    int result = i2c_write_blocking(
        i2c0, 0x68, &reg, 1, true
    );

    printf("Register address write result: %d\n", result);

    result = i2c_read_blocking(
        i2c0, 0x68, &who_am_i, 1, false
    );

    printf("Register read result: %d\n", result);
    printf("WHO_AM_I: 0x%02X\n", who_am_i);

    if (result != 1 || (who_am_i != 0x68 && who_am_i != 0x70)) {
        printf("Unknown MPU sensor!\n");
        return false;
    }

    if (who_am_i == 0x68) {
        printf("MPU-6050 detected!\n");
    }
    else {
        printf("MPU-6500-compatible sensor detected!\n");
    }

    // Wake up sensor (clear SLEEP bit)
    if (!write_register(REG_PWR_MGMT_1, 0x00)) {
        printf("ERROR: Failed to wake up MPU sensor!\n");
        return false;
    }
    sleep_ms(100);

    // Configure digital low-pass filter (DLPF_CFG = 3)
    if (!write_register(REG_CONFIG, 0x03)) {
        return false;
    }

    // MPU-6500 uses ACCEL_CONFIG2 (0x1D) for accelerometer DLPF (~41 Hz)
    if (who_am_i == 0x70) {
        if (!write_register(REG_ACCEL_CONFIG2, 0x03)) {
            return false;
        }
    }

    // Sample rate divider: 1000 Hz / (1 + 19) = 50 Hz
    if (!write_register(REG_SMPLRT_DIV, 19)) {
        return false;
    }

    // Gyroscope: +/- 500 deg/s (65.5 LSB/(deg/s))
    if (!write_register(REG_GYRO_CONFIG, 0x08)) {
        return false;
    }

    // Accelerometer: +/- 8g (4096 LSB/g)
    if (!write_register(REG_ACCEL_CONFIG, 0x10)) {
        return false;
    }
    return true;
}


bool mpu6050_read(mpu6050_data_t *data)
{
    if (data == NULL)
        return false;

    uint8_t buffer[14];

    // Read 14 bytes starting at ACCEL_XOUT_H
    if (!read_registers(REG_ACCEL_XOUT_H, buffer, 14))
        return false;

    // Convert bytes to signed 16-bit values
    data->accel_x = (int16_t)((buffer[0] << 8) | buffer[1]);
    data->accel_y = (int16_t)((buffer[2] << 8) | buffer[3]);
    data->accel_z = (int16_t)((buffer[4] << 8) | buffer[5]);

    data->temperature = (int16_t)((buffer[6] << 8) | buffer[7]);

    data->gyro_x = (int16_t)((buffer[8] << 8) | buffer[9]);
    data->gyro_y = (int16_t)((buffer[10] << 8) | buffer[11]);
    data->gyro_z = (int16_t)((buffer[12] << 8) | buffer[13]);

    return true;
}

void i2c_diagnostic(void)
{
    uint8_t reg = 0x75;
    uint8_t value = 0;

    printf("\n--- I2C SCAN ---\n");

    for (uint8_t addr = 0x08; addr < 0x78; addr++)
    {
        if (i2c_write_blocking(i2c0, addr, &reg, 1, true) >= 0)
        {
            printf("Device found at 0x%02X\n", addr);
        }
    }

    printf("\n--- WHO_AM_I ---\n");

    i2c_write_blocking(i2c0, 0x68, &reg, 1, true);
    i2c_read_blocking(i2c0, 0x68, &value, 1, false);

    printf("Identity register: 0x%02X\n", value);

    printf("\n--- WHO_AM_I REPEATED READ ---\n");

    for (int i = 0; i < 10; i++)
    {
        uint8_t reg = 0x75;
        uint8_t value = 0;

        int write_result = i2c_write_blocking(
            i2c0, 0x68, &reg, 1, true
        );

        int read_result = i2c_read_blocking(
            i2c0, 0x68, &value, 1, false
        );

        printf("Read %d: write=%d, read=%d, value=0x%02X\n",
            i + 1, write_result, read_result, value);

        sleep_ms(100);
    }
    reg = 0x6B;
    value = 0;

    i2c_write_blocking(i2c0, 0x68, &reg, 1, true);
    i2c_read_blocking(i2c0, 0x68, &value, 1, false);

    printf("PWR_MGMT_1: 0x%02X\n", value);
}
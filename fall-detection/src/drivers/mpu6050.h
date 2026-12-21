#ifndef MPU6050_H
#define MPU6050_H

#include <stdint.h>
#include <stdbool.h>

// MPU-6050 measurement data
typedef struct
{
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;

    int16_t temperature;

    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;

} mpu6050_data_t;

// Initialize I2C and the MPU-6050
bool mpu6050_init(void);

// Read all sensor measurements
bool mpu6050_read(mpu6050_data_t *data);

// Diagnose i2c communication
void i2c_diagnostic(void);

#endif

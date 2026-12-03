#ifndef I2C_STATUS_H
#define I2C_STATUS_H
typedef enum {
    I2C_OK = 0, 
    I2C_BAD_ARG = -1, 
    I2C_TIMEOUT = -2, 
    I2C_NACK = -3,
    I2C_BUS = -4, 
    I2C_BAD_ID = -5, 
    I2C_BUSY = -6, 
    I2C_CAPTURE_ERROR = -7
} I2C_STATUS;
#endif
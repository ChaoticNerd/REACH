#include "I2C.h"
#include "../include/stm32f407xx.h"
#include <stdbool.h>

// CANNOT fully test without SPI to see values
// determine what port to connect MPU to. can be any unneeded port

#define ACCEL_LSB_0_VALUE		(16384.0) 
#define ACCEL_LSB_1_VALUE		(8192.0)
#define ACCEL_LSB_2_VALUE		(4096.0)
#define ACCEL_LSB_3_VALUE		(2048.0)

#define GYRO_LSB_0_VALUE		(131.0)
#define GYRO_LSB_1_VALUE		(65.5)
#define GYRO_LSB_2_VALUE		(32.8)
#define GYRO_LSB_3_VALUE		(16.4)

void MPU6050_init(void) {

    // CANNOT fully test without SPI to see values

    uint8_t ret;

    // check ID with receive, drive power to port LOW
    ret = I2C_Receive(MPU6050_ADDR_AD0_LOW, WHO_AM_I); // select address, request component address
    // check if address is correct
    if (ret != MPU6050_ADDR_AD0_LOW) {
        // ADD SPI DATA TRANSMIT TO CONFIRM HERE
        return;
    }

    // reset module with transmit
    ret = I2C_Transmit(MPU6050_ADDR_AD0_LOW, PWR_MGMT_1, PWR_DEVICE_RESET);
    // RESET COMPLETE if ret = 0
    /*if (ret != 0) {
        // send SPI warning
        // no return? or maybe change it to try again (while ret != 0)?
    }
    else {
        // send SPI confirmation
    }*/

    // wake up sensor and set clock source with transmit
    ret = I2C_Transmit(MPU6050_ADDR_AD0_LOW, PWR_MGMT_1, PWR_CLK_SEL_INTERNAL);
    // TRANSMIT COMPLETE if ret = 0
    /*if (ret != 0) {
        // send SPI warning
        // no return? or maybe change it to try again (while ret != 0)?
    }
    else {
        // send SPI confirmation
    }*/

    // change DATA RATE? make it faster with more samples?
    // set data rate with transmit
    ret = I2C_Transmit(MPU6050_ADDR_AD0_LOW, SMPLRT_DIV, SMPLRT_DIV_8);
    // TRANSMIT COMPLETE if ret = 0
    /*if (ret != 0) {
        // send SPI warning
        // no return? or maybe change it to try again (while ret != 0)?
    }
    else {
        // send SPI confirmation
    }*/

    // set configuration with transmit
    ret = I2C_Transmit(MPU6050_ADDR_AD0_LOW, CONFIG, CONFIG_DFPL_0);
    // TRANSMIT COMPLETE if ret = 0
    /*if (ret != 0) {
        // send SPI warning
        // no return? or maybe change it to try again (while ret != 0)?
    }
    else {
        // send SPI confirmation
    }*/

    // change CONFIG? maybe make it more precise (think)
    // set accel configuration with transmit
    ret = I2C_Transmit(MPU6050_ADDR_AD0_LOW, ACCEL_CONFIG, ACCEL_AFS_SEL_0);
    // TRANSMIT COMPLETE if ret = 0
    /*if (ret != 0) {
        // send SPI warning
        // no return? or maybe change it to try again (while ret != 0)?
    }
    else {
        // send SPI confirmation
    }*/

    // set gyro configuration with transmit
    ret = I2C_Transmit(MPU6050_ADDR_AD0_LOW, GYRO_CONFIG, GYRO_FS_SEL_0);
    // TRANSMIT COMPLETE if ret = 0
    /*if (ret != 0) {
        // send SPI warning
        // no return? or maybe change it to try again (while ret != 0)?
    }
    else {
        // send SPI confirmation
    }*/
}

// make a function for checking ret? seems repetitive
// like send MPU CONFIGURATION SUCCESSFUL

void MPU6050_GetAccel(MPU6050_ACCEL_t* Current_Accel) {

    // define variables to receive accel values
    uint8_t ACCEL_xH, ACCEL_xL, ACCEL_yH, ACCEL_yL, ACCEL_zH, ACCEL_zL;
    
    // receive 8-bit values (total value per axis is 16-bit)
    ACCEL_xH = I2C_Receive(MPU6050_ADDR_AD0_LOW, ACCEL_XOUT_H);
    ACCEL_xL = I2C_Receive(MPU6050_ADDR_AD0_LOW, ACCEL_XOUT_L);
    ACCEL_yH = I2C_Receive(MPU6050_ADDR_AD0_LOW, ACCEL_YOUT_H);
    ACCEL_yL = I2C_Receive(MPU6050_ADDR_AD0_LOW, ACCEL_YOUT_L);
    ACCEL_zH = I2C_Receive(MPU6050_ADDR_AD0_LOW, ACCEL_ZOUT_H);
    ACCEL_zL = I2C_Receive(MPU6050_ADDR_AD0_LOW, ACCEL_ZOUT_L);

    // concatenate values and put into struct
    Current_Accel->Ax_RAW = (ACCEL_xH << 8) | ACCEL_xL;
    Current_Accel->Ay_RAW = (ACCEL_yH << 8) | ACCEL_yL;
    Current_Accel->Az_RAW = (ACCEL_zH << 8) | ACCEL_zL;

}

void MPU6050_GetAccel(MPU6050_GYRO_t* Current_Gyro) {

    // define variables to receive gyro values
    uint8_t GYRO_xH, GYRO_xL, GYRO_yH, GYRO_yL, GYRO_zH, GYRO_zL;
    
    GYRO_xH = I2C_Receive(MPU6050_ADDR_AD0_LOW, GYRO_XOUT_H);
    GYRO_xL = I2C_Receive(MPU6050_ADDR_AD0_LOW, GYRO_XOUT_L);
    GYRO_yH = I2C_Receive(MPU6050_ADDR_AD0_LOW, GYRO_YOUT_H);
    GYRO_yL = I2C_Receive(MPU6050_ADDR_AD0_LOW, GYRO_YOUT_L);
    GYRO_zH = I2C_Receive(MPU6050_ADDR_AD0_LOW, GYRO_ZOUT_H);
    GYRO_zL = I2C_Receive(MPU6050_ADDR_AD0_LOW, GYRO_ZOUT_L);

    // receive 8-bit values (total value per axis is 16-bit)
    Current_Gyro->Ax_RAW = (GYRO_xH << 8) | GYRO_xL;
    Current_Gyro->Ay_RAW = (GYRO_yH << 8) | GYRO_yL;
    Current_Gyro->Az_RAW = (GYRO_zH << 8) | GYRO_zL;

}

void MPU6050_ProcessAccel(MPU6050_ACCEL_t* Current_Accel) {
    char sensitivity = ((I2C_Receive(MPU6050_ADDR_AD0_LOW, ACCEL_CONFIG) >> 3) & 0x03); // get accel sensitivity
    float AFS_SEL;

    // use sensitivity to determine sensitivity value
    switch(sensitivity) {
        case 0:
		AFS_SEL = ACCEL_LSB_0_VALUE;
		break;
	case 1:
		AFS_SEL = ACCEL_LSB_1_VALUE;
		break;
	case 2:
		AFS_SEL = ACCEL_LSB_2_VALUE;
		break;
	case 3:
		AFS_SEL = ACCEL_LSB_3_VALUE;
		break;
	}
    
    // adjust raw value by sensitivty
    Current_Accel->Ax = (float)Current_Accel->Ax_RAW/AFS_SEL;
	Current_Accel->Ay = (float)Current_Accel->Ay_RAW/AFS_SEL;
	Current_Accel->Az = (float)Current_Accel->Az_RAW/AFS_SEL;

}

void MPU6050_ProcessGyro(MPU6050_GYRO_t* Current_Gyro) {

    char sensitivity = ((I2C_Receive(MPU6050_ADDR_AD0_LOW, GYRO_CONFIG) >> 3) & 0x03); // get gyro sensitivity
    float FS_SEL;

    // use sensitivity to determine sensitivity value
    switch(sensitivity) {
        case 0:
		FS_SEL = GYRO_LSB_0_VALUE;
		break;
	case 1:
		FS_SEL = GYRO_LSB_1_VALUE;
		break;
	case 2:
		FS_SEL = GYRO_LSB_2_VALUE;
		break;
	case 3:
		FS_SEL = GYRO_LSB_3_VALUE;
		break;
	}
    
    // adjust raw value by sensitivty
    Current_Gyro->Ax = (float)Current_Gyro->Ax_RAW/FS_SEL;
	Current_Gyro->Ay = (float)Current_Gyro->Ay_RAW/FS_SEL;
	Current_Gyro->Az = (float)Current_Gyro->Az_RAW/FS_SEL;

}


void MPU6050_Get_Angle(MPU6050_ACCEL_t* Accel_Instance, MPU6050_GYRO_t* Gyro_Instance, MPU6050_ANGLE_t* Angle_Instance){
    // Caculate angle using acceleration
	// Use RAD_TO_DEGREE_CONV macro to convert radian to degree
	Angle_Instance->ArX = atan2f(Accel_Instance->Ax, sqrtf(Accel_Instance->Ay * Accel_Instance->Ay + Accel_Instance->Az * Accel_Instance->Az)) *  RAD_TO_DEGREE_CONV;
	Angle_Instance->ArY = atan2f(Accel_Instance->Ay, sqrtf(Accel_Instance->Ax * Accel_Instance->Ax + Accel_Instance->Az * Accel_Instance->Az)) *  RAD_TO_DEGREE_CONV;
	Angle_Instance->ArZ = atan2f(sqrtf(Accel_Instance->Ax * Accel_Instance->Ax + Accel_Instance->Ay * Accel_Instance->Ay), Accel_Instance->Az) *  RAD_TO_DEGREE_CONV;

}

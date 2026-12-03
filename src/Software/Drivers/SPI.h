#ifndef SPI_H
#define SPI_H
#include <stdint.h>


void SPI_init(void);
void SPI_Transmit(uint16_t data);
uint16_t SPI_Receive(void);
#endif
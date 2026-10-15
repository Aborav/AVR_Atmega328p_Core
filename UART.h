#ifndef UART_H_
#define UART_H_

#include <avr/io.h>
#include <stdbool.h>
#include <stdint.h>

void UART_Init(uint32_t baudrate);
void UART_Deinit(void);
void UART_Write(uint8_t data);
bool UART_Available(void);
uint8_t UART_Read(void);
void UART_WriteStr(const char *str);
void UART_WriteInt(int num);

#endif
#include "UART.h"

////////////////////////////////////////////////////////////////////////////////////////////
/// @brief init of UART perephery
/// @param baudrate
void UART_Init(uint32_t baudrate) {
    uint16_t speed = (F_CPU / (8L * baudrate)) - 1;
    UBRR0 = speed;
    UCSR0A = (1 << U2X0);
    UCSR0B = (1 << TXEN0) | (1 << RXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}
////////////////////////////////////////////////////////////////////////////////////////////
/// @brief deinit UART perephery
void UART_Deinit(void) { UCSR0B = 0; }
////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////
/// @brief send one byte to UART
/// @param data
void UART_Write(uint8_t data) {
    while (!(UCSR0A & (1 << UDRE0))) {
    };
    UDR0 = data;
}
////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////
/// @brief check readyness
/// @return 1-redy, 0- not ready
bool UART_Available(void) { return (UCSR0A & (1 << RXC0)); }
////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////
/// @brief read data from UART
/// @return byte of data
uint8_t UART_Read(void) {
    uint8_t data = UDR0;
    return data;
}
////////////////////////////////////////////////////////////////////////////////////////////
/// @brief send string to UART untill '\0'
/// @param string ptr
void UART_WriteStr(const char *str) {
    if (!str) {
        return;
    }

    while (*str) {
        UART_Write(*str++);
    };
}
////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////
/// @brief send int16_t to UART
/// @param number
void UART_WriteInt(int num) {
    char str[8];         // create array for PrintStr, quantity of numbers+"\0"
    char *str_ptr = str; ///< create ptr to scroll array
    uint16_t div_buf;    // buffer to hold digit for division
    uint16_t div_mask[] = {1, 10, 100, 1000,
                           10000}; ///< in order not to use POW function
    uint8_t clear_flag = 1;        ///< clear zeros flag

    if (num < 0) {
        num *= -1;
        *str_ptr++ = '-';
    }

    for (uint8_t i = 4; i > 0; i--) {
        div_buf =
            (num / div_mask[i]); ///< extract one by one digits from input var
        num -= (div_buf)*div_mask[i]; ///< remove pow in num
        if (div_buf > 0) {
            clear_flag = 0; ///< wait untill num starts
        }
        if (clear_flag == 0) {

            *str_ptr++ = div_buf + '0';
        }
    }
    *str_ptr++ = num + '0'; ///< last digit
    *str_ptr++ = '\0';      // add end of string to finish printing in PrintStr
                            // function

    // UART_Itoa(num,str);
    UART_WriteStr(str); ///< flush it to UART
}
////////////////////////////////////////////////////////////////////////////////////////////
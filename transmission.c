/** @file transmission.c
    @author Archie O'Sullivan (aos33), Andre Liswoyo (ali133)
    @date 17 October 2025
    @brief Transmitting data support
*/


#include "transmission.h"
#include "ir_uart.h"
#include <stdint.h>
#include <stdbool.h>

/*
Verify the checksum of some data
*/
static uint8_t power(uint8_t base, uint8_t exponent)
{
    uint8_t value = 1;
    for (uint8_t i = 0; i < exponent; i++) {
        value = value * base;
    }
    return value;
}


/*
Takes some data and adds a variable length checksum to the end. 
*/
static void add_checksum(uint8_t* data, uint8_t sum_len)
{
    uint8_t checksum = *data % power(2, sum_len);
    *data = (*data << sum_len) | checksum;
}


/*
Verify the checksum of some data
*/
static bool verify_checksum(uint8_t data_with_checksum, uint8_t sum_len)
{
    uint8_t mask = 0xF;
    uint8_t data = data_with_checksum >> sum_len;
    uint8_t checksum = data_with_checksum & mask;
    return (checksum == (data % power(2, sum_len)));
}

/*
Add a checksum and transmit some data.
*/
void transmit_byte(uint8_t data, uint8_t sum_len)
{
    add_checksum(&data, sum_len);
    ir_uart_putc(data);
}

/*
Recieve and return some data and verify the checksum
*/
uint8_t receive_byte(uint8_t sum_len)
{
    if(ir_uart_read_ready_p()) {
        uint8_t packet = ir_uart_getc();
        // Verify then remove checksum.
        if(verify_checksum(packet, sum_len)) {
            return packet >> sum_len;
        }
    }
    return 0xFF; 
}
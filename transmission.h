/** @file transmission.h
    @author Archie O'Sullivan (aos33), Andre Liswoyo (ali133)
    @date 17 October 2025
    @brief Transmitting data support
*/


#ifndef TRANSMISSION_H
#define TRANSMISSION_H

#include <stdint.h>
#include <stdbool.h>

#define CHECKSUM_BITS 4


/** 
Add a checksum and transmit some data.
    @param data the data to send
    @param sum_len the length of the checksum field
*/
void transmit_byte(uint8_t data, uint8_t sum_len);

/** 
Recieve and return some data and verify the checksum
    @param sum_len the length of the checksum field
*/
uint8_t receive_byte(uint8_t sum_len);



#endif // TRANSMISSION_H
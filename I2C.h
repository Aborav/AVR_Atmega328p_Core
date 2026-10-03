#ifndef _I2C_H_
#define _I2C_H_

#include "avr/io.h"
#include "stdbool.h"

// I2C SETTINGS
///////////////////////////////////////////////////////
// Address
#define INA226_I2C_ADDRESS 0x40
////////////////////////////////////////////////////////
// SCL_FREQ=CPU_CLOCK_FREQ/(16+2*(TWBR)*(Prescaler)
// TWBR = ((F_CPU / TWI_FREQ) - 16) / 2;
///////////////////////////////////////
#define I2C_TWBR_VALUE 12 // 400kHz
// #define I2C_TWBR_VALUE 72 //100kHz
////////////////////////////////////////////////////////
#define I2C_SCL_1() PORTC |= 1 << PC5;
#define I2C_SDA_1() PORTC |= 1 << PC4;
#define I2C_MRW_ST_MASK_START_OK 0x08
#define I2C_MW_ST_MASK_SLAW_ACK 0x18
#define I2C_MW_ST_MASK_DATA_ACK 0x28
#define I2C_MR_ST_MASK_SLAR_ACK 0x40
#define I2C_MR_ST_MASK_DATA_ACK 0x50
////////////////////////////////////////////////////////

typedef struct {
  unsigned start_error : 1;
  unsigned slaw_no_ack : 1;
  unsigned data_w_no_ack : 1;
  unsigned slar_no_ack : 1;
  unsigned data_r_no_ack : 1;
  unsigned reserved : 3;
} err_type;

static err_type i2c_flag;

void DelayNOP(void) {
  uint8_t i = 16;
  while (i--) {
    asm volatile("nop\n\t" ::);
  }
}

uint8_t I2C_Scan(void) {
  uint8_t result_address;
  for (uint8_t i = 0; i <= 127; i++) {
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN); // send start condition
    while (!(TWCR & (1 << TWINT)))
      ; // wait for TWINT flag (Start cond has been tranmitted)

    ///////////////////////address + W
    TWDR = i << 1;                     // W/R bit is 0 to whrite
    TWCR = (1 << TWINT) | (1 << TWEN); // start of address transmission
    while (!(TWCR & (1 << TWINT)))
      ;
    if ((TWSR & 0xF8) == I2C_MW_ST_MASK_SLAW_ACK)
      result_address = i;
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
    if (result_address != 0)
      break;
  }
  return result_address;
}

uint8_t I2C_Errors(void) {
  uint8_t errors_flags;
  errors_flags |= i2c_flag.start_error;
  errors_flags |= i2c_flag.slaw_no_ack << 1;
  errors_flags |= i2c_flag.data_w_no_ack << 2;
  errors_flags |= i2c_flag.slar_no_ack << 3;
  errors_flags |= i2c_flag.data_r_no_ack << 4;
  i2c_flag.start_error = 0;
  i2c_flag.slaw_no_ack = 0;
  i2c_flag.data_w_no_ack = 0;
  i2c_flag.slar_no_ack = 0;
  i2c_flag.data_r_no_ack = 0;
  return errors_flags;
}

bool I2C_Check(void) {
  bool result_flag;
  TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN); // send start condition
  while (!(TWCR & (1 << TWINT)))
    ; // wait for TWINT flag (Start cond has been tranmitted)

  ///////////////////////address + W
  TWDR = INA226_I2C_ADDRESS << 1;    // W/R bit is 0 to whrite
  TWCR = (1 << TWINT) | (1 << TWEN); // start of address transmission
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) == I2C_MW_ST_MASK_SLAW_ACK) {
    result_flag = 1;
  }
  TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
  return result_flag;
}

// Private
//////////////////////////////////////////////////////////////////////////////
void I2C_Init() {
  I2C_SCL_1();                          // pullup
  I2C_SDA_1();                          // pullup
  TWSR &= ~(1 << TWPS0) | (1 << TWPS1); // Prescaler x1 (30 418 - 889 000) Hz
  TWBR = I2C_TWBR_VALUE;                // I2C freq
}

void I2C_Write(uint8_t reg, uint16_t data) {
  uint8_t high_byte = data >> 8;
  uint8_t low_byte = data;
  ///////////////////////start
  TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN); // send start condition
  while (!(TWCR & (1 << TWINT)))
    ; // wait for TWINT flag (Start cond has been tranmitted)
  if ((TWSR & 0xF8) != I2C_MRW_ST_MASK_START_OK) {
    i2c_flag.start_error = 1;
  }
  ///////////////////////address + W
  TWDR = INA226_I2C_ADDRESS << 1;    // W/R bit is 0 to whrite
  TWCR = (1 << TWINT) | (1 << TWEN); // start of address transmission
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MW_ST_MASK_SLAW_ACK) {
    i2c_flag.slaw_no_ack = 1;
  }
  ///////////////////////1st byte
  TWDR = reg;                        // register load to data register
  TWCR = (1 << TWINT) | (1 << TWEN); // data transmit start
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MW_ST_MASK_DATA_ACK) {
    i2c_flag.data_w_no_ack = 1;
  }
  //////////////////////2nd byte
  TWDR = high_byte;                  // data load to data register
  TWCR = (1 << TWINT) | (1 << TWEN); // data transmit start
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MW_ST_MASK_DATA_ACK) {
    i2c_flag.data_w_no_ack = 1;
  }
  //////////////////////3rd byte
  TWDR = low_byte;                   // data load to data register
  TWCR = (1 << TWINT) | (1 << TWEN); // data transmit start
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MW_ST_MASK_DATA_ACK) {
    i2c_flag.data_w_no_ack = 1;
  }
  //////////////////////stop
  TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
}

uint16_t I2C_Read(uint8_t reg) {
  uint8_t low_byte, high_byte;
  ///////////////////////start
  TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN); // send start condition
  while (!(TWCR & (1 << TWINT)))
    ; // wait for TWINT flag (Start cond has been tranmitted)
  if ((TWSR & 0xF8) != I2C_MRW_ST_MASK_START_OK) {
    i2c_flag.start_error = 1;
  }
  ///////////////////////address + W
  TWDR = INA226_I2C_ADDRESS << 1;    // W/R bit is 0 to whrite
  TWCR = (1 << TWINT) | (1 << TWEN); // start of address transmission
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MW_ST_MASK_SLAW_ACK) {
    i2c_flag.slaw_no_ack = 1;
  }
  ///////////////////////1st byte
  TWDR = reg;                        // register load to data register
  TWCR = (1 << TWINT) | (1 << TWEN); // data transmit start
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MW_ST_MASK_DATA_ACK) {
    i2c_flag.data_w_no_ack = 1;
  }
  //////////////////////stop
  TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);

  DelayNOP(); // otherwise you will receive I2C start error

  ///////////////////////start
  TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN); // send start condition
  while (!(TWCR & (1 << TWINT)))
    ; // wait for TWINT flag (Start cond has been tranmitted)
  if ((TWSR & 0xF8) != I2C_MRW_ST_MASK_START_OK) {
    i2c_flag.start_error = 1;
  }
  ///////////////////////address + R
  TWDR = (INA226_I2C_ADDRESS << 1) | 1; // W/R bit is 1 to read
  TWCR = (1 << TWINT) | (1 << TWEN);    // start of address transmission
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MR_ST_MASK_SLAR_ACK) {
    i2c_flag.slaw_no_ack = 1;
  }

  //////////////////////1st byte data
  TWCR = (1 << TWEN) | (1 << TWINT) | (1 << TWEA);
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MR_ST_MASK_DATA_ACK) { // data reception flag
    i2c_flag.data_r_no_ack = 1;
  }
  high_byte = TWDR;
  //////////////////////2nd byte data
  TWCR = (1 << TWEN) | (1 << TWINT) | (1 << TWEA);
  ;
  while (!(TWCR & (1 << TWINT)))
    ;
  if ((TWSR & 0xF8) != I2C_MR_ST_MASK_DATA_ACK) { // data reception flag
    i2c_flag.data_r_no_ack = 1;
  }
  low_byte = TWDR;
  //////////////////////stop
  TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
  return low_byte | (high_byte << 8);
}

#endif

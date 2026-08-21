/*********************
 * i2c.h
 * Определения для интерфейса i2c
 * Author: SSS
 * version v1.0
 * date    28.05.2024
**********************/

#ifndef   __I2C_H__
#define   __I2C_H__

#ifdef __cplusplus
extern "C"
{
#endif

  #define my_SLAVE_ADDR 0x05    // Для примера определим свой адрес my_SLAVE_ADDR
  #define I2C_WAIT      120000  // Таймаут на ожидание передачи по I2c, при FHCLK=72000000 (72000000/12000)*ms ~ 10 ms
  #define I2C_WAIT_BUSY 120000  // Таймаут на ожидание, если шина занята. При FHCLK=72000000 таймаут (72000000/12000)*ms ~ 10 ms

  // переменные для I2c
  typedef struct I2c
  {
    unsigned char       slaveAddr; // адрес Slave, если мы Master
    volatile unsigned char error;  // ошибка I2c
    volatile unsigned int timeout; // таймаут на ожидание
  } I2c_t;
  #define I2C_DEFAULTS {0,0,100}


// Прототипы
  void I2C1_Init(void);
  void I2C2_Init(void);

  // Коды ошибок I2C
  #define START_ERR     1
  #define ADDR_MCW_ERR  2
  #define ADDR_WR_ERR   3
  #define START2_ERR    4
  #define ADDR_MCR_ERR  5
  #define READ_ERR      6
  #define DATA_WR_ERR   7
  #define CMD_WR_ERR    8
//  #define NADDR_ERROR   9
//  #define NTXE_ERROR    10

#ifdef __cplusplus
}
#endif

#endif //__I2C_H__

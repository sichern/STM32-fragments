/*********************
 * eeprom_AT24C.h
 * Модуль работы с EEPROM AT24C0x по шине I2c
 * Author: SSS
 * version v1.0
 * date    09.08.2024
 * Для работы с внешней EEPROM AT24C0x используется шина I2С2
**********************/

#ifndef   __EEP_I2C_H__
#define   __EEP_I2C_H__

#ifdef __cplusplus
extern "C"
{
#endif

//*******  EEPROM AT24C0x DEFS ******
#define I2C_MODE		        0x00000000U
#define AT24C_ADDR          0x50
#define WRITE_REQUEST       0xFE
#define READ_REQUES         0x01

// Определить микросхему памяти. Раскомментировать нужное 
#define AT24C01_02    // У AT24C01A/02 организованы страницы по 8 байт
//#define AT24C04_16    // У AT24C04/08A/16A организованы страницы по 16 байт

// Коды ошибок EEPROM
//#define START_ERR     1
//#define ADDR_MCW_ERR  2
//#define ADDR_WR_ERR   3
//#define START2_ERR    4
//#define ADDR_MCR_ERR  5
//#define READ_ERR  		6
//#define WRITE_ERR  		7

  // переменные для EEPROM
  typedef struct eep
  {
    unsigned char	rdBuf[8]; // Буфер для чтения страницы
		unsigned char	wrBuf[8]; // Буфер для записи страницы (Для AT24C02 ЗАПИСЬ СТРАНИЦЫ ТОЛЬКО 8 БАЙТ!)
		unsigned char	error;    // Код ошибки
		unsigned int	waitCnt;	// Счётчик ожидания
  } AT24C_t;
  #define EEP_DEFAULTS {{0,0},{1,2,3,4,5,6,7,8},0,0}

// Прототипы функций
	void AT24C_WriteByte (unsigned char addr, unsigned char data);												// Запись одного байта в EEPROM AT24C0x
	void AT24C_WritePage (unsigned char addr, unsigned char *buf, unsigned char nByte);	// Запись нескольких байт в EEPROM
	unsigned char AT24C_ReadByte (unsigned char addr);																		// Чтение одного байта
	void AT24C_ReadPage (unsigned char addr, unsigned char *buf, unsigned char nByte);		// Чтение нескольких байт
	unsigned char AT24C_ReadAddr (void);

#ifdef __cplusplus
}
#endif

#endif //__EEP_I2C_H__

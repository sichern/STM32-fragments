/*********************
 * @file  RTC.c
 * Часы реального времени Real-time clock
 * STM32F103C8
 * @version v1.0
 * @date    10.08.2023
 * Author: SSS
**********************/

#include "main.h"

/*After reset, access to the Backup registers and RTC is disabled and the Backup domain
(BKP) is protected against possible parasitic write access. To enable access to the Backup
registers and the RTC, proceed as follows:
- enable the power and backup interface clocks by setting the PWREN and BKPEN bits
in the RCC_APB1ENR register
- set the DBP bit the Power Control Register (PWR_CR) to enable access to the Backup
registers and RTC.*/

void RTC_Init (void)
{
  if((RCC->BDCR & RCC_BDCR_RTCEN) != RCC_BDCR_RTCEN)    // Проверка работы часов, если не включены, то инициализировать
  {
//  RCC_APB1ENR - APB1 peripheral clock enable register:
//  Bit 28 PWREN: Power interface clock enable - Set and cleared by software: "0" - Power interface clock disabled, "1" - enable
//  Bit 27 BKPEN: Backup interface clock enable - Set and cleared by software: "0" - Backup interface clock disabled,"1" - enabled
      RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;  // Включить тактирование PWR и Backup
      PWR->CR |= PWR_CR_DBP;                                  // Разрешить доступ к Backup области
//  RCC_BDCR Backup domain control register:
//  Bit 16 BDRST: Backup domain software reset      0: Reset not activated    1: Resets the entire Backup domain
//  Bit 15 RTCEN: RTC clock enable                  0: RTC clock disabled     1: RTC clock enabled
//  Bits 9:8 RTCSEL[1:0]: RTC clock source selection, если 01: тактовая частота для RTC от LSE
//  Bit 0 LSEON: External low-speed oscillator enable
      RCC->BDCR |= RCC_BDCR_BDRST;                            // Сбросить Backup область
      RCC->BDCR &= ~RCC_BDCR_BDRST;                           // вернуть "0" на место
      RCC->BDCR |= RCC_BDCR_RTCSEL_LSE | RCC_BDCR_RTCEN;      // Выбрать LSE источник (кварц 32768) и подать тактирование
      RCC->BDCR |= RCC_BDCR_LSEON;                            // Включить LSE
      while ((RCC->BDCR & RCC_BDCR_LSEON) != RCC_BDCR_LSEON){} // Дождаться включения
      BKP->RTCCR |= 3;                    	// калибровка RTC
      while (!(RTC->CRL & RTC_CRL_RTOFF));	//проверить закончены ли изменения регистров RTC
      RTC->CRL  |=  RTC_CRL_CNF;          	// Разрешить Запись в регистры RTC
      RTC->PRLL  = 0x7FFF;                	// Настроить делитель на 32768 (32767+1)
//      BKP->RTCCR |= BKP_RTCCR_CCO;        // Включение вывода TAMPER -
      RTC->CRL  &=  ~RTC_CRL_CNF;         	// Запретить запись в регистры RTC
      while (!(RTC->CRL & RTC_CRL_RTOFF)); // Дождаться окончания записи
      RTC->CRL &= (uint16_t)~RTC_CRL_RSF; 	// Синхронизировать RTC
      while((RTC->CRL& RTC_CRL_RSF) != RTC_CRL_RSF){}  // Дождаться синхронизации
      PWR->CR &= ~PWR_CR_DBP;             	// запретить доступ к Backup области
  } // end if

} // end RTC_Init()


// Получить значение счетчика
unsigned long int RTC_GetCounter(void) // Получить значение счетчика
{
  return  (unsigned long int)((RTC-> CNTH << 16) | RTC-> CNTL);
}

void RTC_SetCounter_(unsigned long int count)  // Записать новое значение счетчика
{

RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;	//включитьтактирование PWR и Backup
PWR->CR |= PWR_CR_DBP;   																//разрешить доступ к Backup области
while (!(RTC->CRL& RTC_CRL_RTOFF));										//проверить закончены ли изменения регистров RTC
RTC->CRL |= RTC_CRL_CNF;																//Разрешить Запись в регистры RTC
RTC->CNTH = count>>16;    															//записать новое значение счетного регистра
RTC->CNTL = count;
RTC->CRL&= ~RTC_CRL_CNF;   														//Запретить запись в регистры RTC
while (!(RTC->CRL& RTC_CRL_RTOFF));  									//Дождаться окончания записи
PWR->CR&= ~PWR_CR_DBP;  																//запретить доступ к Backup области
}


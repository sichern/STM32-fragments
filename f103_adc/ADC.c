/*********************
 * @file  ADC.c
 * Модуль обработки АЦП
 * Author: SSS
 * @version v1.0
 * @date    18.07.2023
**********************/

#include "main.h"

// ****** Настройка АЦП *****
void ADC1_Init(void)
{
  // Конфигурируем аналоговоый вход ADC_IN1 (PA1)
  GPIOA ->CRL &= ~GPIO_CRL_CNF1_0;  // сбрасываем в ноль CNF1[0],
  // т.к. по умолчанию CNFy[1:0]=b01,
  // а нам нужно CNFy[1:0]=00
  // In input mode (MODE[1:0]=00):
  // 00: Analog input mode
  // с MODEy[1:0]:  - ничего не делаем, т.к. по умолчанию
  // 00: Input mode (reset state)
  // или как вариант  очищаем всё - MODEy[1:0]=00 и CNFy[1:0]=b00
  //GPIOA -> CRL &= (GPIO_CRL_MODE1 | GPIO_CRL_CNF1); // PA1 - аналоговый вход

  RCC -> APB2ENR |= RCC_APB2ENR_ADC1EN|RCC_APB2ENR_AFIOEN; // разрешаем тактирование АЦП и тактирование перефирии
  //RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1,ENABLE); // или так

  // Раньше в при инициализации системы тактирования выставили:
  // RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;// Биты 15:14 ADCPRE[1:0] - Делитель шины ADC - ADCCLK = PCLK2/6 = 12.0 МГц
  // (максимальная допустимая частота тактирования АЦП 14 мГц)

  // После старта по умолчанию регистры ADC_CR1 и ADC_CR2 очищены (Reset value: 0x0000 0000), но
  // для страховки можно очистить управляющие регистры ADC_CR1 и ADC_CR2 (всё запретить!)
  ADC1 -> CR1 = 0; // запрещаем все в управляющих регистрах
  ADC1 -> CR2 = 0;

  // Необходимо установить время выборки канала (зависит от сопротивления источника сигнала
  // чем больше сопротивление, тем больше должно быть время выборки (у нас 20 кОм => ставим 41,5 циклов)
  // это соответствует значению SMPx[2:0] = 0b100
  ADC1->SMPR2 |= ADC_SMPR2_SMP1_2 ; // время выборки 41,5 циклов
  // Если установлен бит SCAN регистра CR1, то нужно настроить очерёдность сканирования регулярных каналов.
  // настраивается трёх регистрах SQR1 — SQR3

  ADC1->CR2 |= ADC_CR2_CONT | ADC_CR2_EXTSEL;
  //ADC1->CR2 |= ADC_CR2_CONT;    // разрешение непрерывного режима
  //ADC1->CR2 |= ADC_CR2_EXTSEL;  // при EXTSEL[2:0]= 0b111 запуск АЦП от  SWSTART
  //ADC1->CR2 |= ADC_CR2_ALIGN;   // Если нужно выравнивание по левому краю. нужно установить бит ALIGN

  ADC1->SQR3 |= ADC_SQR3_SQ1_0;   // выбираем 1 канал
  ADC1->CR2 |= ADC_CR2_ADON;      // включение АЦП = 1: Enable ADC and to start conversion (см. stm32f10x.h)

  // Enable ADC1 reset calibaration register
  ADC1->CR2 |= ADC_CR2_RSTCAL;        // сброс предыдущего преобразования
  while(ADC1->CR2 & ADC_CR2_RSTCAL){}  // ждём,пока не завершится сброс калибровки

  // Start ADC1 calibaration
  ADC1->CR2 |= ADC_CR2_CAL;       // запуск калибровки
  while(ADC1->CR2 & ADC_CR2_CAL){} // ждём,пока не завершится калибровка

  // Start ADC1 Conversion
//  ADC1->CR2 |= ADC_CR2_SWSTART; // запуск АЦП - ******** не работает ????????  - !!!!!!!!!!!!!
  ADC1->CR2 |= ADC_CR2_SWSTART|ADC_CR2_EXTTRIG; // - РАБОТАЕТ!
}
// ****** END Настройка АЦП *****

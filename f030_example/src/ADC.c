/*********************
 * @file  ADC.c
 * Модуль обработки АЦП
 * Author: SSS
 * @version v1.0
 * @date    21.11.2025
**********************/

#include "main.h"

// ===== Настройка АЦП =====
void ADC_Init(void)
{
  // Конфигурируем аналоговоый вход ADC_IN0 (PA0)
  GPIOA ->MODER |= GPIO_MODER_MODER0;  // PA0 - аналоговый вход
  // Bits 31:0 MODER[15:0][1:0]: Port x configuration I/O pin y (y = 15 to 0)
  // 00: Input mode (reset state)
  // 01: General purpose output mode
  // 10: Alternate function mode
  // 11: Analog mode

  // разрешаем тактирование АЦП
  RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
  // включаем HSI14 RC-oscillator
  RCC->CR2 |= RCC_CR2_HSI14ON;
  // ждем готовности HSI14
  while ((RCC->CR2 & RCC_CR2_HSI14RDY) == 0) {};
  // выбираем HSI14 записью 00 в CKMODE
  ADC1->CFGR2 &= (~ADC_CFGR2_CKMODE);

  // Необходимо установить время выборки канала (зависит от сопротивления источника сигнала (см. стр.69 Electrical characteristics)
  // чем больше сопротивление, тем больше должно быть время выборки (у нас 1 кОм => ставим 7,5 циклов)
  // это соответствует значению SMP[2:0] = 0b001
  ADC1->SMPR |= ADC_SMPR1_SMPR_0 ; // время выборки 7,5 циклов
  // Выбор канала 0
  ADC1->CHSELR |= ADC_CHSELR_CHSEL0;
  // Используем режим - один канал, однократное преобразование, программый запуск
  ADC1->CFGR1 |= ADC_CFGR1_DISCEN;  // включение прерывистого режима
  ADC1->CFGR1 &= ~ADC_CFGR1_CONT;   // запрет непрерывного режима
  ADC1->CFGR1 &= ~ADC_CFGR1_EXTEN;  // 00: внешний триггер отключен (запуск преобразования - программный)

  // Калибровка АЦП
  if ((ADC1->CR & ADC_CR_ADEN) != 0) {ADC1->CR |= ADC_CR_ADDIS;}  // если АЦП не выключен - выключаем
  while ((ADC1->CR & ADC_CR_ADEN) != 0) {};		// ждем
  ADC1->CFGR1 &= ~ADC_CFGR1_DMAEN;         		// выключаем DMA
  ADC1->CR |= ADC_CR_ADCAL;                 		// запускаем калибровку
  while ((ADC1->CR & ADC_CR_ADCAL) != 0) {};		// ждём,пока не завершится сброс калибровки


  ADC1->CR |= ADC_CR_ADEN;                    		// включение АЦП
  while ((ADC1->ISR & ADC_ISR_ADRDY) == 0) {};		// ждем готовности

//  ADC1->CR |= ADC_CR_ADSTART;                   // запуск преобразования
}
// ===== END Настройка АЦП =====

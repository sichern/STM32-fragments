
/*
 * Timers.c
 * Модуль работы с Таймерами
 * Version: v1.0
 * Created: 25.11.2025
 * Author: SSS
 */

#include "main.h"

// === Инициализация TIM3 ===
// Таймер 3 используем для отсчётов времени (10 мс)
void TM3_Init(void)
{
  RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; // Включение тактирования шины таймера (APB2)
  TIM3->SMCR &= ~TIM_SMCR_SMS;        // регистр TIM3_SMCR биты SMS[2:0]=b000 режим Slave отключен => тактирование от внутреннего тактового сигнала CK_INT (шина APB)
  // APB = PCLK = HCLK = 8.0 МГц - Частота шины APB при использовании внутреннего ганератора 8.0 МГц (настроили в RCC_HSIConfig(), PLL выключен!!)
  // Т.к. бит DIR в регистре TIMx_CR1 =0 => счет вверх
  TIM3->PSC = (uint16_t) (200-1);		// Делим тактовую частоту на 200, получим 40000 Гц (The counter clock frequency CK_CNT=fCK_PSC/(PSC+1))
  TIM3->ARR = (uint16_t) (400-1);		// Счёт до значения записанного в регистре ARR, т. е. до 400 досчитает за 0,01 сек (10 мс) (т.к. считает от 0, то 400-1)
//  TIM3->EGR |= TIM_EGR_UG;
  TIM3->DIER |= TIM_DIER_UIE;      		// Разрешени прерывания от таймера (update (UEV) — событие обновления счетчика)
  TIM3->CR1 |= TIM_CR1_CEN;        		// Запуск таймера
  NVIC_EnableIRQ(TIM3_IRQn);      		// разрешение прерывания TIM3_IRQn
}
// == END TM1_Init() ==


// ==================================================================
// === Прерывание Timer1 (10 мс) ===
void TIM3_IRQHandler(void)
{
  TIM3->SR &= ~TIM_SR_UIF;  // Сбрасываем флаг прерывания

  if (!tm.fl.init)  {++tm.startClk;}
  else
	{
    tm.startClk=0;
    tm.fl.conv=1;
  }
  if (tm.fl.delay)  {++tm.delayClk;}
  tm.fl.TmC=1;
}
// === END Прерывание Timer1  =====

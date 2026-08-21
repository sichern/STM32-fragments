
/*
 * stm_f030_prototype - main.c
 * Created: 21.11.2025
 * Author: SSS
 */

#include "main.h"

Ext_DIO_t dio=DIO_DEFAULTS;   // переменная для регистра состояния дискретных ВХОДОВ
Tm_t      tm=TM_DEFAULTS;     // переменная для Таймера (отсчёты времени)
ADC_t     adc=ADC_DEFAULTS;   // переменная для АЦП
Filter_t  fp=FILTER_DEFAULTS;  // переменная для фильтра

uint8_t state=1;


int main(void)
{
  RCC_HSIConfig();  // Настраиваем систему тактирования от HSI
  DIO_Init();       // Настраиваем порты ввода/вывода
  ADC_Init();       // Настраиваем АЦП
  TM3_Init();       // Настраиваем таймер TM3
  fp.k=25;          // постоянная времени фильтра

  while(1)
  {
    if (!tm.fl.init)                		// если нет флага init
    {
      if (!tm.fl.start)              		// если нет флага "старт"
      {
        if (tm.startClk >= START_TIME)	// если прошло время START_TIME
        {
          OR1_ON;                      	// включаем реле 1
          tm.fl.start=1;              	// устанавливаем флаг "старт"
        }
      } // end если нет флага "старт"
      if (tm.startClk >= INIT_TIME)   	// если прошло время INIT_TIME
      {
        tm.fl.init=1;
        tm.startClk=0;
        ADC1->CR |= ADC_CR_ADSTART;			// запуск преобразования АЦП
        state=RELE1_ON;
      }
    } // end if (!tm.fl.init)
    else
    {
      // 1. Чтение дискретных входов
      if (tm.fl.TmC)    // если установлен флаг TmC (100 Гц)
      {
        DI_State(&dio); // опрашиваем дискретные входы
        tm.fl.TmC=0;    // сбрасываем флаг
      } // end if (tm.fl.TmC)
      // 2. опрашиваем результат АЦП
      if (tm.fl.conv)   // (10 мс)
      {
        tm.fl.conv=0;
        if ((ADC1->ISR & ADC_ISR_EOC) != 0)       // Если Channel conversion complete
        {
          adc.data = ADC1->DR;                    // читаем результат АЦП
          adc.result = IntFilter(&fp, adc.data);  // фильтруем
          ADC1->CR |= ADC_CR_ADSTART;             // запускаем новое преобразование
        }
      }
      // 3. Вкл/выкл питание кнопкой
      if (dio.DI & DI_BT)       // если кнопка нажата
      {
        if (dio.tr)             // и взведен триггер
        {
          dio.tr=0;             // сбрасываем триггер
          if (state==RELE1_ON)  // если реле 1 включено
          {
            OR1_OFF;            // выключаем реле 1
            state=STOP;
          }
          else                  // если реле 1 выключено
          {
            OR1_ON;             // включаем реле
            state=RELE1_ON;
          }
        }
      } // end if кнопка нажата
      else dio.tr=1;  					// если кнопка не нажата - взводим триггер
      // 4. Вкл/выкл реле 2 по аналоговому сигналу
      if (state==RELE1_ON) 	// если реле 1 включено
      {
        if (adc.result >= ON_LEVEL)  // если значение на аналоговом входе больше заданного
        {
          OR2_ON;         	// включаем реле 2
          LED_G_ON;       	// включаем G светодиод
          LED_Y_OFF;      	// выключаем Y светодиод
          tm.fl.delay=0;  	// выключаем отсчет задержки
          tm.delayClk=0;  	// обнуляем счечик задержки
        }
        else LED_Y_ON;    	// включаем Y светодиод
        if (adc.result < ON_LEVEL-ON_DELTA)	// если значение на аналоговом стало меньше заданного на DELTA
        {
          tm.fl.delay=1;                		// запускаем отсчет задержки
          if (tm.delayClk >= DELAY_TIME)		// если прошло время задержки
          {
            tm.fl.delay=0;  // сбрасываем флаг разрешения отсчета задержеки
            tm.delayClk=0;  // обнуляем счечик задержки
            OR2_OFF;        // выключаем реле 2
            LED_G_OFF;      // выключаем G светодиод
            LED_Y_ON;       // включаем Y светодиод
          } // end если прошло время задержки
        } // end если значение стало меньше
      } // end если реле 1 включено
      else          // если реле 1 выключено
      {
        OR2_OFF;				// выключаем реле 2
        LED_G_OFF;			// выключаем G светодиод
        LED_Y_OFF;			// выключаем Y светодиод
        tm.fl.delay=0;	// сбрасываем флаг разрешения отсчета задержеки
        tm.delayClk=0;	// обнуляем счечик задержки
      }
    } // end else (!tm.fl.init)
  } // end while
} // end main

/*
 * main.h
 * Заголовочный файл для главного файла проекта
 * Created: 21.11.2025
 * Author: SSS
 */

#ifndef __MAIN_H__
#define __MAIN_H__

#include "stm32f0xx.h"

// подключаем заголовочные файлы
#include "sys_clk.h"
#include "extDIO.h"
#include "timers.h"
#include "adc.h"
#include "int_filter.h"

// Внешние переменные
extern Ext_DIO_t  dio;
extern Tm_t       tm;
extern ADC_t      adc;
extern Filter_t   fp;

// константы
#define START_TIME  200   // время включения START_TIME*0,01=2 с
#define INIT_TIME   250   // время включения INIT_TIME*0,01=2,5 с
#define DELAY_TIME  120   // время задержки на выключение реле2 DELAY_TIME*0,01=1,2 с

#define ON_LEVEL 1890  		// задание включения реле2
#define ON_DELTA 150   		// гистерезис на выключение

// состояние
#define STOP      0
#define RELE1_ON  1

#endif // __MAIN_H__

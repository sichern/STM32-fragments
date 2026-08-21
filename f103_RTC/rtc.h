/*********************
 * rtc.h
 * Определения для часов реального времени
 * Author: SSS
 * version v1.0
 * date    05.08.2024
**********************/

#ifndef   __RTC_H__
#define   __RTC_H__

#ifdef __cplusplus
extern "C"
{
#endif

  // переменные для RTC
  typedef struct rtc
  {
    unsigned long int	count;	// счетчик
		unsigned char sec;      	// секунды
		unsigned char minute;    	// минуты
		unsigned char hour;      	// часы	
  } RTC_t;
  #define RTC_DEFAULTS {0,0,0,0}


// Прототипы функций
  void RTC_Init (void);													// Инициализация
	unsigned long int RTC_GetCounter(void);				// Получить значение счетчика
	void RTC_SetCounter(unsigned long int count); //Записать новое значение счетчика

#ifdef __cplusplus
}
#endif

#endif //__RTC_H__

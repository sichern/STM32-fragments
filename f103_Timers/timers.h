/*
 * timers.h
 * Определение макросов для таймеров
 * Created: 23.05.2024
 * Author: SSS
 */ 


#ifndef   __TIMERS_H__
#define   __TIMERS_H__

#ifdef __cplusplus
extern "C"
{
#endif

	// ***** макросы для ШИМ
	#define DEADTIME  108   // Значение DEADTIME определяет "мёртвое" время (при имеющихся настройках это должно быть = 1,5 мкс)
	#define REP_TM1   1     // Значение REP_TM1 определяет (событие UEV будет генерироваться "через" раз)
	#define TMR_T     36000 // Значение TMR_T определяет период (частоту) ШИМ
	#define CCR_PFC   600   // Определяет скважность в двухтактном режиме
	#define CCR_COMPL 12000 // Определяет скважность в комплиментарном режиме

	//#define PWM_MODE    // Двухтактный режим
	//#define COMPL_MODE  // Комплиментарный режим
	#define SHIFT_MODE  // Фазосдвигающий режим
	#define BREAK_PIN   // если используем функцию break


	// *** Таймер 3 используем для отметок времени
	typedef struct Tm_fl
	{
		unsigned char TmC				:1;	// флаг 10 мс (100 Гц)
		unsigned char Tm5				:1;	// флаг 200 мс (5 Гц)
		unsigned char Rserved		:6;
	} Tm_Fl_t;

	// структура переменных Таймера3 для отсчёта периодов времени
	typedef struct Tm
	{
		unsigned char isrClk;				// отсчёт прерываний таймера для подсчёта времени
		unsigned char tm5Clk;				// отсчёт периода 200 мс
		volatile Tm_Fl_t fl;
	} Tmark_t;

	#define T_MARK_DEFAULTS {0,0,0,{0,0,0,0}}

	// Прототипы функций
	void TM1_Init(void);
	void TM2_Init(void);
	void TM3_Init(void);
	void delay_us(u16 micro);

#ifdef __cplusplus
}
#endif

#endif //__TIMERS_H__

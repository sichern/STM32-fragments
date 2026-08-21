/*
 * timers.h
 * Определение макросов для таймеров
 * Created: 21.11.2025
 * Author: SSS
 */ 


#ifndef   __TIMERS_H__
#define   __TIMERS_H__

#ifdef __cplusplus
extern "C"
{
#endif

// === Таймер 1 используем для отметок времени ===
typedef struct Tm_fl
{
	uint8_t TmC				:1;	// отметка 100 Гц (10 мс)
	uint8_t start     :1;	// флаг "старт"
	uint8_t init      :1;	// флаг "инициализация"
  uint8_t conv      :1;	// флаг разрешения опроса АЦП
  uint8_t delay     :1;	// флаг разрешения отсчета задержки
	uint8_t reserved	:3;
} Tm_Fl_t;

// структура переменных Таймера1 для отсчёта периодов времени
typedef struct Tm
{
	uint16_t  startClk;		// отсчёт времени пуска
	uint16_t  delayClk;		// отсчёт времени задержки (задержка на выключение реле2)
	Tm_Fl_t   fl;
} Tm_t;

#define TM_DEFAULTS {0,0,{0,0,0,0,0}}

// Прототипы функций
void TM3_Init(void);

#ifdef __cplusplus
}
#endif

#endif // __TIMERS_H__

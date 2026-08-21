/*
 * extDIO.h
 * Определение дискретных входов/выходов
 * Created: 01.08.2025
 * Author: SSS
 */ 

#ifndef 	EXT_DIO_H
#define 	EXT_DIO_H

#define debug


#ifdef __cplusplus
extern "C"
{
#endif

// Регистр состояния дискретных ВХОДОВ
typedef struct Ext_DIO
{
  uint8_t DI; // Регистр состояния дискретных ВХОДОВ
  uint8_t tr; // триггер кнопки
}Ext_DIO_t;
#define DIO_DEFAULTS {0,0}

// Определение макросов для дискретных входов/выходов
// =============================
// ===== Дискретные  ВХОДЫ =====
#define NUMDIN  2     // Количество дискретных входов (для счетчиков DbCount[NUMDIN])

// Макросы для дискретных входов
// Для прямых входов: если на входе "0" => НЕТ сигнала
//                    если на входе "1" => ЕСТЬ сигнал
#define IN_BT   (GPIOA->IDR & GPIO_IDR_9) // DI1=PA9 кнопка ПУСК
#define IN_MODE (GPIOA->IDR & GPIO_IDR_4) // DI2=PA4 перемычка MODE

// Маска для входов в регистре DI DI0-DI1 (bit mask)
#define DI_BT   0x0001  // бит 0: DI1 - кнопка ПУСК
#define DI_MODE 0x0002  // бит 1: DI2 - перемычка MODE

// ==============================
// ===== Дискретные  ВЫХОДЫ =====
// ВЫХОДЫ PA3=LED_Y, PA6=LED_G - (инверсия - ОК - open-drain)
// Светодиод LED_Y подключен к PA3
#define LED_Y_ON  GPIOA->BRR = GPIO_BRR_BR_3      // Сброс выхода LED_Y в "0" (вкл. светодиод)
#define LED_Y_OFF GPIOA->BSRR = GPIO_BSRR_BS_3    // Установка выхода LED_Y в "1" (выкл. светодиод)
#define LED_Y_INV GPIOA->ODR ^= GPIO_ODR_3        // инверсия
// Светодиод LED_G подключен к PA6
#define LED_G_ON  GPIOA->BRR = GPIO_BRR_BR_6      // Сброс выхода LED_Y в "0" (вкл. светодиод)
#define LED_G_OFF GPIOA->BSRR = GPIO_BSRR_BS_6    // Установка выхода LED_Y в "1" (выкл. светодиод)
#define LED_G_INV GPIOA->ODR ^= GPIO_ODR_6        // инверсия

// ВЫХОДЫ PA2=OR2, PA10=OR1 - (push-pull)
// Выход OR1 подключен к PA10 (вкл. питания)
#define OR1_ON  GPIOA->BSRR = GPIO_BSRR_BS_10    // Установка выхода OR1 в "1" (вкл.)
#define OR1_OFF GPIOA->BRR = GPIO_BRR_BR_10      // Сброс выхода OR1 в "0" (выкл.)
#define OR1_INV GPIOA->ODR ^= GPIO_ODR_10        // инверсия
// Выход OR2 подключен к PA2 (вкл. ОСМОС)
#define OR2_ON  GPIOA->BSRR = GPIO_BSRR_BS_2    // Установка выхода OR2 в "1" (вкл.)
#define OR2_OFF GPIOA->BRR = GPIO_BRR_BR_2      // Сброс выхода OR2 в "0" (выкл.)
#define OR2_INV GPIOA->ODR ^= GPIO_ODR_2        // инверсия

// Прототипы функций
void DIO_Init(void);
void DI_State (Ext_DIO_t *p);

#ifdef __cplusplus
}
#endif

#endif // EXT_DIO_H

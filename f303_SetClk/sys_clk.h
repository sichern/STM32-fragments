/*
 * sys_clk.h
 * Определения для инициализации системы тактирования
 * Created: 11.04.2025
 * Author: SSS
 */

#ifndef   __SYS_CLK_H__
#define   __SYS_CLK_H__

#define HSE_STARTUP_TIMEOUT	((uint32_t)0x1000)
#define PLL_ON_TIMEOUT  	((uint32_t)0x1000)

// При необходимости можно определить значения для тактовой частоты шин HCLK, APB1, APB2 (зависят от настроек см. SetSysClock())
// Если в SetSysClock() настройки будут другие, то необходимо изменить текущие значения в соответствии с настройками!!!
// При максимальных настойках:
#define FHCLK (uint32_t) 72000000	// частота шины HCLK
#define FPCLK1  FHCLK/2   			// частота шины APB1
#define FPCLK2  FHCLK     			// частота шины APB2

// Прототипы функций
void RCC_Reset(void);
void SetSysClock(void);

#endif // __SYS_CLK_H__

/*
 * sys_clk.h
 * Определения для инициализации системы тактирования
 * Created: 23.05.2024
 * Author: SSS
 */

#ifndef   __CLK_INIT_H__
#define   __CLK_INIT_H__

#ifdef __cplusplus
extern "C"
{
#endif

	#define PLL_ON_TIMEOUT  ((uint32_t)0x1000)

	// Прототипы функций
	void RCC_Reset(void);
	void SysClk_Init(void);

#ifdef __cplusplus
}
#endif

#endif //__CLK_INIT_H__

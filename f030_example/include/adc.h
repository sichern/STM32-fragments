/*********************
 * adc.h
 * Определения для АЦП
 * Author: SSS
 * version v1.0
 * date    21.11.2025
**********************/

#ifndef   ADC_H
#define   ADC_H

#ifdef __cplusplus
extern "C"
{
#endif

  #define ADC_CFGR2_CKMODE  ((uint32_t)0xC0000000)
  #define ADC0_AVAIL  ADC->ISR & ADC_ISR_EOC // есть непрочитанные данные в АЦП3

  // переменные для ADC
  typedef struct adc
  {
    uint16_t  data;   //
    uint16_t  result; //
  } ADC_t;
  #define ADC_DEFAULTS {0,0}

// Прототипы функций
  void ADC_Init(void);

#ifdef __cplusplus
}
#endif

#endif // ADC_H

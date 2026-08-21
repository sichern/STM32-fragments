/*********************
 * adc.h
 * Определения для АЦП
 * Author: SSS
 * version v1.0
 * date    02.08.2024
**********************/

#ifndef   __ADC_H__
#define   __ADC_H__

#ifdef __cplusplus
extern "C"
{
#endif

  #define ADC1_AVAIL  ADC1->SR & ADC_SR_EOC // есть непрочитанные данные в АЦП1

  // переменные для ADC
  typedef struct adc
  {
    unsigned int  result; //
  } ADC_t;
  #define ADC_DEFAULTS {0}

// Прототипы функций
  void ADC1_Init(void);

#ifdef __cplusplus
}
#endif

#endif //__ADC_H__

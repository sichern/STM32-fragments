/*********************
 * int_filter.h
 * Определения для цифрового фильтра
 * Author: SSS
 * version v1.0
 * date    16.05.2025
**********************/

#ifndef   INT_FILTER_H
#define   INT_FILTER_H

#ifdef __cplusplus
extern "C"
{
#endif

  // структура для цифрового фильтра
  typedef struct filter
  {
    uint16_t  k;
    uint16_t  dout;
    uint32_t  dacc;
  } Filter_t;

  #define FILTER_DEFAULTS {25,0,0}

  // Прототипы функций
  uint16_t IntFilter(Filter_t *f, uint16_t data);

#ifdef __cplusplus
}
#endif

#endif //INT_FILTER_H

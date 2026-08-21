/*********************
 * @file  Ext_DIO.c
 * Модуль обработки дискретных входов/выходов
 * Author: SSS
 * @version v1.0
 * @date    01.08.2025
**********************/

#include "main.h"

// Конфигурируем дискретные входы-выходы
void DIO_Init(void)
{
  // 1. Включаем тактирование порта GPIOA
  RCC->AHBENR |= RCC_AHBENR_GPIOAEN;

  //2. Настраиваем порты
  // -- Регистры GPIOx_MODERy[1:0] Port x биты (y = 0..15) Reset values:  0xA800 0000 for port A  (15, 14, 13 - Alternate function)
  //                                                                      0x0000 0280 for port B  (4, 3 - Alternate function)
  //                                                                      0x0000 0000 for other ports
  // Биты MODERy[1:0]:
  // 00: Input mode (reset state)
  // 01: General purpose output mode
  // 10: Alternate function mode
  // 11: Analog mode

  // ===== ВЫХОДЫ =====
  // GPIOA: Дискретные выходы  PA10=OR2, PA6=OLED_G, PA3=OLED_Y, PA2=OR1
  GPIOA->MODER |= GPIO_MODER_MODER10_0 | GPIO_MODER_MODER6_0 | GPIO_MODER_MODER3_0 | GPIO_MODER_MODER2_0;
  // Если нужно изменить, то надо сбросить соответствующие биты в GPIOx->MODER_MODERy:
  //GPIOA->MODER &= ~(GPIO_MODER_MODER7 | GPIO_MODER_MODER6 | GPIO_MODER_MODER5); // пример для входов PA7, PA6, PA5

  // -- Регистры GPIOx_OTYPER (GPIO port output type register) Port x биты (y = 0..15)  Reset value: 0x0000 0000
  // Бит OTy определяет тип выхода:     0: Output push-pull (reset state)
  //                                    1: Output open-drain
  // Выходы PA2=OR2, PA10=OR1 - push-pull (reset state) => можно ничего не менять.
  // или сбросить соответствующие биты
  GPIOA->OTYPER &= ~(GPIO_OTYPER_OT_10 | GPIO_OTYPER_OT_2);
  // Выходы для светодиодов PA6=OLED_G, PA3=OLED_Y - open-drain =>
  GPIOA->OTYPER |= GPIO_OTYPER_OT_6 | GPIO_OTYPER_OT_3; // настраиваем выходы PA6, PA3 как ОК

  // Все выходы push-pull сбрасываем в "0"
  GPIOA->ODR &= ~(GPIO_ODR_10 | GPIO_ODR_2);  // PA2=OR2, PA10=OR1
  // Все выходы open-drain устанавливаем в "1"
  GPIOA->ODR |= GPIO_ODR_6 | GPIO_ODR_3;      // PA6=OLED_G, PA3=OLED_Y

  //Вариант с регистром GPIOx_BSRR
  // -- Регистры GPIOx_BSRR Port x биты (y = 0..15) Reset value: 0x0000 0000 - Если оба BSx и BRx =1, BSx имеет приоритет
  // Бит BRy: = 1: Сбрасывает соответствующий выход ODRx;     = 0 - не влияет
  // Бит BSy: = 1: Устанавливает соответствующий выход ODRx;  = 0 - не влияет

  // ===== ВХОДЫ =====
  // Дискретные входы PA9=BT, PA4=MODE логический сигнал 3,3 в - после сброса все выводы настроены на вход без подтягивающих резисторов => можно ничего на менять
  // или сбросить соответствующие биты в регистрах GPIOх_MODER и GPIOx_PUPDR
  // GPIOA - входы PA9, PA4
  GPIOA->MODER &= ~(GPIO_MODER_MODER9 | GPIO_MODER_MODER4);

  // -- Регистры GPIOx_PUPDR  (GPIO port pull-up/pull-down register) Port x биты (y = 0..15) Reset value: 0x2400 0000 for port A  (15- pu, 14- pd, 13- pu)
  //                                                                                                      0x0000 0100 for port B  (4- pull-up)
  //                                                                                                      0x0000 0000 for other ports
  // Биты PUPDRy[1:0]:      00: No pull-up, pull-down
  //                        01: Pull-up
  //                        10: Pull-down
  //                        11: Reserved
  GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPDR9 | GPIO_PUPDR_PUPDR4);

  // Порты для аналоговых входов настраиваются в ADC.c

  // ===== СКОРОСТЬ =====
  // -- Регистры GPIOx_OSPEEDR (GPIO port output speed register) Port x биты (y = 0..15) Reset value:   0x0C00 0000 for port A  (13 - High speed)
  //                                                                                                    0x0000 00C0 for port B  (2 - High speed)
  //                                                                                                    0x0000 0000 for other ports
  // Биты OSPEEDRy[1:0]:    x0: Low speed
  //                        01: Medium speed
  //                        11: High speed
  // Скорость работы портов оставляем по умолчанию после сброса => можно ничего на менять
}
// === END DIO_Init() ===

// ====== Опрос дискретных входов с подавлением дребезга ====== //
void DI_State (Ext_DIO_t *p)
{
  static unsigned char ni;                    		// "номер" входа
  static unsigned char DbCount[NUMDIN] = {3,3};	// счётчики выдержки времени для подавления дребезга

  ni=0; // начало опроса

  //0  вход "BT" кнопка ПУСК
  if (IN_BT)            // если кнопка нажата
  {
    if (--DbCount[ni] < 1)
    {
      p->DI |= DI_BT;   // устанавливаем бит в "1"
      DbCount[ni] = 1;
    } // if (DbCount)
  } //end if (IN_BT)
  else                  // если кнопка НЕ нажата
  {
    if (++DbCount[ni] > 6)
    {
      p->DI &= ~DI_BT;  // сбрасываем бит
      DbCount[ni] = 6;
    } //if (DbCount)
  } //else

  ni++;
  //1  вход "MODE" перемычка MODE
  if (IN_MODE)             // если "1"
  {
    if (--DbCount[ni] < 1)
    {
      p->DI |= DI_MODE;   // устанавливаем бит в "1"
      DbCount[ni] = 1;
    } // if (DbCount)
  } //end if (IN_MODE)
  else                    // если "0"
  {
    if (++DbCount[ni] > 6)
    {
      p->DI &= ~DI_MODE; // сбрасываем бит
      DbCount[ni] = 6;
    } //if (DbCount)
  } //else

} // end DI_State()
// === END Опрос дискретных входов с подавлением дребезга ===//

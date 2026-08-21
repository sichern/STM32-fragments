/*********************
 * f103_SetClk.c
 * Файл инициализации системы тактирования микроконтроллера
 * Version: v1.0
 * Created: 23.05.2024
 * Author: SSS
**********************/

##include "main.h"

// === Настройка системного тактового генератора и тактовых сигналов HCLK, PCLK2, PCLK1. ===
void SysClk_Init(void)
{
  FlagStatus HSEStatus = RESET; // статус HSE (генаратор тактового сигнала от внешего кварца)
  __IO uint32_t StartUpTimer;   // таймер таймаута

// Частота внешнего кварца F HSE=8.0 МГц
/*
последовательность запуска блоков, если мы хотим переключить систему с внутреннего RC-генератора на HSE через PLL,
1. Запустить генератор HSE
2. Настроить количество циклов ожидания FLASH, если системная частота SYSCLK болше 24 МГц (см.)
3. Настроить PLL
4. Запустить PLL
5. Настроить делители шин
6. Переключиться на работу от PLL
*/

// Конфигурируем SYSCLK, HCLK, PCLK2, PCLK1

// Сброс RCC
	RCC_Reset(); // Всё сбросили для работы от внутреннего RC-генератора
// п.1 Запускаем генератор HSE
	RCC->CR |= RCC_CR_HSEON;  // 0x00010000 -> Bit 16 HSEON (High-Speed External Clock Enable) - установили в 1: HSE oscillator ON

// стабилизация генератора (ждём пока не закончится таймаут или не установится флаг RCC_CR_HSERDY)
  for(StartUpTimer=0; ;StartUpTimer++)
  {
  // Если успешно запустилось (флаг готовности генератора HSE - "1"), то статус HSE = SET
    if (RCC->CR && RCC_CR_HSERDY) // RCC_CR_HSERDY - External High Speed clock ready flag
    {
      HSEStatus = SET;
      break;
    }
  // Если не запустился за время HSE_STARTUP_TIMEOUT HSE, то возвращаем статус HSE = RESET
    if(StartUpTimer > HSE_STARTUP_TIMEOUT)
    {
      RCC->CR &= ~RCC_CR_HSEON;   //Останавливаем HSE
      HSEStatus = RESET;
      break;
    }
  } // end for

  if (HSEStatus == SET) // при успешном старте HSE генератора
  {
// п.2 Настраиваем PLL
// Конфигурируем источник тактов для PLL (HSE без деления) и вводим  к-т умножения  (здесь =9)
    RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9;
//На выходе PLL имеем  PLLCLK=8.0 МГц*9= 72.0 МГц

// п.3 Запускаем PLL
    RCC->CR |= RCC_CR_PLLON;
// Ожидаем, пока PLL выставит бит готовности PLL (PLLRDY)
    while((RCC->CR & RCC_CR_PLLRDY)==0)
    {// Ждем... тут можно отсчитывать таймаут
    }

// п.4 Настраиваем количество циклов ожидания FLASH
/*    FLASH-память микроконтроллера, в которой хранится управляющая программа, может работать на максимальной частоте 24 МГц. Обмен данными с FLASH осуществляется через шину AHB (см. рис. 3). А если частота шины AHB выше 24 МГц, то необходимо ввести циклы ожидания обращений к этой памяти, примем, чем выше частота, тем больше этих циклов надо:
    - ноль циклов ожидания, если 0 < SYSCLK <= 24 MHz
    - один цикл ожидания, если 24 MHz< SYSCLK <= 48 MHz
    - два цикла ожидания, если 48 MHz< SYSCLK <= 72 MHz*/
// Устанавливаем 2 цикла ожидания для Flash, так как частота ядра у нас будет 48 MHz< SYSCLK <= 72 MHz
// FLASH->ACR |= FLASH_ACR_PRFTBE;  // Включаем буфер предвыборки FLASH (по умолчанию уже включен)
    FLASH->ACR |= FLASH_ACR_LATENCY_2; // Конфигурируем Flash на 2 цикла ожидания, т.к. частота > 48 MHz

// п.5 Настраиваем делители шин
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;  // Биты 7:4 HPRE[3:0]     - Делитель шины AHB - HCLK = SYSCLK = 72.0 МГц (MAX 72 MHz) процессорное ядро, память и DMA
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2; // Биты 10:8 PPRE1[2:0]   - Делитель шины APB1 - PCLK1 = HCLK/2 = 36.0 МГц (MAX 36 MHz) USART2, USART3, I2C1/2, CAN, таймеры TIM2..4
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1; // Биты 13:11 PPRE2[2:0]  - Делитель шины APB2 - PCLK2 = HCLK = 72.0 МГц (MAX 72 MHz) GPIO, АЦП, USART1, TIM1, SPI1
    RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;// Биты 15:14 ADCPRE[1:0] - Делитель шины ADC - ADCCLK = PCLK2/6 = 12.0 МГц (MAX 14 MHz)

// п.6 Переключаемся на работу от PLL
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    // Ждем, пока PLL выберется как источник системной частоты
    while((RCC->CFGR & RCC_CFGR_SWS)!= RCC_CFGR_SWS_PLL)
    { // Ждем... тут можно отсчитывать таймаут
    }

// п.7 Включаем Clock Security System
    // Если будет сбой в работе от внешнего кварца, то источник системной частоты автоматом переключается на HSI
    RCC->CR |= RCC_CR_CSSON;  // Clock Security System enable.
  } // end if (HSEStatus == SET)
  else
  { // HSE не завелся... Чего-то с кварцем или еще что...
    // Надо как-то обработать эту ошибку... Если мы здесь, то мы работаем от HSI!
    // Надо проверять HSEStatus == RESET ???
  }
}
// === END SysClk_Init() ===

// === RCC system reset(for debug purpose) ===
void RCC_Reset(void)
{
  // Set HSION bit
  // Bit 0 HSION: Internal high-speed clock enable */
  // 0: Internal 8 MHz RC oscillator OFF
  // 1: Internal 8 MHz RC oscillator ON
//  RCC->CR |= (uint32_t)0x00000001; // Включить внутренний RC oscillator
  RCC->CR |= RCC_CR_HSION;  // Включение внутреннего RC oscillatorа

// -- Регистр CFGR - Clock configuration register. Поля:
  // Bits 1:0 SW[1:0]   : System clock Switch           = 00: HSI selected as system clock
  // Bits 3:2 SWS[1:0]  : System clock switch status    = 00: HSI oscillator used as system clock
  // Bits 7:4 HPRE[3:0] : AHB prescaler                 = 0000: SYSCLK not divided
  // Bits 10:8 PPRE1[2:0]: APB Low-speed prescaler (APB1) = 000: HCLK not divided
  // Bits 13:11 PPRE2[2:0]: APB high-speed prescaler (APB2) = 000: HCLK not divided
  // Bits 15:14 ADCPRE[1:0]: ADC prescaler              = 00: PLCK2 divided by 2
  // Bit 16 PLLSRC      : PLL entry clock source        = x — Источник входной частоты PLL. Не может быть изменен, если PLL запущен.
  // Bit 17 PLLXTPRE    : HSE divider for PLL entry     = x — Делитель частоты с HSE генератора перед подачей на PLL.
  // Этот бит не может быть изменен, если PLL запущен. При установке в 1 частота HSE будет поделена на 2, если 0, то делитель отключен.
  // Bits 21:18 PLLMUL[3:0]: PLL multiplication factor  = x
  // Bit 22 OTGFSPRE: USB OTG FS prescaler              = x
  // Bit 23 Reserved
  // Bits 26:24 MCO[3:0]: Microcontroller clock output  = 0xx: No clock
  // Bits 31:27 Reserved, always read as 0.

  // Reset SW, HPRE, PPRE1, PPRE2, ADCPRE and MCO bits
                                        // 31:27 26:24 23 22 21:18 17 16 15:14 13:11 10:8 7:4  3:2 1:0
  RCC->CFGR &= (uint32_t)0xF8FF0000;    // 11111  000   1  1  1111  1  1  00    000  000  0000 00  00
// ----

// -- Регистр RCC_CR - Clock control register. Поля:
  // Bit 0 HSION: Internal high-speed clock enable
  // Bit 1 HSIRDY: Internal high-speed clock ready flag
  // Bit 2 Reserved,
  // Bits 7:3 HSITRIM[4:0]: Internal high-speed clock trimming
  // Bits 15:8 HSICAL[7:0]: Internal high-speed clock calibration
  // Bit 16 HSEON: External high-speed clock enable  = 0: HSE oscillator OFF
  // Bit 17 HSERDY: External high-speed clock ready flag (Флаг готовности генератора HSE)
  // Bit 18 HSEBYP: External high-speed clock bypass (Если вместо кварцевого резонатора HSE использовать внешний прямоугольный тактовый сигнал, то этот бит нужно установить в 1)
  // Bit 19 CSSON: Clock security system enable             = 0: Clock detector OFF
  // Bits 23:20 Reserved
  // Bit 24 PLLON: PLL enable                               = 0: PLL OFF
  // Bit 25 PLLRDY: PLL clock ready flag
  // Bits 31:26 Reserved

  // Reset HSEON, CSSON and PLLON bits
                                    // 31:26 25 24 23:20 19 18 17 16 15:8    7:3   2 1 0
  RCC->CR &= (uint32_t)0xFEF6FFFF;  // 111111 1  0  1111 0  1  1  0 11111111 11111 1 1 1
// ----

  // Reset HSEBYP bit - можно записывать только после отключения HSE осциллятора, поэтому "идёт" отдельно
  // RCC->CR &= (uint32_t)0xFFFBFFFF;
  RCC->CR &= ~RCC_CR_HSEBYP;

// -- Регистр RCC_CFGR
  // Reset PLLSRC, PLLXTPRE, PLLMUL and USBPRE/OTGFSPRE bits
  // Bit 16 PLLSRC      : PLL entry clock source        = 0: HSI oscillator clock/2 selected as PLL input clock
  // Bit 17 PLLXTPRE    : HSE divider for PLL entry     = 0: HSE clock not divided
  // Bits 21:18 PLLMUL[3:0]: PLL multiplication factor  = 0000: PLL input clock x 2
  // Bit 22 OTGFSPRE: USB OTG FS prescaler              = 0: PLL clock is divided by 1.5
  RCC->CFGR &= (uint32_t)0xFF80FFFF;
//----

// -- Регистр RCC_CIR - Clock interrupt register. Поля:
  // Bit 0 LSIRDYF: LSI ready interrupt flag
  // Bit 1 LSERDYF: LSE ready interrupt flag
  // Bit 2 HSIRDYF: HSI ready interrupt flag
  // Bit3 HSERDYF: HSE ready interrupt flag
  // Bit 4 PLLRDYF: PLL ready interrupt flag
  // Bits 6:5 Reserved
  // Bit 7 CSSF: Clock security system interrupt flag
  // Bit 8 LSIRDYIE: LSI ready interrupt enable
  // Bit 9 LSERDYIE: LSE ready interrupt enable
  // Bit 10 HSIRDYIE: HSI ready interrupt enable
  // Bit 11 HSERDYIE: HSE ready interrupt enable
  // Bit 12 PLLRDYIE: PLL ready interrupt enable
  // Bits 15:13 Reserved
  // Bit 16 LSIRDYC: LSI ready interrupt clear
  // Bit 17 LSERDYC: LSE ready interrupt clear
  // Bit 18 HSIRDYC: HSI ready interrupt clear
  // Bit 19 HSERDYC: HSE ready interrupt clear
  // Bit 20 PLLRDYC: PLL ready interrupt clear
  // Bits 22:21 Reserved
  // Bit 23 CSSC: Clock security system interrupt clear
  // Bits 31:24 Reserved
  // Disable all interrupts and clear pending bits
  RCC->CIR = 0x009F0000;
} // === end RCC_Reset() ===



/*********************
 * f373_SetClk.c
 * Файл инициализации системы тактирования микроконтроллера
 * Version: v1.0
 * Created: 31.07.2025
 * Author: SSS
**********************/

#include "main.h"

void RCC_HSIConfig(void)
{
  RCC_Reset(); // Всё сбросили для работы от внутреннего RC-генератора

  while((RCC->CR & RCC_CR_HSIRDY)==0) {} 		// Ждем, когда установится флаг HSI clock ready
#ifdef PLL_ON
  RCC->CFGR &= (uint32_t)0xFFFE7FFF;    			// 00: HSI/2 selected as PLL input clock
  RCC->CFGR |= RCC_CFGR_PLLMULL6;        			// PLLMUL[3:0]=0100: PLL input clock x 6 На выходе PLL имеем  PLLCLK=8 МГц*6= 48 МГц
  RCC->CR |= RCC_CR_PLLON;                  	// Запускаем PLL
  while((RCC->CR & RCC_CR_PLLRDY)==0) {}    	// Ожидаем, пока PLL выставит бит готовности
  RCC->CFGR |= (uint32_t) (RCC_CFGR_SW_PLL);	// Выбираем PLL как системную частоту
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {}; // Ждем, когда PLL включится

  // Настраиваем количество циклов ожидания FLASH
  // FLASH-память микроконтроллера, в которой хранится управляющая программа, может работать на максимальной частоте 24 МГц. Обмен данными с FLASH осуществляется через шину AHB (см. рис. 3). А если частота шины AHB выше 24 МГц, то необходимо ввести циклы ожидания обращений к этой памяти, примем, чем выше частота, тем больше этих циклов надо:
  //  - ноль циклов ожидания, если 0 < SYSCLK <= 24 MHz
  //  - один цикл ожидания, если 24 MHz< SYSCLK <= 48 MHz
  // Устанавливаем 1 цикл ожидания для Flash, так как частота ядра у нас будет 24 MHz< SYSCLK <= 48 MHz
  FLASH->ACR |= FLASH_ACR_PRFTBE;   // Включаем буфер предвыборки FLASH
  FLASH->ACR |= FLASH_ACR_LATENCY;  // Конфигурируем Flash на 1 цикл ожидания, т.к. частота <= 48 MHz
#endif
  // Настраиваем делители шин
  // Регистр RCC_CFGR - Reset value: 0x0000 0000:
  RCC->CFGR |= RCC_CFGR_HPRE_DIV1;  // Биты 7:4 HPRE[3:0]=0 - Делитель шины AHB - HCLK=SYSCLK=48 МГц (MAX 48 MHz) процессорное ядро, память, DMA, GPIO
  RCC->CFGR |= RCC_CFGR_PPRE_DIV1;  // Биты 1:8 PPRE[2:0]=0 - Делитель шины APB - PCLK=HCLK=48 МГц (MAX 48 MHz) АЦП(см.,USART1,таймеры TIM1,3,14,16,17

} // end RCC_HSIConfig

// === RCC system reset ===
void RCC_Reset(void)
{
  // Последовательность сброса:
  // 1. Включаем внутренний RC генератор
  // 2. Сбрасываем биты в регистре RCC_CFGR
  // 3. Отключаем PLL, CSS, HSE в регистре RCC_CR
  // 4. Отдельно отключаем HSE crystal oscillator bypass после выключения HSE
  // 5. Сбрасываем биты предделителей PLL в регистре RCC_CFGR после выключения PLL
  // 6. Сбрасываем биты предделителей ADC34, ADC12 и HSE->PLL в регистре RCC_CFGR2
  // 7. Отключаем все прерывания и очищаем pending bits

  // 1. Включаем внутренний RC генератор (устанавливаем бит HSION)
  RCC->CR |= RCC_CR_HSION;

  // 2. Сбрасываем биты SW[1:0], HPRE[3:0], PPRE[2:0], ADCPRE и MCOSEL[2:0] в регистре RCC_CFGR
  // Биты для только для чтения и Reserv оставляем без изменения.
  // -- Регистр CFGR - Clock configuration register. Reset value: 0x0000 0000 Поля:
  // Bit 31     PLLNODIV: делитель PLL для вывода MCO                             = 1: PLL без деления; =0 - PLL/2    (если &=1 - без изменения после сброса)
  // Bits 30:28 MCOPRE[2:0]: предделитель тактового сигнала на MCO                = 000 - без делеения                (если &=111: - без изменения после сброса)
  // Bits 27:24 MCO[3:0]: выбор тактового сигнала на MCO                          = 0000: функция отключена           (если &=1111: - без изменения после сброса)
  // Bits 23:22 Reserved                                                          = 11: Reset value                   (если &=11: - оставляем без изменения)
  // Bits 21:18 PLLMUL[3:0]: коэффициент умножения PLL                            = 1111:- оставляем без изменения                              (PLL д.б. выключен!)  => 1111
  // Bit 17     PLLXTPRE: Делитель частоты с HSE генератора перед подачей на PLL; = 1 - то же, что и бит "0" PREDIV[3:0]: см. RCC_CFGR2 PREDIV  (PLL д.б. выключен!)  => 1
  // Bits 16:15 PLLSRC[1:0]: источник входной частоты PLL                         = 11: Reserved - оставляем без изменения                      (PLL д.б. выключен!)  => 11
  // Bit 14     ADCPRE: предделитель шины ADC                                     = 0: см. ADC_CFGR2
  // Bits 13:11 Reserved                                                          = 111: - оставляем без изменения
  // Bits 10:8  PPRE[2:0]: предделитель шины PCLK                                 = 0хх: HCLK без деления
  // Bits 7:4   HPRE[3:0]: предделитель AHB (SYSCLK/AHB)                          = 0ххх: SYSCLK без деления
  // Bits 3:2   SWS[1:0]: System clock switch status        только чтение =>      = 11: Reserved - оставляем без изменения
  // Bits 1:0   SW[1:0]: выбор источника тактового сигнала для SYSCLK             = 00: HSI selected as system clock

  // Биты PLLMUL[3:0], PLLXTPRE и PLLSRC можно менять только при выключеном PLL, поэтому их оставляем без изменения (записываем после выключения PLL)
                                        // 31 30:28  27:24   23:22  21:18  17  16:15  14  13:11  10:8  7:4   3:2 1:0
  RCC->CFGR &= (uint32_t)0xF8FFB80C;    // 1   111    1000    11     1111  1    11    0    111    000  0000  11  00   = 0xF8FFB80C
  // или
  //RCC->CFGR &= ~(RCC_CFGR_MCO | RCC_CFGR_ADCPRE | RCC_CFGR_PPRE | RCC_CFGR_HPRE | RCC_CFGR_SW);

  // 3. Сбрасываем биты HSEON, CSSON и PLLON в регистре RCC_CR
  // -- Регистр RCC_CR - Clock control register. Reset value: 0x0000 XX83 where X is undefined. Поля:
  // Bits 31:26 Reserved                                    => 111111
  // Bit  25    PLLRDY:  PLL clock ready flag только чтение => 1  (= 0: PLL unlocked; = 1: PLL locked)
  // Bit  24    PLLON:   PLL enable                         = 0: PLL OFF; = 1: PLL ON
  // Bits 23:20 Reserved                                    => 1
  // Bit  19    CSSON: Clock security system enable (CSS) — система безопасности тактирования = 0: OFF; = 1: ON
  // Bit  18    HSEBYP: HSE crystal oscillator bypass       = 0: OFF; = 1: ON                                                                (HSE д.б. выключен!)  => 1
  // Bit  17    HSERDY: HSE clock ready flag; только чтение => 1  (= 0: HSE не готов; = 1: успешный запуск и стабилизации частоты HSE-генератора)
  // Bit  16    HSEON: HSE clock enable;                    = 0: OFF; = 1: ON
  // Bits 15:8  HSICAL[7:0]: HSI clock calibration - initialized automatically at startup => 11111111
  // Bits 7:3   HSITRIM[4:0]: точная настройка HSI по умолчанию => 10000
  // Bit  1     HSIRDY: HSI clock ready flag;только чтение => 1   (= 0: HSI не готов; = 1: стабилизации частоты HSI-генератора)
  // Bit  0     HSION: HSI clock enable;                    = 1: HSI ON; = 0: HSI OFF

                                    // 31:26 25 24 23:20 19 18 17 16 15:8    7:3   2 1 0
  RCC->CR &= (uint32_t)0xFEF6FFFF;  // 111111 1  0  1111 0  1  1  0 11111111 11111 1 1 1
  // или
  //RCC->CR &= ~(RCC_CR_PLLON | RCC_CR_CSSON | RCC_CR_HSEON);
  // Т.к. по умолчанию после сброса RCC_CR=0x0000 XX83, можно оставить регистр как после сброса
  //RCC->CR |= (uint32_t)0x0000FF83;

  // 4. Reset HSEBYP bit - можно записывать только после отключения HSE осциллятора, поэтому "идёт" отдельно
  RCC->CR &= ~RCC_CR_HSEBYP;

  // 5. Сбрасываем биты PLLSRC, PLLXTPRE, PLLMUL[3:0] (т.к.PLL уже отключили)
  // Bits 21:18 PLLMUL[3:0]: коэффициент умножения PLL                            = 0000: x 2
  // Bit 17     PLLXTPRE: Делитель частоты с HSE генератора перед подачей на PLL; = 0:    без деления
  // Bits 16:15 PLLSRC: Источник входной частоты PLL                              = 00:   HSI/2 selected as PLL input clock
                                      // 31 30:28  27:24   23:22  21:18  17  16:15  14  13:11  10:8  7:4   3:2 1:0
  RCC->CFGR &= (uint32_t)0xFFC07FFF;  // 1  111    1111     11     0000   0    00    1   111    111  1111   11  11

  // 6. Сбрасываем биты предделителя PREDIV HSE в CFGR2
  RCC->CFGR2 &= (uint32_t)0xFFFFFFF0; // 0000: PREDIV input clock not divided

  // 7. Сбрасываем биты USARTSW[1:0], I2CSW, CECSW, ADCSW в CFGR3
  // Clock configuration register 3 (RCC_CFGR3):
  // Bits 31:9 Reserved, must be kept at reset value
  // Bit 8 ADCSW: ADC clock source selection                  = 1: kept at reset value, connecting the HSI14 clock to the ADC
  // Bit 7 USBSW: USB clock source selection                  = 0: USB clock disabled (default)
  // Bits 6:5 Reserved, must be kept at reset value           = 11:
  // Bit 4 I2C1SW: I2C1 clock source selection                = 0: HSI clock selected as I2C1 clock source (default)
  // Bits 3:2 Reserved, must be kept at reset value           = 11:
  // Bits 1:0 USART1SW[1:0]: USART1 clock source selection    = 00: PCLK selected as USART1 clock source (default)
                                      //    31:9                 8  7  6:5  4  3:2  1:0
  RCC->CFGR3 &= (uint32_t)0xFFFFFE6C; // 11111111111111111111111 0  0   11  0  11   00

  // 8. Сбрасываем бит HSI14 в CR2 (=0: ADC interface can turn on the HSI14 oscillator)
  RCC->CR2 &= (uint32_t)0xFFFFFFFE;

  // 9.  Disable all interrupts
  RCC->CIR = 0x00000000;
  // -- Регистр RCC_CIR - Clock interrupt register. Reset value: 0x0000 0000. Поля:
  // Bits 31:24 Reserved                                    => 0
  // Bit 23     CSSC: Clock security system interrupt clear = 1: Clear CSSF flag
  // Bit 22     Reserved                                    => 0
  // Bit 21     HSI14RDYC: HSI14 ready interrupt clear      = 1: Clear HSI14RDYF flag
  // Bit 20     PLLRDYC: PLL ready interrupt clear          = 1: Clear PLLRDYF flag
  // Bit 19     HSERDYC: HSE ready interrupt clear          = 1: Clear HSERDYF flag
  // Bit 18     HSIRDYC: HSI ready interrupt clear          = 1: Clear HSIRDYF flag
  // Bit 17     LSERDYC: LSE ready interrupt clear          = 1: LSERDYF cleared
  // Bit 16     LSIRDYC: LSI ready interrupt clear          = 1: LSIRDYF cleared
  // Bits 15:14 Reserved, must be kept at reset value
  // Bit 13     HSI14RDYIE: HSI14 ready interrupt enable    = 0: HSI14 ready interrupt disabled; =1: HSI14 ready interrupt enabled
  // Bit 12     PLLRDYIE: PLL ready interrupt enable        = 0: PLL lock interrupt disabled; = 1: PLL lock interrupt enabled
  // Bit 11     HSERDYIE: HSE ready interrupt enable        = 0: HSE ready interrupt disabled; = 1: HSE ready interrupt enabled
  // Bit 10     HSIRDYIE: HSI ready interrupt enable        = 0: HSI ready interrupt disabled; = 1: HSI ready interrupt enabled
  // Bit 9      LSERDYIE: LSE ready interrupt enable        = 0: LSE ready interrupt disabled; = 1: LSE ready interrupt enabled
  // Bit 8      LSIRDYIE: LSI ready interrupt enable        = 0: LSI ready interrupt disabled; = 1: LSI ready interrupt enabled
  // Bit 7      CSSF: Clock security system interrupt flag - только чтение, очищается установкой бита CSSC
  // Bit 6    Reserved
  // Bit 5      HSI14RDYF: HSI14 ready interrupt flag - только чтение,
  // Bit 3      HSERDYF: HSE ready interrupt flag - только чтение, очищается установкой бита HSERDYC
  // Bit 2      HSIRDYF: HSI ready interrupt flag - только чтение, очищается установкой бита HSIRDYC
  // Bit 1      LSERDYF: LSE ready interrupt flag - только чтение, очищается установкой бита LSERDYC
  // Bit 0      LSIRDYF: LSI ready interrupt flag - только чтение, очищается установкой бита LSIRDYC
  RCC->CIR = 0x00BF0000;
} // ==== end RCC_Reset() =====



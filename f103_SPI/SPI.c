/*********************
 * @file  SPI.c
 * Настройка SPI как мастер
 * Author: SChern
 * @version v1.0
 * @date    18.07.2023
**********************/

#include "main.h"

// ****** Настройка SPI1 как мастер только на передачу (для TFT дисплея) *****
void SPI1_Master_Init(void)
{
// SPI1 подключен к порту GPIOA к следующим выводам: NSS — PA4, SCK — PA5, MISO — PA6, MOSI — PA7
//Включаем тактирование SPI1 и GPIOA
  //RCC->APB2ENR |= RCC_APB2ENR_SPI1EN | RCC_APB2ENR_IOPAEN;
  RCC->APB2ENR |= RCC_APB2ENR_SPI1EN; // у нас тактирование GPIOA уже включено в настройках DIO_Set(), поэтому включаем только тактирование SPI1
  // RCC -> APB2ENR |= RCC_APB2ENR_AFIOEN; // разрешаем тактирование Alternate Function I/O clock enable (у нас уже включено при настройке АЦП)

// Конфигурация выводов SPI: !!!!! При конфигурации портов - по умолчанию CNFy[1:0]=b01 - Floating input !!!!!!!!
  // SPIx_SCK - Master - Alternate function push-pull
  // SPIx_MOSI - Full duplex/Master - Alternate function push-pull
  // SPIx_MISO - Full duplex/Master - Input floating/Input pull-up
  // SPIx_NSS - Software - Not used. Can be used as a GPIO (Slave select)
  // Конфигурируем выходы
  // MODEy[1:0] = 0b11 - выход 50 МГц, после сброса MODEy[1:0] = 0b00: Input mode (reset state)
  // Для выходов In output mode (MODE[1:0] > 00):
  //  CNFy[1:0] -> 00: General purpose output push-pull
  //      -> 01: General purpose output Open-drain
  //      -> 10: Alternate function output Push-pull
  //      -> 11: Alternate function output Open-drain
  // Для SCK (PA5) и MOSI (PA7): Aальтернативная функция выход в режиме Push-pull -> настраиваем CNFy[1:0]= 0b10
  GPIOA->CRL &= ~(GPIO_CRL_CNF4_0 | GPIO_CRL_CNF5_0 | GPIO_CRL_CNF6_0 | GPIO_CRL_CNF7_0); //для начала сбрасываем в ноль бит CNFy[0], т.к. по умолчанию CNFy[1:0]=0b01
  // или как вариант  очищаем оба бита - CNFy[1:0]=0b00
  // GPIOA->CRL &= ~(GPIO_CRL_CNF4 | GPIO_CRL_CNF5 | GPIO_CRL_CNF6 | GPIO_CRL_CNF7);

  GPIOA->CRL |= GPIO_CRL_MODE5|GPIO_CRL_MODE7|GPIO_CRL_CNF5_1|GPIO_CRL_CNF7_1; // устанавливаем  PA5, PA7 MODEy[1:0] = 0b11, CNFy[1:0]= 0b10
  // NSS - не применяем, MISO - для TFT дисплея не используем:
  // По умолчанию все выводы настроены на вход с отключенными подтягивающими резисторами.
  // Если использовать вывод по умолчанию, то в регистрах GPIO ничего не меняем => для NSS и MISO - ничего не делаем
  // если использовать MISO (вход с подтягивающим резистором):
  //GPIOA-> CRL &= ~GPIO_CRL_CNF6_0;	// сбрасываем в ноль CNFy[0] (по умолчанию CNFy[1:0]=b01)
  //GPIOA-> CRL |= GPIO_CRL_CNF6_1;		// устанавливаем CNFy[1:0]= b10 для входа PA6 (pull-up/pull-down)
  //GPIOA-> ODR |= GPIO_ODR_ODR6;  		// устанавливаем pull-up на вход PA6

// Далее, настройка SPI:
  SPI1->CR1 |= SPI_CR1_DFF;  // Размер кадра 16 bit data
  // Reset value = 0 : 8-bit data frame format если оставляем 8 bit, можно ничего не делать или сбросить бит:
  //SPI1->CR1 &= ~ SPI_CR1_DFF;
  SPI1->CR1 &= ~SPI_CR1_LSBFIRST; //MSB передаётся первым (если =1, то LSB передаётся первым SPI1->CR1 |= SPI_CR1_LSBFIRST;)
  SPI1->CR1 |= SPI_CR1_SSM | SPI_CR1_SSI;  //Software slave management & Internal slave select SSI: Internal slave select
  //This bit has an effect only when the SSM bit is set. The value of this bit is forced onto the NSS pin and the IO value of the NSS pin is ignored.
  //When the SSM bit is set, the NSS pin input is replaced with the value from the SSI bit.
  /*
  Обратить особое внимание на SSM и SSI. Инициализация модуля SPI в режиме Master возможна только при сигнале SS равном единице.
  Почему это так объяснять не буду, скажу только, что это идет из режима Multimaster mode. Сигнал SS может быть получен либо с вывода NSS, либо бита SSI регистра CR1.
  Если SSM установлен в ноль (значение по-умолчанию), то при включении SPI он будет производить проверку состояния NSS, а NSS по-умолчанию настроен как Input floating.
  Таким образом, если на выводе NSS будет логическая единица, то инициализация завершится успешно,
  в противном случае ничего не получится и в регистре SR установится бит MODF, который говорит об ошибке режима.
  Кроме того, даже после успешной инициализации низкий уровень на NSS отключит SPI и сбросит бит MSTR (из режима master переключится в slave).
  А если NSS будет просто болтаться в воздухе, то система будет вообще неработоспособной. Поэтому устанавливаем SSM и SSI в единицы.
  */
  // SPI1 тактируется от шины APB2 (MAX 72 MHz)
  //SPI1->CR1 |= SPI_CR1_BR;    // Скорость передачи: fPCLK/256
  //SPI1->CR1 |= SPI_CR1_BR_2;  // fPCLK/32 - Если биты записывать отдельно или так:
  //SPI1->CR1 |= SPI_CR1_BR_1 | SPI_CR1_BR_0; // fPCLK/16
  //SPI1->CR1 |= SPI_CR1_BR_0;	// fPCLK/4
  SPI1->CR1 &= ~SPI_CR1_BR; 		// сбросили всё - fPCLK/2, т.е. при PCLK2 = 72 МГц  получим 36 МГц
  //BR[2:0]: Baud rate control
  //000: fPCLK/2
  //001: fPCLK/4
  //010: fPCLK/8
  //011: fPCLK/16
  //100: fPCLK/32
  //101: fPCLK/64
  //110: fPCLK/128
  //111: fPCLK/256
  SPI1->CR1 |= SPI_CR1_MSTR; // Режим Master (ведущий)
  // Полярность и фаза тактового сигнала
  SPI1->CR1 &= ~SPI_CR1_CPOL; //Polarity cls signal CPOL = 0; CK в 0 при простое
  SPI1->CR1 &= ~SPI_CR1_CPHA; //Phase cls signal    CPHA = 0; Первый переход тактового сигнала является краем захвата данных
  // или:
  //SPI1->CR1 &= ~(SPI_CR1_CPOL|SPI_CR1_CPHA);
  SPI1->CR1 |= SPI_CR1_SPE; // Включаем SPI
}
// ****** END Настройка SPI1 *****

/*********************
 * i2c.c
 * Настройка I2C
 * Author: SSS
 * version v1.0
 * date    28.05.2024
**********************/

#include "main.h"


// ****** Настройка I2C1 *****
void I2C1_Init(void)
{
  // I2C1 используем для работы с OLED дисплеем
  // Выводы SCL SDA должны работать в режиме “открытый сток”
  // При использовании I2C1 SCL - PB6, SDA - PB7
  // Конфигурируем выходы (см. RM0008 8.1.11 Peripherals’ GPIO configurations)
  // MODEy[1:0] = 0b11 - выход 50 МГц,
  // Для выходов In output mode (MODE[1:0] > 00):
  //  CNFy[1:0] -> 00: General purpose output push-pull
  //      -> 01: General purpose output Open-drain
  //      -> 10: Alternate function output Push-pull
  //      -> 11: Alternate function output Open-drain
  // Настраиваем CNFy[1:0]= 0b11 -> Aальтернативная функция выход в режиме Open-drain
  GPIOB-> CRL |= GPIO_CRL_MODE6|GPIO_CRL_MODE7|GPIO_CRL_CNF6|GPIO_CRL_CNF7; // устанавливаем  PB6, PB7 MODEy[1:0] = 0b11, CNFy[1:0]= 0b11
  RCC->APB2ENR |= RCC_APB2ENR_IOPBEN; // включаем тактирование порта GPIOB (уже включено в настройках GPIO, но для универсальности оставляем)
  RCC->APB1ENR |= RCC_APB1ENR_I2C1EN; // включаем тактирование I2C1
  RCC->APB2ENR |= RCC_APB2ENR_AFIOEN; // разрешаем тактирование Alternate Function I/O clock enable (уже включено при настройке АЦП, но для универсальности оставляем)
  // Отключим режим двойной адресации
  // В регистре I2C_OAR2 определяется ADD2[7:1] — альтернативный адрес на который будет отзываться Slave.
  // Бит ENDUAL(Dual addressing mode enable) — единица в этом бите разрешает Slave отзываться на альтернативный адрес в 7-битном режиме.
  // Если не используем альтернативный адрес, то ничего не пишем, так как по умолчанию после сброса там 0)
  I2C1->OAR2 &= ~I2C_OAR2_ENDUAL;  // по умолчанию сброшен, но для универсальности оставляем
  // Own address register 1 (I2C_OAR1) Reset value: 0x0000
  // Own address register 2 (I2C_OAR2) Reset value: 0x0000
  // Бит ADDMODE(Addressing mode) — определяет размер адреса Slave, ноль соответствует размеру адреса 7 бит, единица — 10 бит.
  // Биты ADD[9:8](Interface address) — старшие биты адреса, в случае если адрес 10-битный.
  // Биты ADD[1:7](Interface address) — адрес устройства.
  // Бит ADD0(Interface address) — младший бит адреса, в случае если адрес 10-битный.
  // Для примера определим свой адрес my_SLAVE_ADDR
  I2C1->OAR1 = my_SLAVE_ADDR ;

  // Работу с широковещательными адресами не планируем, поэтому отключим. На обращение по адресу устройства 0x00 генерируется условие NACK
  I2C1->CR1 &= ~I2C_CR1_ENGC; // обработка широковещательных запросов отключена. (по умолчанию сброшен, но для универсальности оставляем)
  // Задействуем отложенный отклик. Данная возможность используется в том случае, когда SLAVE требуется какое-то время на обработку данных (Slave mode)
  // Ножка SCL прижимается к земле и MASTER будет ждать и не будет ничего посылать до тех пор, пока линия не будет отпущена
  I2C1->CR1 &= ~ I2C_CR1_NOSTRETCH; // NOSTRETCH (Clock stretching disable) (по умолчанию сброшен, но для универсальности оставляем)

// Настроим скорость шины
  // Текущее значение частоты PCLK1 необходимо прописать в регистр I2C_CR2 (Control register 2) - биты FREQ[5:0]
  // значение частоты может быть от 2 до 36 включительно
  // 000000: Not allowed (не разрешено)
  // 000001: Not allowed (не разрешено)
  // 000010: 2 MHz
  // ...
  // 100100: 36 MHz
  // Higher than 100100: Not allowed (не разрешено)
  // Сам модуль подключен к выходу шины APB1 (PCLK1), у нас = HCLK/2 = 36.0 МГц, поэтому пишем 36 - FREQ[5:0]=0b100100 (0x24)
  // I2C1->CR2 &= ~I2C_CR2_FREQ; // предварительно стираем, если там что-то было записано (если нужно, а так по умолчанию после сброса там 0)
  I2C1->CR2 = 0x24;

  // I2C_CCR (Clock control register) Reset value: 0x0000
  // Для выбора Fast Mode (400 КГц) нужно установить бит F/S
  // и в зависимости от указанной частоты необходимо установить предварительный делитель в соответствии с выбранной скоростью обмена
  // Расчёт производится следующим образом:
  // - если выбрано Fast Mode I2C1->CCR |= I2C_CCR_FS, необходимо определить DUTY. Если DUTY:
  // =0, то Tlow/Thigh = 2 => (выбираем Tlow/Thigh = 2)   =1, то Tlow/Thigh = 16/9
  // Тогда Thigh = CCR*TPCLK1, а Tlow = 2*CCR*TPCLK1. Получаем период Tscl = Thigh+Tlow = 3*CCR*TPCLK1 => CCR=Tscl/(3*TPCLK1)
  // при скорости 400 кГц период Tscl = 2,5 мкс, а TPCLK1=1/Fosc = 0,02(7) мкс => CCR=Ti2c/(3*TPCLK1)=2,5/(3*0,02(7))=30=0x1E=0b11110
  // Если выразить через частоту плучим CCR=PCLK1/Fscl/3=30
  //I2C1->CCR &= ~I2C_CCR_CCR;  // предварительно стираем, если там что-то было записано
  I2C1->CCR = I2C_CCR_FS|0x1E; // записываем бит FS и CCR=30=0x1E (DUTY=0)
  // Регистр I2C_TRISE:
  // Maximum rise time in Fast/Standard mode (Master mode) TRISE[5:0] — определяет время нарастания фронта. Рассчитывается по формуле (Tr max/TPCLK1)+1,
  // где Tr max для SM составляет 1000nS, а для FM 300nS,а TPCLK1 — период который рассчитывается как 1/F(APB1). TPCLK1=1/36.0 МГц=27.(7) ns
  // Т.к. мы выбрали Fast Mode и FREQ[5:0]=36, то (Tr max/TPCLK1)+1=300/27.(7)+1=12=0x0C
  I2C1->TRISE = 0x0C;

  // Включаем модуль I2C
  I2C1->CR1 |= I2C_CR1_PE;

  // Разрешим генерацию условия ACK после приёма байта
  I2C1->CR1 |= I2C_CR1_ACK;
}
// ****** END Настройка I2C1 *****

// ****** Настройка I2C2 *****
void I2C2_Init(void)
{
  // I2C1 используем для работы с памятью AT24C0x
  // Выводы SCL SDA должны работать в режиме “открытый сток”
  // При использовании I2C2 SCL - PB10, SDA - PB11
  // Конфигурируем выходы
  // MODEy[1:0] = 0b11 - выход 50 МГц,
  // Для выходов In output mode (MODE[1:0] > 00):
  //  CNFy[1:0] -> 00: General purpose output push-pull
  //      -> 01: General purpose output Open-drain
  //      -> 10: Alternate function output Push-pull
  //      -> 11: Alternate function output Open-drain
  // Настраиваем CNFy[1:0]= 0b11 -> Aальтернативная функция выход в режиме Open-drain
  GPIOB-> CRH |= GPIO_CRH_MODE10|GPIO_CRH_MODE11|GPIO_CRH_CNF10|GPIO_CRH_CNF11; // устанавливаем  PB10, PB11 MODEy[1:0] = 0b11, CNFy[1:0]= 0b11
  RCC->APB2ENR |= RCC_APB2ENR_IOPBEN; // включаем тактирование порта GPIOB (уже включено в настройках GPIO, но для универсальности оставляем)
  RCC->APB1ENR |= RCC_APB1ENR_I2C2EN; // включаем тактирование I2C2
  RCC->APB2ENR |= RCC_APB2ENR_AFIOEN; // разрешаем тактирование Alternate Function I/O clock enable (уже включено при настройке АЦП, но для универсальности оставляем)
  // Текущее значение частоты PCLK1 необходимо прописать в регистр I2C_CR2 (Control register 2) - биты FREQ[5:0]
  // значение частоты может быть от 2 до 36 включительно
  // 000000: Not allowed
  // 000001: Not allowed
  // 000010: 2 MHz
  // ...
  // 100100: 36 MHz
  // Higher than 100100: Not allowed
  // Сам модуль подключен к выходу шины APB1 (PCLK1), у нас = HCLK/2 = 36.0 МГц, поэтому пишем 36 - FREQ[5:0]=0b100100 (0x24)
  //I2C1->CR2 &= ~I2C_CR2_FREQ; // предварительно стираем, если там что-то было записано (если нужно, а так по умолчанию после сброса там 0)
  I2C2->CR2 = 0x24;

  // Own address register 1 (I2C_OAR1) Reset value: 0x0000
  // Own address register 2 (I2C_OAR2) Reset value: 0x0000
  // Бит ADDMODE(Addressing mode) — определяет размер адреса Slave, ноль соответствует размеру адреса 7 бит, единица — 10 бит.
  // Биты ADD[9:8](Interface address) — старшие биты адреса, в случае если адрес 10-битный.
  // Биты ADD[1:7](Interface address) — адрес устройства.
  // Бит ADD0(Interface address) — младший бит адреса, в случае если адрес 10-битный.
  // Для примера определим свой адрес my_SLAVE_ADDR
  I2C2->OAR1 = my_SLAVE_ADDR ;
  // В регистре I2C_OAR2 определяется ADD2[7:1] — альтернативный адрес на который будет отзываться Slave.
  // Бит ENDUAL(Dual addressing mode enable) — единица в этом бите разрешает Slave отзываться на альтернативный адрес в 7-битном режиме.
  // Если не используем альтернативный адрес, то ничего не пишем, так как по умолчанию после сброса там 0)

  // I2C_CCR (Clock control register) Reset value: 0x0000
  // Для выбора Fast Mode (400 КГц) нужно установить бит F/S
  // и в зависимости от указанной частоты необходимо установить предварительный делитель в соответствии с выбранной скоростью обмена
  // Расчёт производится следующим образом:
  // - если выбрано Fast Mode I2C2->CCR |= I2C_CCR_FS, необходимо определить DUTY. Если DUTY:
  // =0, то Tlow/Thigh = 2 => (выбираем Tlow/Thigh = 2)   =1, то Tlow/Thigh = 16/9
  // Тогда Thigh = CCR*TPCLK1, а Tlow = 2*CCR*TPCLK1. Получаем период Tscl = Thigh+Tlow = 3*CCR*TPCLK1 => CCR=Tscl/(3*TPCLK1)
  // при скорости 400 кГц период Tscl = 2,5 мкс, а TPCLK1=1/Fosc = 0,02(7) мкс => CCR=Ti2c/(3*TPCLK1)=2,5/(3*0,02(7))=30=0x1E=0b11110
  // Если выразить через частоту плучим CCR=PCLK1/Fscl/3=30
  //I2C1->CCR &= ~I2C_CCR_CCR;  // предварительно стираем, если там что-то было записано
  I2C2->CCR = I2C_CCR_FS|0x1E; // записываем бит FS и CCR=30=0x1E (DUTY=0)

  // Регистр I2C_TRISE:
  // Maximum rise time in Fast/Standard mode (Master mode) TRISE[5:0] — определяет время нарастания фронта. Рассчитывается по формуле (Tr max/TPCLK1)+1,
  // где Tr max для SM составляет 1000nS, а для FM 300nS,а TPCLK1 — период который рассчитывается как 1/F(APB1). TPCLK1=1/36.0 МГц=27.(7) ns
  // Т.к. мы выбрали Fast Mode и FREQ[5:0]=36 (Tr max/TPCLK1)+1=300/27.(7)+1=12=0x0C
  I2C2->TRISE = 0x0C;

  // и включаем периферию (Peripheral enable)
  I2C2->CR1 |= I2C_CR1_PE;

  // Разрешим генерацию условия ACK после приёма байта
  I2C2->CR1 |= I2C_CR1_ACK;
}
// ****** END Настройка I2C2 *****

// Ожидание наступления события event
// 1. Устанавливаем время таймаута
// 2. Сбрасываем ошибку
// 3. Ждем в цикле, когда установится флаг события
// 4. Если вышло время таймаута, устанавливаем ошибку
// 5. Выходим из функции
#define waitEvent(event)  i2c1.timeout=I2C_WAIT;        \
                          i2c1.error=0;                 \
                          while(!(I2C1->SR1 & event)) { \
                            if (--i2c1.timeout <= 1)  { \
                              i2c1.error=1;             \
                              return;                   \
                            };                          \
                          };

void I2C_Master_Start (void)
{

  // формирование сигнала старт
  I2C1->CR1 |= I2C_CR1_START;
  // устанавливаем значение таймаута
  i2c1.timeout=I2C_WAIT;
  // ждем окончания формирования сигнала "Старт"
  waitEvent(I2C_SR1_SB);
/*
  while(!(I2C1->SR1 & I2C_SR1_SB))
  {
    //
    if (++i2c1.tmCount >= I2C_WAIT_TIME)
    {
      i2c1.fl.TIMEOUT=1;
      i2c1.error=0x01;
      return; //break;  //return 0;
    }
  }; // Флаг сбрасывается при чтении регистра SR1
*/
  (void) I2C1->SR1; // Перед передачей необходимо прочитать регистр SR1, для сброса бита SB.

  //передаем адрес ведомого устройства
  I2C1->DR = ((SSD1306_SLA<<1)&0xFE); // Загружаем в регистр данных DR <- Addr+W;

  // ждём окончания передачи адреса
  waitEvent(I2C_SR1_ADDR);

  while(!(I2C1->SR1 & I2C_SR1_ADDR)){}; // Bit 1 ADDR = 1: End of address transmission
  // This bit is cleared by software reading SR1 register followed reading SR2, or by hardware when PE=0.
  // и сбрасываем бит ADDR (чтением SR1 и SR2):
  (void) I2C1->SR1;
  (void) I2C1->SR2;
}
// **** End I2C_Sart () ****

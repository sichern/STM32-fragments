/*
 * OLED.c
 * Модуль работы с OLED дисплеем 128x64
 * Created: 27.05.2024
 * Author: SSS
 * Дисплей подключен к шине i2c1
 * сам интерфейс i2c1 настроен в i2c.c (настройка выводов, тактирование, скрость приема/передачи и т.д.)
 * Вывод на индикатор организован по строкам. Индикатор "вмещает" 4 Строки.
 * Координата "y" - это 1/2 строки, т.е. можно сместить текст по вертикали на 1/2 строки (на 1 страницу  в терминах контроллера SSD1306)
 *
 */

#include "main.h"

volatile u8 msBuf[MEDIUM_BUFF_SIZE];        // массив для символа Medium

// Инициализация дисплея
void OLED_Init(void)
{
  OLED_Cmd (SSD1306_DISPLAY_OFF);           // Выключаем дисплей.
  OLED_Cmd (SSD1306_SET_DISPLAY_CLOCK);     // Устанавливаем частоту обновления дисплея +
  OLED_Cmd (0x80);                          // в значение 0x80 (по умолчанию).
  OLED_Cmd (SSD1306_SET_MULTIPLEX_RATIO);   // Устанавливаем multiplex ratio (коэффициент мультиплексирования COM выводов) +
  OLED_Cmd (0x3F);                          // в значение 0x3F (по умолчанию).
  OLED_Cmd (SSD1306_SET_DISPLAY_OFFSET);    // Устанавливаем смещение дисплея +
  OLED_Cmd (0x00);                          // в 0 (без смещения)
  OLED_Cmd (SSD1306_SET_START_LINE | 0x00); // Устанавливаем смещение ОЗУ в значение 0 (без смещения).

  OLED_Cmd (SSD1306_CHARGE_DCDC_PUMP);      //  Настраиваем схему питания +
  OLED_Cmd (0x14);                          // (0x14 - включить внутренний DC-DC преобразователь, 0x10 - отключить внутренний DC/DC).

  OLED_Cmd (SSD1306_ADDR_MODE);         //  Устанавливаем режим автоматической адресации +
  OLED_Cmd (0x00);                      // (0x00-горизонтальная, 0x01-вертикальная, 0x10-страничная).
  OLED_Cmd (SSD1306_SET_REMAP_L_TO_R);  //  Устанавливаем режим строчной развертки (слева/направо).
  OLED_Cmd (SSD1306_SET_REMAP_T_TO_D);  //  Устанавливаем режим кадровой развертки (сверху/вниз).

  OLED_Cmd (SSD1306_SET_COM_PINS);    //  Устанавливаем аппаратную конфигурация COM выводов
  OLED_Cmd (0x12);                    // в значение 0x12 (по умолчанию)

  OLED_Cmd (SSD1306_SET_CONTRAST);          //  Устанавливаем контрастность +
  OLED_Cmd (0xCF);                          // в значение 0xCF (допустимы значения от 0x00 до 0xFF).
  OLED_Cmd (SSD1306_SET_PRECHARGE_PERIOD);  //  Настраиваем схему DC/DC преобразователя +
  OLED_Cmd (0xF1);                          // (0xF1 - Vcc снимается с DC/DC преобразователя, 0x22 - Vcc подается извне).
  OLED_Cmd (SSD1306_SET_VCOM_DESELECT);     //  Устанавливаем питание светодиодов VcomH +
  OLED_Cmd (0x40);                          // в значение выше чем по умолчанию (0x30), что увеличит яркость дисплея (допустимые значения: 0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70).

  OLED_Cmd (SSD1306_RAM_ON);      //  Разрешаем отображать содержимое RAM памяти.
  OLED_Cmd (SSD1306_INVERT_OFF);  //  Отключаем инверсию.
  OLED_Cmd (SSD1306_DISPLAY_ON);  //  Включаем дисплей.

  OLED_Clr (0x00); // очистка дисплея
}
// **** End OLED_Init() *****


//TODO:
/*
// Ожидание наступления события event
// 1. Устанавливаем время таймаута
// 2. Сбрасываем ошибку
// 3. Ждем в цикле, когда установится флаг события
// 4. Если вышло время таймаута, устанавливаем ошибку
// 5. Выходим из функции
*/
//TODO: Для отладки пока суммируем ошибку
#define waitEvent(event)        \
  i2c1.timeout=I2C_WAIT;        \
  while(!(I2C1->SR1 & event)) { \
    if (--i2c1.timeout <= 1)  { \
      i2c1.error++;             \
      return;                   \
    };                          \
  };

// Отправка команды на OLED дисплей
void OLED_Cmd(u8 command)
{
  // формирование сигнала старт
  I2C1->CR1 |= I2C_CR1_START;
  // ждем окончания формирования сигнала "Старт"
  //TODO: while(!(I2C1->SR1 & I2C_SR1_SB)){}; // Флаг сбрасывается при чтении регистра SR1
  //TODO: waitEvent(I2C_SR1_SB);  // Флаг сбрасывается при чтении регистра SR1

  while(!(I2C1->SR1 & I2C_SR1_SB))  // ждем окончания формирования сигнала "Старт"
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = START_ERR;       // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута

  (void) I2C1->SR1;       // Перед передачей необходимо прочитать регистр SR1, для сброса бита SB.

  // передаем адрес ведомого устройства
  I2C1->DR = ((SSD1306_SLA<<1)&0xFE); // Загружаем в регистр данных DR <- Addr+W;
  // ждём окончания передачи адреса
  //TODO: while(!(I2C1->SR1 & I2C_SR1_ADDR)){}; // Bit 1 ADDR = 1: End of address transmission
  //TODO: waitEvent(I2C_SR1_ADDR);

  while(!(I2C1->SR1 & I2C_SR1_ADDR))  // ждём окончания передачи адреса
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = ADDR_MCW_ERR;    // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута

  // This bit is cleared by software reading SR1 register followed reading SR2, or by hardware when PE=0.
  // и сбрасываем бит ADDR (чтением SR1 и SR2):
  (void) I2C1->SR1;
  (void) I2C1->SR2;

  // передаем контрольный байт COMAND после которого следует байт команды
  I2C1->DR = SSD1306_COMMAND; // Загружаем в регистр данных контрольный байт COMMAND
  //TODO: while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))){};
  //TODO:waitEvent((I2C_SR1_BTF | I2C_SR1_TXE));

  while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))) // ждем окончания передачи байта COMMAND
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = CMD_WR_ERR;      // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута

  // Бит BTF (Data byte transfer succeeded) Cleared by software reading SR1 followed by either a read or write in the DR register
  // Бит TXE (Data register empty) Cleared by software writing to the DR register
  // и сбрасываем бит BTF чтением SR1 :
  (void) I2C1->SR1;

  // передаём команду
  I2C1->DR = command; // Загружаем в регистр данных команду
  // ожидаем окончания передачи
  //TODO: while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))){};
  //TODO: waitEvent((I2C_SR1_BTF | I2C_SR1_TXE));

  while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))) // ждем окончания передачи байта
    {
      if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
      {
        i2c1.error = DATA_WR_ERR;     // Выдаём ошибку
        i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
        return;                       // выходим
      }
    };
    i2c1.timeout = 0;                 // сбрасываем счётчик таймаута

  // и сбрасываем бит BTF чтением SR1 :
  (void) I2C1->SR1;

  // формируем сигнал “Стоп”
  I2C1->CR1 |= I2C_CR1_STOP;
} //  **** End void OLED_Cmd() ****

// Очистка дисплея:     - Возвращаемое значение: отсутствует.
void OLED_Clr(u8 color) //  Параметр: флаг закрашивания экрана в белый цвет.
{
  u16 b;
  u8 Data;
  if (color)  Data=0xFF; // Заполняем нулями или единицами, в зависимости от состояния флага color.
  else  Data=0x00;

  OLED_Cmd(SSD1306_ADDR_COLUMN);  // установка столбца
  OLED_Cmd(0);                    // Начальный столбец
  OLED_Cmd(127);                  // Конечный столбец
  OLED_Cmd(SSD1306_ADDR_PAGE);    // установка страницы
  OLED_Cmd(0);                    // Начальная страница
  OLED_Cmd(7);                    // Конечная страница

  // формирование сигнала старт
  I2C1->CR1 |= I2C_CR1_START;
  //TODO: while(!(I2C1->SR1 & I2C_SR1_SB)){}; // ждем окончания формирования сигнала "Старт"
  //TODO: waitEvent(I2C_SR1_SB);  // Флаг сбрасывается при чтении регистра SR1
  while(!(I2C1->SR1 & I2C_SR1_SB))  // ждем окончания формирования сигнала "Старт"
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = START_ERR;       // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  // Флаг SB сбрасывается чтением регистра SR1
  (void) I2C1->SR1;       // Перед передачей необходимо прочитать регистр SR1, для сброса бита SB.
  //передаем адрес ведомого устройства
  I2C1->DR = ((SSD1306_SLA<<1)&0xFE); // Загружаем в регистр данных DR <- Addr+W;
  // ждём окончания передачи адреса
  //TODO: while(!(I2C1->SR1 & I2C_SR1_ADDR)){}; // Bit 1 ADDR = 1: End of address transmission (cleared by software reading SR1 register)
  //TODO: waitEvent(I2C_SR1_ADDR);
  while(!(I2C1->SR1 & I2C_SR1_ADDR))  // ждём окончания передачи адреса
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = ADDR_MCW_ERR;    // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  // и сбрасываем бит ADDR (чтением SR1 и SR2):
  (void) I2C1->SR1;
  (void) I2C1->SR2;
  // передаем контрольный байт DATA после которого следует байт данных
  I2C1->DR = SSD1306_DATA;          // Загружаем в регистр данных контрольный байт DATA
  //TODO: while(!(I2C1->SR1 & (I2C_SR1_BTF|I2C_SR1_TXE))){}; // Бит BTF (Data byte transfer succeeded) Cleared by software reading SR1 followed by either a read or write in the DR register
  //TODO: waitEvent((I2C_SR1_BTF | I2C_SR1_TXE));
  while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))) // ждем окончания передачи байта COMMAND
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = CMD_WR_ERR;      // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  // Бит TXE (Data register empty) Cleared by software writing to the DR register
  // и сбрасываем бит BTF чтением SR1 :
  (void) I2C1->SR1;
  //передаём данные
  for (b=0; b<1024; b++)
  {
    I2C1->DR = Data;  // Загружаем в регистр данных байт данных
    // ожидаем окончания передачи
    //TODO: while(!(I2C1->SR1 & (I2C_SR1_BTF|I2C_SR1_TXE))){}; // Бит BTF (Data byte transfer succeeded) Cleared by software reading SR1 followed by either a read or write in the DR register
    //TODO: waitEvent((I2C_SR1_BTF | I2C_SR1_TXE));
    while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))) // ждем окончания передачи байта
      {
        if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
        {
          i2c1.error = DATA_WR_ERR;     // Выдаём ошибку
          i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
          return;                       // выходим
        }
      };
      i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
    // Бит TXE (Data register empty) Cleared by software writing to the DR register
    // и сбрасываем бит BTF чтением SR1 :
    (void) I2C1->SR1;
  }
  // формируем сигнал “Стоп”
  I2C1->CR1 |= I2C_CR1_STOP;
} // ****  End OLED_Clr() ******

// Установка курсора
// Координата "x" - это номер колонки, координата "y" - это начальный номер страницы.
// RAM поделена на 8 страниц, одна страница - 8 бит. т.к. наш символ размером 12х16 бит, то он занимает 2 страницы  =>
// на экран умещается 4 строки (одна строка = 2 страницы)
// при выводе символа указываем начальный номер страницы, равный номер строки, на который хотим вывести символ * 2
// т.е. 0-вая строка - это 0 страница, 1-я строка - 2-я страница, 2 строка - 4-я страница, 3-я строка - 6 страница
void OLED_SetCursor(u8 x, u8 y)
{
  if(x>127) x=127;
  if(y>7) y=7;
  OLED_Cmd(SSD1306_ADDR_COLUMN);  // установка столбца
  OLED_Cmd(x);                    // Начальный столбец
  OLED_Cmd(127);                  // Конечный столбец
  OLED_Cmd(SSD1306_ADDR_PAGE);    // установка страницы
  OLED_Cmd(y);                    // Начальная страница
  OLED_Cmd(7);                    // Конечная страница
} // ****  End OLED_Clr() ******


/////////--------------------------------------------------
// Функция выводит содержимое буфера msBuf[i] на дисплей
// Символ Medium состоит из 24 байт. Ширина символов - 12, высота символов - 16
// Первые 12 байт записываются на странице с места с координатами "х, y"
// Координата "x" - это номер колонки, координата "y" - это номер страницы (1/2 строки).
// Затем переводим курсор на следующую страницу и отправляем следующие 12 байт по координатам "х, у+1"
void OLED_SendMediumSymbol(u8 x, u8 y)
{
  unsigned int i;

// Устанавливаем курсор в точку начала текста.
  OLED_Cmd(SSD1306_ADDR_COLUMN);  // установка столбца
  OLED_Cmd(x);                    // Начальный столбец.
  OLED_Cmd(x+12);                 // Конечный столбец.
  OLED_Cmd(SSD1306_ADDR_PAGE);    // установка страницы
  OLED_Cmd(y);                    // Начальная страница.
  OLED_Cmd(y+1);                  // Конечная страница.

// Отправляем первые 12 байт символа Medium
  // формирование сигнала старт
  I2C1->CR1 |= I2C_CR1_START;
  // ждем окончания формирования сигнала "Старт"
  // TODO:while(!(I2C1->SR1 & I2C_SR1_SB)){}; // Флаг сбрасывается при чтении регистра SR1
  // TODO:waitEvent(I2C_SR1_SB);
  while(!(I2C1->SR1 & I2C_SR1_SB))  // ждем окончания формирования сигнала "Старт"
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = START_ERR;       // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  (void) I2C1->SR1; // Перед передачей необходимо прочитать регистр SR1, для сброса бита SB.
  //передаем адрес ведомого устройства
  I2C1->DR = ((SSD1306_SLA<<1)&0xFE); // Загружаем в регистр данных DR <- Addr+W;
  // ждём окончания передачи адреса
  // TODO:while(!(I2C1->SR1 & I2C_SR1_ADDR)){}; // Bit 1 ADDR = 1: End of address transmission (cleared by software reading SR1 register followed reading SR2)
  // TODO:waitEvent(I2C_SR1_ADDR);
  while(!(I2C1->SR1 & I2C_SR1_ADDR))  // ждём окончания передачи адреса
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = ADDR_MCW_ERR;    // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  // и сбрасываем бит ADDR (чтением SR1 и SR2):
  (void) I2C1->SR1;
  (void) I2C1->SR2;
  //передаем контрольный байт DATA после которого следует байт данных
  I2C1->DR = SSD1306_DATA;  // Загружаем в регистр данных контрольный байт DATA
  // ожидаем окончания передачи
  // TODO:while(!(I2C1->SR1 & (I2C_SR1_BTF|I2C_SR1_TXE))){}; // Бит BTF (Data byte transfer succeeded) Cleared by software reading SR1 followed by either a read or write in the DR register
  // TODO:waitEvent((I2C_SR1_BTF | I2C_SR1_TXE));
  while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))) // ждем окончания передачи байта COMMAND
   {
     if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
     {
       i2c1.error = CMD_WR_ERR;      // Выдаём ошибку
       i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
       return;                       // выходим
     }
   };
   i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  // Бит TXE (Data register empty) Cleared by software writing to the DR register
  // и сбрасываем бит BTF чтением SR1 :
  (void) I2C1->SR1;

  // передаём содержимое первой половины буфера
  for (i=0; i<12; i++)
  {
    I2C1->DR = msBuf[i]; // Загружаем в регистр данных DR байт из буфера
    // ожидаем окончания передачи
    //TODO:while(!(I2C1->SR1 & (I2C_SR1_BTF|I2C_SR1_TXE))){}; // Бит BTF (Data byte transfer succeeded) Cleared by software reading SR1 followed by either a read or write in the DR register
    //TODO:waitEvent((I2C_SR1_BTF | I2C_SR1_TXE));
    while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))) // ждем окончания передачи байта
       {
         if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
         {
           i2c1.error = DATA_WR_ERR;     // Выдаём ошибку
           i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
           return;                       // выходим
         }
       };
       i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
    // Бит TXE (Data register empty) Cleared by software writing to the DR register
    // и сбрасываем бит BTF чтением SR1 :
    (void) I2C1->SR1;
  }
  // формируем сигнал “Стоп”
  I2C1->CR1 |= I2C_CR1_STOP;

  // переводим курсор на следующую страницу с координатами "х, у+1"
  OLED_Cmd(SSD1306_ADDR_COLUMN);  // установка столбца
  OLED_Cmd(x);                    // Начальный столбец.
  OLED_Cmd(x+12);                 // Конечный столбец.
  OLED_Cmd(SSD1306_ADDR_PAGE);    // установка страницы
  OLED_Cmd(y+1);                // Начальная страница.
  OLED_Cmd(y+2);                // Конечная страница.
  // отправляем следующие 12 байт символа Medium
  // формирование сигнала старт
  I2C1->CR1 |= I2C_CR1_START;
  // ждем окончания формирования сигнала "Старт"
  //TODO:while(!(I2C1->SR1 & I2C_SR1_SB)){}; // Флаг сбрасывается при чтении регистра SR1
  //TODO:waitEvent(I2C_SR1_SB);
  while(!(I2C1->SR1 & I2C_SR1_SB))  // ждем окончания формирования сигнала "Старт"
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = START_ERR;       // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  (void) I2C1->SR1; // Перед передачей необходимо прочитать регистр SR1, для сброса бита SB.
  //передаем адрес ведомого устройства
  I2C1->DR = ((SSD1306_SLA<<1)&0xFE); // Загружаем в регистр данных DR <- Addr+W;
  // ждём окончания передачи адреса
  // TODO:while(!(I2C1->SR1 & I2C_SR1_ADDR)){}; // Bit 1 ADDR = 1: End of address transmission (cleared by software reading SR1 register)
  // TODO:waitEvent(I2C_SR1_ADDR);
  while(!(I2C1->SR1 & I2C_SR1_ADDR))  // ждём окончания передачи адреса
  {
   if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
   {
     i2c1.error = ADDR_MCW_ERR;    // Выдаём ошибку
     i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
     return;                       // выходим
   }
  };
   i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  // и сбрасываем бит ADDR (чтением SR1 и SR2):
  (void) I2C1->SR1;
  (void) I2C1->SR2;
  //передаем контрольный байт DATA после которого следует байт данных
  I2C1->DR = SSD1306_DATA;  // Загружаем в регистр данных контрольный байт DATA
  // ожидаем окончания передачи
  //TODO:while(!(I2C1->SR1 & (I2C_SR1_BTF|I2C_SR1_TXE))){}; // Бит BTF (Data byte transfer succeeded) Cleared by software reading SR1 followed by either a read or write in the DR register
  //TODO:waitEvent((I2C_SR1_BTF | I2C_SR1_TXE));
  while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))) // ждем окончания передачи байта COMMAND
  {
    if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
    {
      i2c1.error = CMD_WR_ERR;      // Выдаём ошибку
      i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
      return;                       // выходим
    }
  };
  i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
  // Бит TXE (Data register empty) Cleared by software writing to the DR register
  // и сбрасываем бит BTF чтением SR1 :
  (void) I2C1->SR1;

  // передаём содержимое второй половины буфера
  for (i=12; i<24; i++)
  {
    I2C1->DR = msBuf[i]; // Загружаем в регистр данных DR байт из буфера
    // ожидаем окончания передачи
    //TODO:while(!(I2C1->SR1 & (I2C_SR1_BTF|I2C_SR1_TXE))){}; // Бит BTF (Data byte transfer succeeded) Cleared by software reading SR1 followed by either a read or write in the DR register
    //TODO:waitEvent((I2C_SR1_BTF | I2C_SR1_TXE));
    while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_TXE))) // ждем окончания передачи байта
      {
        if (++i2c1.timeout > I2C_WAIT)  // отсчитываем таймаут, если больше
        {
          i2c1.error = DATA_WR_ERR;     // Выдаём ошибку
          i2c1.timeout = 0;             // Сбрасываем счётчик таймаута
          return;                       // выходим
        }
      };
      i2c1.timeout = 0;                 // сбрасываем счётчик таймаута
    // Бит TXE (Data register empty) Cleared by software writing to the DR register
    // и сбрасываем бит BTF чтением SR1 :
    (void) I2C1->SR1;
  }
  // формируем сигнал “Стоп”
  I2C1->CR1 |= I2C_CR1_STOP;
} // ***** End void OLED_SendMediumSymbol() ****

// ***** Вывод на дисплей целого числа символами из myMediumFont ****
// Координата "x" - это номер колонки, координата "y" - это номер страницы (1/2 строки).
// для чисел цифры нужно перекодировать в коды символов ASCII ("сдвинуть" на 48)
void OLED_PrintNumI (long num, u8 x, u8 y)
{
  u8 buf[10];       // буфер для цифр (10 разрядов, т.е. можно вывести long)
  u8 z;             // номер байта п/п в кодировке символа (в Medium максимум 24)
  int r=0, n, dptr;
// Переводим число в цифры и заносим в буфер. r - количество разрядов в числе, n - цифры, dptr - счетчик разрядов для цикла
  if (num==0)
  {
    buf[r]=0;
    r=1;
  }
  else
  {
    do
    {
      n=num%10;           // выделили цифру из чилса (остаток от деления, например, 347/10=34 остаток 7)
      buf[r] = n;         // заносим в буфер полученные цифры, начиная с младшего разряда
      r++;
    }
    while (num /= 10);    // делим на 10 пока не получим 0 (347/10=34 r=1, 34/10=3 r=2, 3/10=0 r=3) в результате buf[3]={7,4,3}
  }
// цикл для количества разрядов
  for (dptr=r-1; dptr>=0; dptr--)     // выводим цифры на дисплей, начиная со старшего разряда
  {
//    buf[dptr] += 0x30;  // Если цифры перекодировать отдельно, то в строке ниже вместо +16 нужно записать -32
    // символы цифр (первый - это "0") в таблице myMediumFont начинаются с myMediumFont[24*(buf[dptr]+16)+z+4]=[24*16+4]=[24*16+4]=[388],
    // ** УДАЛИЛ! ** 4 - это смещение, где записаны ширина символов, высота символов, код первого символа, количество символов
    // т.е. символ нуля начинается с myMediumFont[388] и заканчиватся myMediumFont[388+23]=[411]
    // символ единицы - начинается с myMediumFont[412] и заканчиватся myMediumFont[412+23]=[435] т.д.
    // в примере "3" начинается с myMediumFont[460], занесли 24 байта и передали их SendMediumSymbol, потом таким же образом "4" и "7"
    for (z=0; z<24; z++) msBuf[z]=(myMediumFont[24*(buf[dptr]+16)+z]); // перекодируем цифры в символы ASCII и заносим в буфер msBuf[] из таблицы шрифта код символа
    OLED_SendMediumSymbol(x,y);      // передаём Medium_Symbol на экран
    x+=12;                           // сдвигаем координату х для следующего символа
    if (x>115)                       // если x>115 то уже не поместится в строчку, поэтому увеличиваем y
    {
      x=0;
      y+=2;
      if (y>7) y=0;
    }
  }
} // End OLED_printNumI();

// Вывод на дисплей целого числа символами из myDigs[]
// для чисел цифры нужно перекодировать в коды символов
// коды символов начинаются с "0", поэтому перекодировать в ASCII не нужно
// Координата "x" - это номер колонки, координата "y" - это номер страницы (1/2 строки).
void OLED_PrintNum (long num, u8 x, u8 y)
{
  u8 buf[10];   // буфер для цифр (10 разрядов, т.е. можно вывести long)
  u8 z;         // номер байта п/п в кодировке символа (в Medium максимум 24)
  int r=0, dptr, n;

  if (num==0)
  {
    buf[r]=0;
    r=1;
  }
  else
  {
    do
    {
      n=num%10;
      buf[r] = n;
      r++;
    }
    while (num /= 10);    //
  }

  for (dptr=r-1; dptr>=0; dptr--)
  {
    for (z=0; z<24; z++)
    {
      msBuf[z]=(myDigs[24*buf[dptr]+z]);  // заносим в буфер msBuf[] из таблицы шрифта myDigs код символа
    }
    OLED_SendMediumSymbol(x,y);           // передаём Medium_Symbol на экран
    x+=12;                                // сдвигаем координату х для следующего символа
    if (x>115)                            // если x>115 то уже не поместится в строчку, поэтому увеличиваем y
    {
      x=0;
      y+=2;
      if (y>7) y=0;
    }
  }
} // End OLED_PrintNum();

// Вывод текста на дисплей
// Координата "x" - это номер колонки, координата "y" - это номер страницы (1/2 строки).
void OLED_Print (char *txt, u8 x, u8 y)
{
  u16 stl;
  u8 z;

  stl = strlen(txt);                // вычисляем длину строки

#ifdef TXT_WIN1251
  for (int cnt=0; cnt<stl; cnt++)   // цикл для количества символов = длине строки
  {
    for (z=0; z<24; z++)            // цикл для количества байт в символе (Символ Medium состоит из 24 байт)
    {
      if (txt[cnt] >= 0xC0 && txt[cnt] <= 0xFF)  {msBuf[z]=(myMediumFont[24*(txt[cnt]-96)+z]);} // Если код текущего символа = 192...255 - буквы «А»...«я», нужно преобразовать в 96...159
      // коды символов в таблице myMediumFont определяются следующим образом 24*(txt[cnt]-32-64)+z] :
      // txt[cnt] - код символа в кодировке ASCII + 1251
      // 24 - кол-во байт в символе (строка в таблице - это один символ),
      // 32 - смещение кода символа в ASCII относительно строки в таблице,
      // 64 - смещение кода символа в кодировке 1251 относительно строки в таблице,
      // общее смещение 32+64=96, а txt[cnt]-32-64  это код символа (строка) в таблице символов myMediumFont
      // ** УДАЛИЛ! ** - 4 - смещение кода символа в таблице myMediumFont относительно 0, потому что первые 4 байта - служебные - ** УДАЛИЛ! **
      // В результате получаем адрес начала символа в таблице, в цикле заносим в буфер msBuf[z] 24 байта символа для посылки

      else if (txt[cnt] == 0xA8)   {msBuf[z]=(myMediumFont[24*160+z]);}  // Если код текущего символа == 168 - это буква «Ё», нужно преобразовать в 160
      else if (txt[cnt] == 0xB8)   {msBuf[z]=(myMediumFont[24*161+z]);}  // Если код текущего символа == 184 - это буква «ё», нужно преобразовать в 161
      else msBuf[z]=(myMediumFont[24*(txt[cnt]-32)+z]);
    } // конец цикла для количества байт в символе
    OLED_SendMediumSymbol(x,y);     // передаём Medium_Symbol на экран
    x+=12;                          // сдвигаем координату х для следующего символа
    if (x>115)                      // если x>115 то символ уже не поместится в строчку, поэтому увеличиваем y
    {
      x=0;
      y+=2;
      if (y>7) y=0;                 // если y>7, то страницы закончились, возвращаем y в начало
    } // конец цикла для количества байт в символе
  } // конец цикла для количества символов

#else
  for (int cnt=0; cnt<stl; cnt++)   // цикл для количества символов = длине строки
  {
    for (z=0; z<24; z++)            // цикл для количества байт в символе (Символ Medium состоит из 24 байт)
    {
      if (txt[cnt] >= 0x80 && txt[cnt] <= 0xAF)  {msBuf[z]=(myMediumFont[24*(txt[cnt]-96)+z]);}     // Если код текущего символа = 128...175 - буквы «А»...«п», нужно преобразовать в 96...143
      else if (txt[cnt] >= 0x80 && txt[cnt] <= 0xAF) {msBuf[z]=(myMediumFont[24*(txt[cnt]-80)+z]);} // Если код текущего символа = 224...241 - буквы «р»...«ё», нужно преобразовать в 144...161
      else msBuf[z]=(myMediumFont[24*(txt[cnt]-32)+z]);
// байты для "отправки" символа берём из таблицы шрифта myMediumFont[],
// где адрес в таблице равен = (код символа в кодировке ASCII 866 минус 32 (код первого символа в таблице))*24 + z (порядковый номер байта символа)
// умножаем на 24 потому что символ состоит из 24 байт, например:
// - если "1" - код символа ASCII - 49, z=0 (первый байт символа)  => 24*(49-32)+0=408 - адрес первого байта символа "1" в таблице myMediumFont[]
    }
    OLED_SendMediumSymbol(x,y);         // передаём Medium_Symbol на экран
    x+=12;                                // сдвигаем координату х для следующего символа
    if (x>115)                            // если x>115 то символ уже не поместится в строчку, поэтому увеличиваем y
      {
        x=0;
        y+=2;
        if (y>7) y=0;                     // если y>7, то страницы закончились, возвращаем y в начало
      }
  }
#endif
} // end OLED_print()



/*********************
 * @file  TFT.c
 * Модуль работы с TFT дисплеем (SPI)
 * Author: SChern
 * @version v1.0
 * @date    18.07.2023
**********************/

#include "main.h"

extern void delay_ms(u32); // для отсчёта задержки


///----------------------- TFT SPI  -------------------
void TFT_Init(void)
{
  // Для реализации интерфейса для TFT дисплея кроме SPI понадобятся дополнительные сигналы:
  // CS (PA2) – выбор чипа. Активный уровень низкий.
  // RESET (PA3)– аппаратный сброс.
  // DC (PA4)– выбор типа записываемого в модуль слова – данные "1" или команда "0" (возможные обозначения этого вывода – A0, RS).

  //Включаем тактирование GPIOA, т.к. сигналы выведены на PORT GPIOA
  //RCC->APB2ENR |= RCC_APB2ENR_IOPAEN; // уже включено при настройке портов входа-выхода (Ext_DIO.c)

  // Конфигурация выводов: !!!!! При конфигурации портов - по умолчанию CNFy[1:0]=b01 - Floating input !!!!!!!!
  // MODEy[1:0] = 0b11 - выход 50 МГц, после сброса MODEy[1:0] = 0b00: Input mode (reset state)
  // Для выходов In output mode (MODE[1:0] > 00):
  //  CNFy[1:0] -> 00: General purpose output push-pull
  // Для для всех сигналов - выход в режиме Push-pull -> настраиваем CNFy[1:0]= 0b00
  TFT_PORT -> CRL &= ~(GPIO_CRL_CNF4_0 | GPIO_CRL_CNF3_0 | GPIO_CRL_CNF2_0); // сбрасываем в ноль бит CNFy[0], т.к. по умолчанию CNFy[1:0]=0b01
  // или как вариант  очищаем оба бита - CNFy[1:0]=0b00
  // GPIOA->CRL &= ~(GPIO_CRL_CNF4 | GPIO_CRL_CNF3 | GPIO_CRL_CNF2);

  TFT_PORT -> CRL |= GPIO_CRL_MODE4|GPIO_CRL_MODE3|GPIO_CRL_MODE2;  // устанавливаем  PA4, PA3, PA2 MODEy[1:0] = 0b11, CNFy[1:0]= 0b00
  TFT_PORT -> ODR |= GPIO_ODR_ODR4|GPIO_ODR_ODR3;                   // Выходы  DC (PA4), RESET (PA3) устанавливаем в "1" при инициализации
  //delay_ms(120);

  TFT_Cmd(ST7735_SWRESET); // программный сброс (0x01)
  delay_ms(12);

  TFT_Cmd(ST7735_SLPOUT); // после сброса дисплей спит - даем команду проснуться (0x11)
  delay_ms(12);

  TFT_Cmd(ST7735_COLMOD); // режим цвета (0x3A): Interface pixel format
  TFT_Data8(0x05);        // 16 бит

  TFT_Cmd(ST7735_MADCTL); // направление вывода изображения (0x36): Memory data access control
  TFT_Data8(0x00);        // после сброса 0x00 - слева направо, сверху вниз, вертикальное обновление экрана сверху вниз, порядок цветов RGB, горизонтальное обновление экрана слева направо

  // TFT_Cmd(0xB1); // Frame Rate Control -?
  //Send_DAT16(0x000F);
  //Send_DAT16(0x000F);
  //Send_DAT16(0x000F);

  TFT_Cmd(ST7735_DISPON); // включаем изображение (0x29)
} // end TFT_Init()

void TFT_Cmd(u8 cmd) //отправка команды
{
  TFT_COMMAND;        									// Сброс выхода DC в "0" (команда)

  SPI1->CR1 &= ~SPI_CR1_DFF;						// Размер кадра SPI 8 bit

  while (!(SPI1->SR & SPI_SR_TXE)){};	// ждём, пока не освободится Tx буфер
  SPI1->DR = cmd;												// записываем в регистр данных команду

  while ((SPI1->SR & SPI_SR_BSY)){}; 	// ждём когда закончится передача  (флаг занятости SPI "0" - не занят)
} // end TFT_Cmd()

void TFT_Data8(u8 data) // отправка данных 8 бит
{
  TFT_DATA;                   					// Установка выхода DC в "1" (данные)

  SPI1->CR1 &= ~SPI_CR1_DFF;						// Размер кадра SPI 8 bit

  while (!(SPI1->SR & SPI_SR_TXE)){};	// ждём, пока не освободится Tx буфер
  SPI1->DR = data;            					// записываем данные в регистр данных

  while (!(SPI1->SR & SPI_SR_TXE));
  while ((SPI1->SR & SPI_SR_BSY)){}; 	// ждём когда закончится передача
} // end TFT_Data8()

void TFT_Data16(u16 data) // отправка данных 16 бит
{
  TFT_DATA;															// Установка выхода DC в "1" (данные)

  SPI1->CR1 |= SPI_CR1_DFF;							// Размер кадра SPI 16 bit

  while (!(SPI1->SR & SPI_SR_TXE)){};	// ждём, пока не освободится Tx буфер
  SPI1->DR = data;											// записываем данные в регистр данных

  while ((SPI1->SR & SPI_SR_BSY)){}; 	// ждём когда закончится передача
} // end TFT_Data16()

// определение области экрана для заполнения (display space)
void TFT_ds(u8 startX, u8 startY, u8 stopX, u8 stopY)
{
// Каждая координата имеет размерность 16 бит, но разрешение дисплея всего 160х128, поэтому старшую половину можно смело записывать нулями.
  TFT_Cmd(ST7735_CASET); // установка адреса столбца или координаты X
//записываем 2 байта 16-битного значения начального адреса столбца
  TFT_Data8(0x00);
  TFT_Data8(startX);
//записываем 2 байта 16-битного значения конечного адреса столбца
  TFT_Data8(0x00);
  TFT_Data8(stopX);

  TFT_Cmd(ST7735_RASET); // установка адреса строки или координаты Y
//записываем 2 байта 16-битного значения начального адреса строки
  TFT_Data8(0x00);
  TFT_Data8(startY);
//записываем 2 байта 16-битного значения конечного адреса строки
  TFT_Data8(0x00);
  TFT_Data8(stopY);
} // end TFT_ds()

// заполнение прямоугольной области экрана заданным цветом
void TFT_FillRect(u8 startX, u8 startY, u8 stopX, u8 stopY, u16 color)
{
  unsigned char y; // текущие координаты
  unsigned char x;
  TFT_ds(startX, startY, stopX, stopY); // определение области экрана для заполнения

//команда записи в ОЗУ и вывода на дисплей
  TFT_Cmd(ST7735_RAMWR);

  for (y=startY;y<stopY+1;y++)
  {
    for (x=startX;x<stopX+1;x++)
    {
      TFT_Data16(color);
    }
  }
} // end TFT_FillRect()
// установка адреса выводимого пикселя в 16 битном формате
void TFT_setCursor(u16 x1, u16 y1, u16 x2, u16 y2)
{
  TFT_Cmd(ST7735_CASET);
  TFT_Data16(x1);
  TFT_Data16(x2);

  TFT_Cmd(ST7735_RASET);
  TFT_Data16(y1);
  TFT_Data16(y2);
}
// вывод пиксела
void TFT_pix(u8 x, u8 y, u16 color)
{
  TFT_ds(x, y, x, y);
  TFT_Cmd(ST7735_RAMWR);
  TFT_Data16(color);
}
// рисование прямоугольника (не заполненного)
void TFT_Rect(u8 x1, u8 y1, u8 x2, u8 y2, u16 color)
{
  TFT_FillRect(x1,y1, x2,y1, color);
  TFT_FillRect(x1,y2, x2,y2, color);
  TFT_FillRect(x1,y1, x1,y2, color);
  TFT_FillRect(x2,y1, x2,y2, color);
}
// рисование линии
void TFT_Line(u8 x1, u8 y1, u8 x2, u8 y2, u16 color)
{
signed char   dx, dy, sx, sy;
unsigned char  x,  y, mdx, mdy, l;

  if (x1==x2) { // быстрая отрисовка вертикальной линии
    TFT_FillRect(x1,y1, x1,y2, color);
    return;
  }

  if (y1==y2) { // быстрая отрисовка горизонтальной линии
    TFT_FillRect(x1,y1, x2,y1, color);
    return;
  }

  dx=x2-x1; dy=y2-y1;

  if (dx>=0) { mdx=dx; sx=1; } else { mdx=x1-x2; sx=-1; }
  if (dy>=0) { mdy=dy; sy=1; } else { mdy=y1-y2; sy=-1; }

  x=x1; y=y1;

  if (mdx>=mdy) {
     l=mdx;
     while (l>0) {
         if (dy>0) { y=y1+mdy*(x-x1)/mdx; }
            else { y=y1-mdy*(x-x1)/mdx; }
         TFT_pix(x,y,color);
         x=x+sx;
         l--;
     }
  } else {
     l=mdy;
     while (l>0) {
        if (dy>0) { x=x1+((mdx*(y-y1))/mdy); }
          else { x=x1+((mdx*(y1-y))/mdy); }
        TFT_pix(x,y,color);
        y=y+sy;
        l--;
     }
  }
  TFT_pix(x2, y2, color);
}

/* вывод символа
 x, y - координаты
 с - символ
 chrColor - цвет символа
 bkgColor - цвет фона за символом
 font - массив шрифта
*/
void TFT_Putchar(u16 x, u16 y, char c, u16 chrColor, u16 bkgColor, u8 *font)
{
   u8 j, x_dw, w, x_size, y_size, firstChar;
   u16 i, addrSymbol;
   u8 Data;
   // символ в таблице шрифтов закодирован в байтах "по горизонтали", т.е. чтобы отобразить символ 16х16 нужно 16 строк байтов по 2x8=16 пикселей в строке
   // получается вывели 2 байта в одной строке, потом ещё 2 байта в следующей строке и так 16 строк
   // если шрифт 16х16 нужно 32 байта - (256 пикселей)
  x_size = font[0];     // ширина символа
  y_size = font[1];     // высота символа
  firstChar = font[2];  // код первого символа
//   numchars=font[3];  // количество символов
  x_dw = x_size/8;      // количество целых байт, которое занимает символ по "ширине" (должно быть кратно 8)
  addrSymbol = (c-firstChar)*(x_dw*y_size)+4;
// определяем адрес символа в массиве шрифта = код символа в ASCII минус код первого символа  + 4 (начало символа в таблице)т.к. первые 4 символа в массиве служебные
//  потом (код символа в ASCII минус код первого символа) умножаем на (количество байт символа по "ширине" умноженное на количество бит по "высоте")+ 4
// т.к. первые 4 символа в массиве служебные

  TFT_ds(x, y, x+x_size-1, y+y_size-1); // определяем координаты начала и конца символа
  TFT_Cmd(ST7735_RAMWR);                // команда  записи в RAM дисплея (вывод на дисплей)
// Шрифт выводится по строкам. Если размер по х=16, то будет выводить по два байта в каждой строке (см. x_dw) => символы кодируются кратно байтам по х.
// Если символ шириной 12 пикселей  - ?
  for(i=0; i<(x_dw*y_size); i+=x_dw)    // "перебираем" байты (всего (2 байта)*(количество строк)высоту символа )
  {
    for(w = 0; w < x_dw; w++)
    {
      Data = 0;
      Data = font[addrSymbol+i+w];
      for(j = 0; j < 8; j++)    // "перебираем" биты
      {
        if(Data & 0x80)         // если старший бит =1
        {
          TFT_Data16(chrColor); // "закрашиваем" его цветом символа
        }
        else                    // если старший бит =0
        {
          TFT_Data16(bkgColor); // "закрашиваем" его цветом фона
        }
        Data <<= 1;             // сдвигаем влево код
      }
    }
   }
}

/* вывод строки
 x, y - координаты начала строки
 s - строка
 chrColor - цвет символа
 bkgColor - цвет фона за символом
 font - массив шрифта
*/
void TFT_PutString(u8 x, u8 y, char *s, u16 chrColor, u16 bkgColor, u8 *font)
{
/*
  u16 stl;

  stl = strlen(s);

  for (int cnt=0; cnt<stl; cnt++)
      TFT_Putchar(x + (cnt*font[0]), y, *s++, chrColor, bkgColor, font);

*/
  while(*s != 0) // ждём символа "конец строки"
  {
    TFT_Putchar(x, y, *s++, chrColor, bkgColor, font); // выводим очередной символ
    x += font[0]; // сдвигаем координату х на ширину символа
  }
}

/* вывод изображения
 x, y - координаты
 img - массив изображения
 w - ширина
 h - высота
*/
void TFT_Image(u8 x, u8 y,  u16* img, u16 w, u16 h)
{
  u16 s, size;
  size = (w*h);
  TFT_ds(x, y, x+w-1, y+h-1);
  TFT_Cmd(ST7735_RAMWR);
// через for
  for(s=0; s<size; s++)
  {
    TFT_Data16(img[s]); // TFT_Data16(img++) - можно записать так
  }
/*
  //  через while()
  while(s++ < size)
  {
    TFT_Data16(&img[s]); // TFT_Data16(img++) - можно записать так
  }
*/
} // end TFT_Image()

// Вывод целых чисел
void TFT_PutNumI(u8 x, u8 y, long num, u16 chrColor, u16 bkgColor, u8 *font)
{
  u8 buf[10];
//  u8 z;
//  char st[27];
//  int stl;
  int r=0, dptr, n;
// Переводим число в цифры и заносим в буфер. r - количество разрядов в числе, n - цифры
  if (num==0)
  {
    buf[r]=0;
    r=1;
  } // end if()
  else
  {
    do
    {
      n=num%10;
      buf[r] = n;
      r++;
    }
    while (num /= 10);    //
  } // end else

  for (dptr=r-1; dptr>=0; dptr--)   // цикл для количества разрядов
  {
      buf[dptr] += 0x30;                                      // перекодируем цифры в символы ASCII
      TFT_Putchar(x, y, buf[dptr], chrColor, bkgColor, font); // отправляем на дисплей
      x+=16;              // сдвигаем координату х для следующего символа
      if (x>112)          // если x>112 то символ уже не поместится в строчку, поэтому увеличиваем y
        {
          x=0;
          y+=16;          // если x>112 то символ уже не поместится в строчку, поэтому увеличиваем y
          if (y>144) y=0; // если y>144, то страницы закончились, возвращаем y в начало
        }
  } // end for
} // end TFT_PutNumI()

// ----------------------- TFT SPI -------------------


// Примеры:
/*
	TFT_FillRect(0, 0, TFTWIDTH-1, TFTHEIGHT-1, CYAN);  // "заливаем" экран заданным цветом
	TFT_PutString(0,0,  "01234567", WHITE, BLACK, BigFont);
	TFT_PutString(0,16, "Big Text", WHITE, BLUE, BigFont);
	TFT_PutNumI(0,112, num, BLACK, WHITE, BigFont);     // вывод целого числа num
	TFT_Image(0, 30, tit1, 128, 92 ); 									// вывод изображения (синичка)
*/
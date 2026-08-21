
// TFT SPI st7735 Defs

// Для реализации интерфейса для TFT дисплея кроме SPI понадобятся дополнительные сигналы:
// CS – GPIOA Pin_2 - выбор чипа. Активный уровень низкий.
// DC – GPIOA Pin_4 - выбор типа записываемого в модуль слова – данные или команда. Возможны и иные обозначения этого вывода – A0, RS.

// RESET – GPIOA Pin_3 -аппаратный сброс.
// В состав команд ST7735 входит команда программного сброса, так что на этом выводе можно сэкономить.
// Однако, следует иметь в виду, что для некоторых регистров контроллера значения по аппаратному и программному сбросу не совпадают

// Определение выводов:
#define TFT_PORT GPIOA
#define CS_TFT 	(uint32_t)0x00000004  // Выход CS – выбор чипа. Активный уровень низкий - Port x bit 2 */
#define RES_TFT (uint32_t)0x00000008	// Выход RESET – Port x bit 3
#define TFT_DATA    TFT_PORT->BSRR = GPIO_BSRR_BS4; // Установка выхода DC в "1" (данные)
#define TFT_COMMAND TFT_PORT->BRR = GPIO_BRR_BR4;   // Установка выхода DC в "0" (команда)
// Размер экрана
#define TFTWIDTH 128
#define TFTHEIGHT 160
// Базовые команды:
#define ST7735_SWRESET	0x01 // программный сброс
#define ST7735_SLPIN	0x10 // перевод в спящий режим - исполняется по сбросу/подаче питания
#define ST7735_SLPOUT	0x11 // выход из спящего режима
#define ST7735_PTLON	0x12 // выбор рабочей области дисплея. Использование команды PTLON в комбинации с PTLAR (30h) активизирует только часть дисплея по высоте (остальная часть выключена)
#define ST7735_NORON	0x13 // полноэкранный режим - включается по сбросу/подаче питания
#define ST7735_INVOFF	0x20 // выключение инверсии дисплея
#define ST7735_INVON	0x21 // включение инверсии дисплея
#define ST7735_GAMSET	0x26 // выбор гаммы цветов
#define ST7735_DISPOFF	0x28 // выключение дисплея - исполняется по сбросу/подаче питания дисплей отключается
#define ST7735_DISPON	0x29 // включение дисплея
#define ST7735_CASET	0x2A // установка начального (параметр XS) и конечного (параметр XE) адресов столбцов (иначе – координаты Х)
#define ST7735_RASET	0x2B // установка начального (параметр YS) и конечного (параметр YE) адресов строк  – координаты Y
#define ST7735_RAMWR	0x2C // команда записи данных в ОЗУ (вывода на дисплей). Для того, чтобы дисплей воспринял данные, необходимо послать команду (0x2C)
#define ST7735_MADCTL	0x36 // установка режима адресации - определяет ориентацию изображения на экране. После команды передается 1 байт данных, отвечающих за настройку.
#define ST7735_COLMOD	0x3A // установка формата слова, определяющего цвет пикселя. После команды передается 1 байт данных, в котором 3 первых бита используются для задания формата (011 - RGB444, 101 - RGB565, 110 - RGB666)

//--------------------------------------------------------------
// Стандартные цвета
// 16-битный цветовой режим(R5G6B5) 
// Red   (5bit) -> Bit15-Bit11
// Green (6bit) -> Bit10-Bit5
// Blue  (5bit) -> Bit4-Bit0
#define WHITE	0xFFFF
#define RED		0xF800
#define GREEN	0x07E0
#define BLUE	0x001F
#define BLACK	0x0000
#define CYAN	0x07FF
#define MAGENTA	0xF81F
#define YELLOW	0xFFE0
#define DARKBLUE 0x1928
#define GREY	0xF7DE

// Прототипы функций
void TFT_Init(void);
void TFT_Cmd(u8 cmd);
void TFT_Data8(u8 data);
void TFT_FillRect(u8 startX, u8 startY, u8 stopX, u8 stopY, u16 color);
void TFT_Image(u8 x, u8 y, u16 *img, u16 w, u16 h);
void TFT_PutString(u8 x, u8 y, char *s, u16 chrColor, u16 bkgColor, u8 *font);
void TFT_Putchar(u16 x, u16 y, char chr, u16 chrColor, u16 bkgColor, u8 *font);
void TFT_ds(u8 startX, u8 startY, u8 stopX, u8 stopY);
void TFT_pix(u8 x, u8 y, u16 Color);
void TFT_Rect(u8 x1, u8 y1, u8 x2, u8 y2, u16 color);
void TFT_Line(u8 x1, u8 y1, u8 x2, u8 y2, u16 color);
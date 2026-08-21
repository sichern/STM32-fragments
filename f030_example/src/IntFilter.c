/*
 * IntFilter.c
 * Цифровой интегральный фильтр
 * Created: 13.05.2025
 * Author: SSS
 */


#include "main.h"

uint16_t IntFilter(Filter_t *f, uint16_t data)
{
	f->dacc = f->dacc + data - f->dout;
	f->dout = f->dacc/f->k;
	return f->dout;
}

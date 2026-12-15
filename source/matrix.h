#ifndef MATRIX_H
#define MATRIX_H

#define MATRIX_ROWS 8
#define MATRIX_WIDTH 16

void matrix_init(void);
void matrix_clear(void);
void matrix_shift_left(unsigned char column);
void matrix_scan(unsigned char row);

#endif

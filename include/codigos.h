#ifndef CODIGOS_H
#define CODIGOS_H

#include <stdbool.h>

/* U10: codigos canjeables por datos (assets/data/codigos.txt).
   Recompensa unica por codigo (persistida como "cod:<id>"). */

#define CODIGO_INPUT_MAX 23

void CodigosLoad(void);
int  CodigosCount(void);
int  CodigosDoneCount(void);
/* Test: fuerza recarga de catalogo + estado de canjes del save. */
void CodigosResetForTest(void);

/* Intenta canjear el codigo introducido. Devuelve el mensaje para el
   toast y true si el canje tuvo efecto (nuevo). */
bool CodigosRedeem(const char *input, char *msgOut, int msgMax);

#endif

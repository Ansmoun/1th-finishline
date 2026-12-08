#ifndef CREDITS_H
#define CREDITS_H

#include <stdbool.h>

/* Creditos de assets en pantalla (data-driven: assets/data/creditos.txt,
   generado por tools/gen_creditos.py). Si el archivo falta, la pantalla
   muestra un aviso y el juego sigue. */
bool CreditsLoad(const char *path);
int CreditsCount(void);
const char *CreditsLine(int i);          /* NULL fuera de rango */
bool CreditsLineIsHeader(int i);         /* linea "== SECCION" */

#endif

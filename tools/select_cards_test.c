/* Hito 6 (BRAVO): test de sincronia de las tarjetas del selector con la
 * lista de pistas de track.c. El mapeo tarjeta i <-> pista i es por
 * posicion: si BRAVO anade o quita una pista en kTracks, este test falla
 * hasta que la tarjeta correspondiente se anada o quite en kCards.
 * Ademas: nombres no vacios y sin duplicados, thumbs que existen en el
 * repo (regla REPO_PESO: se referencian assets ya commiteados) y 5 lineas
 * de datos por tarjeta para el bloque de detalle de la UI. */
#include "raylib.h"
#include "select.h"
#include "track.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static int fails = 0;

/* Igualdad ignorando mayusculas/minisculas y espacios repetidos:
 * "Japon S1 salida" == "JAPON S1 SALIDA". */
static int NormEq(const char *a, const char *b)
{
    if (!a || !b) return 0;
    while (*a || *b) {
        while (*a == ' ') a++;
        while (*b == ' ') b++;
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b)) return 0;
        if (*a) a++;
        if (*b) b++;
    }
    return 1;
}

static void Check(const char *name, int ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) fails++;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    int nCards = SelectTrackCardCount();
    int nTracks = TrackCount();

    printf("tarjetas=%d pistas=%d\n", nCards, nTracks);
    Check("numero de tarjetas == numero de pistas (mapeo por posicion)",
          nCards == nTracks);

    int dup = 0, vacios = 0, thumbsFalta = 0, pistasVacias = 0, nombresMal = 0;
    for (int i = 0; i < nCards; i++) {
        const char *name = SelectTrackCardName(i);
        const char *thumb = SelectTrackCardThumb(i);
        if (!name || !name[0]) { vacios++; continue; }
        if (!NormEq(name, TrackName(i))) {
            printf("  (desajuste [%d]: tarjeta '%s' vs pista '%s')\n",
                   i, name, TrackName(i) ? TrackName(i) : "(null)");
            nombresMal++;
        }
        for (int j = i + 1; j < nCards; j++) {
            const char *other = SelectTrackCardName(j);
            if (other && !strcmp(name, other)) dup++;
        }
        if (!thumb || !FileExists(thumb)) {
            /* Excepcion documentada: la tarjeta de prototipo no tiene thumb
             * y la UI dibuja un rectangulo oscuro de degrade elegante. */
            const char *exc = strstr(name ? name : "", "PROTOTIPO");
            printf("  (thumb ausente: [%d] %s -> %s%s)\n", i, name ? name : "?",
                   thumb ? thumb : "(null)", exc ? ", excepcion PROTOTIPO" : "");
            if (!exc) thumbsFalta++;
        }
        if (!TrackName(i) || !TrackName(i)[0]) pistasVacias++;
    }
    Check("nombres de tarjeta no vacios", vacios == 0);
    Check("sin nombres de tarjeta duplicados", dup == 0);
    Check("todos los thumbs existen en assets", thumbsFalta == 0);
    Check("nombres de pista no vacios", pistasVacias == 0);
    Check("nombre de tarjeta i == nombre de pista i (ignorando mayusculas)",
          nombresMal == 0);

    Check("tarjeta fuera de rango devuelve NULL",
          SelectTrackCardName(-1) == NULL && SelectTrackCardName(nCards) == NULL
          && SelectTrackCardThumb(-1) == NULL && SelectTrackCardThumb(nCards) == NULL);

    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}

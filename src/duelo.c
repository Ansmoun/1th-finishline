#include "duelo.h"

/* Puesto del jugador al liquidar vuelta: 1 si gana el duelo, 2 si el
   rival lo supera (vuelta mas lenta sin haber roto su SP) o si el
   rival rompio la barra del jugador. */
int DuelRank(bool rivalActive, int rivalLaps, float rivalLast,
             float playerLast, float spRival, float spPlayer)
{
    int pos = 1;
    if (rivalActive && rivalLaps > 0 && playerLast > rivalLast
        && !(spRival <= 0.01f && spPlayer > 0.01f))
        pos = 2;
    if (rivalActive && spPlayer <= 0.01f)
        pos = 2;
    return pos;
}

/* Veredicto del duelo al liquidar vuelta (con rival activo garantizado). */
bool DuelBeatRival(int rivalLaps, float rivalLast, float playerLast,
                   float spRival, float spPlayer)
{
    bool beat = rivalLaps == 0 || playerLast <= rivalLast;
    if (rivalLaps > 0) {
        if (spRival <= 0.01f && spPlayer > 0.01f)
            beat = true;
        else if (spPlayer <= 0.01f)
            beat = false;
    }
    return beat;
}

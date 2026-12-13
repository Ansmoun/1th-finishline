/* Hito 10: cinematicas — data-driven, keyframes, skip.
 * usage: cine_test
 */
#include "raylib.h"
#include "cine.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

int main(void)
{
    InitWindow(320, 200, "cine_test");

    /* las 2 cinematicas de ejemplo cargan desde datos */
    bool l0 = CineLoad("intro");
    bool l1 = CineLoad("presentacion");
    char buf[96];
    snprintf(buf, sizeof(buf), "intro kf=%d dur=%.1f", CineKeyCount(),
             CineDuration());
    Check("datos: intro", l0 && CineKeyCount() == 5 && CineDuration() > 5.0f, buf);
    int kfPres = CineKeyCount();
    float durPres = CineDuration();
    snprintf(buf, sizeof(buf), "presentacion kf=%d dur=%.1f", kfPres, durPres);
    Check("datos: presentacion", l1 && kfPres == 5 && durPres > 6.0f, buf);

    /* Hito 10: la cinematica de llegada (sprint ganado) tambien carga */
    bool l2 = CineLoad("llegada");
    int kfLle = CineKeyCount();
    float durLle = CineDuration();
    snprintf(buf, sizeof(buf), "llegada kf=%d dur=%.1f", kfLle, durLle);
    Check("datos: llegada", l2 && kfLle == 3 && durLle > 2.5f && durLle < 3.5f,
          buf);

    /* reproduccion keyframe a keyframe: la sonda cruza los 5 */
    CinePlay("intro", (Vector3){ 100.0f, 2.0f, 200.0f }, 0.5f);
    int crossed = 0;
    int lastIdx = -1;
    float dt = CineDuration() / 200.0f;
    Vector3 prevPos = { 0 };
    bool moved = false;
    while (CineUpdate(dt)) {
        if (CineLastKeyIdx() > lastIdx) {
            lastIdx = CineLastKeyIdx();
            crossed++;
        }
        Camera3D p = CinePose();
        if (!moved && (fabsf(p.position.x - prevPos.x) > 1e-4f
                       || fabsf(p.position.z - prevPos.z) > 1e-4f))
            moved = true;
        prevPos = p.position;
    }
    /* el ultimo keyframe (t = duracion) cruza en la actualizacion final,
       que ya devuelve false: se cuenta fuera del bucle */
    if (CineLastKeyIdx() > lastIdx) crossed++;
    snprintf(buf, sizeof(buf), "cruzados %d/5, camara se mueve=%d",
             crossed, moved);
    Check("reproduccion keyframe a keyframe", crossed == 5 && moved, buf);

    /* la pose respeta el anclaje (coche en 100,2,200: nunca muy lejos) */
    CinePlay("intro", (Vector3){ 100.0f, 2.0f, 200.0f }, 0.5f);
    CineUpdate(1.0f);
    Camera3D p = CinePose();
    float dist = sqrtf((p.position.x - 100.0f) * (p.position.x - 100.0f)
                       + (p.position.z - 200.0f) * (p.position.z - 200.0f));
    snprintf(buf, sizeof(buf), "dist camara-anclaje %.1f m", dist);
    Check("anclada al coche", dist < 12.0f, buf);

    /* skip funcional: activa -> skip -> inactiva al instante */
    CinePlay("presentacion", (Vector3){ 0, 0, 0 }, 0.0f);
    CineUpdate(0.1f);
    bool wasActive = CineActive();
    CineSkip();
    snprintf(buf, sizeof(buf), "activa=%d tras skip activa=%d",
             wasActive, CineActive());
    Check("skip funcional", wasActive && !CineActive(), buf);
    CineUpdate(1.0f);
    Check("skip idempotente", !CineActive(), "sigue inactiva");

    /* skip + reproduccion de otra cinematica no crashea (caso del
       acceptance c: crash al saltar) */
    CinePlay("intro", (Vector3){ 0, 0, 0 }, 0.0f);
    CineUpdate(0.2f);
    CineSkip();
    CinePlay("presentacion", (Vector3){ 0, 0, 0 }, 0.0f);
    int guard = 0;
    while (CineUpdate(0.033f) && guard < 1000) guard++;
    Check("sin crash al saltar y relanzar", guard > 100, "frames de play");

    /* archivo inexistente no rompe */
    Check("datos inexistentes ok", !CineLoad("no_existe"), "carga falla");

    /* T5 (2026-12-13): 4 salidas de carrera nuevas cargan, con duraciones
       4-8 s (una distinta por carrera) y shake handheld declarado. */
    {
        const char *ids[] = { "salida_a", "salida_b", "salida_c", "salida_d" };
        const int kfs[] = { 5, 4, 5, 5 };
        const float amps[] = { 0.04f, 0.015f, 0.05f, 0.0f };
        for (int i = 0; i < 4; i++) {
            bool ok = CineLoad(ids[i]);
            snprintf(buf, sizeof(buf), "%s kf=%d dur=%.1f shake=%.3f",
                     ids[i], CineKeyCount(), CineDuration(), CineShakeAmp());
            Check("datos: salida T5", ok && CineKeyCount() == kfs[i]
                  && CineDuration() > 4.0f && CineDuration() < 8.0f
                  && fabsf(CineShakeAmp() - amps[i]) < 1e-4f, buf);
        }
        /* la seleccion aleatoria solo devuelve ids disponibles (las 4
           salidas o el fallback intro) y en 200 sorteos salen todas */
        int vistos = 0;
        for (int i = 0; i < 200; i++) {
            const char *id = CineSalidaPick();
            bool valida = false;
            for (int j = 0; j < 4; j++) if (!strcmp(id, ids[j])) valida = true;
            if (!strcmp(id, "intro")) valida = true;
            if (!valida) { Check("CineSalidaPick ids validos", false, id); vistos = -999; break; }
            if (!strcmp(id, "salida_a")) vistos |= 1;
            if (!strcmp(id, "salida_b")) vistos |= 2;
            if (!strcmp(id, "salida_c")) vistos |= 4;
            if (!strcmp(id, "salida_d")) vistos |= 8;
        }
        if (vistos > 0)
            Check("CineSalidaPick: las 4 salidas salen en 200 sorteos",
                  vistos == 15, "cobertura aleatoria");
        /* shake A/B: el movimiento de keyframes es suave (smoothstep), el
           shake handheld es alta frecuencia -> se mide el JERK (segunda
           diferencia de la pose por frame): con shake es netamente mayor
           que sin shake y acotado por la amplitud declarada. */
        CinePlay("salida_a", (Vector3){ 0, 0, 0 }, 0.0f);
        float maxJerkA = 0.0f;
        Vector3 pa = CinePose().position;
        CineUpdate(0.033f);
        Vector3 pb = CinePose().position;
        for (int i = 0; i < 120; i++) {
            CineUpdate(0.033f);
            Vector3 pc = CinePose().position;
            float j = sqrtf((pc.x - 2 * pb.x + pa.x) * (pc.x - 2 * pb.x + pa.x)
                            + (pc.y - 2 * pb.y + pa.y) * (pc.y - 2 * pb.y + pa.y)
                            + (pc.z - 2 * pb.z + pa.z) * (pc.z - 2 * pb.z + pa.z));
            if (j > maxJerkA) maxJerkA = j;
            pa = pb; pb = pc;
        }
        CinePlay("salida_d", (Vector3){ 0, 0, 0 }, 0.0f);
        float maxJerkD = 0.0f;
        pa = CinePose().position;
        CineUpdate(0.033f);
        pb = CinePose().position;
        for (int i = 0; i < 120; i++) {
            CineUpdate(0.033f);
            Vector3 pc = CinePose().position;
            float j = sqrtf((pc.x - 2 * pb.x + pa.x) * (pc.x - 2 * pb.x + pa.x)
                            + (pc.y - 2 * pb.y + pa.y) * (pc.y - 2 * pb.y + pa.y)
                            + (pc.z - 2 * pb.z + pa.z) * (pc.z - 2 * pb.z + pa.z));
            if (j > maxJerkD) maxJerkD = j;
            pa = pb; pb = pc;
        }
        snprintf(buf, sizeof(buf),
                 "jerk con shake %.4f m vs sin shake %.4f m (amp 0.04)",
                 maxJerkA, maxJerkD);
        Check("shake A/B: handheld vibra y sin shake es liso",
              maxJerkA > maxJerkD * 2.0f && maxJerkA <= 0.04f * 4.0f, buf);
    }

    printf("%s\n", g_fails == 0 ? "CINE TODO OK" : "CINE FALLOS");
    CloseWindow();
    return g_fails == 0 ? 0 : 1;
}

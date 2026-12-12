/* music_audit: auditoria del catalogo musical (A1/A2/A1c).
 * Verifica que las 11 piezas del catalogo existen, cargan
 * (LoadMusicStream WAV) y tienen frames/sampleRate validos; ademas comprueba
 * que LICENSES.md menciona cada archivo integrado.
 * Uso: ./music_audit */
#include "raylib.h"
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

static bool LicensesMention(const char *file)
{
    FILE *f = fopen("assets/audio/LICENSES.md", "r");
    if (!f) return false;
    char line[512];
    bool found = false;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, file)) { found = true; break; }
    }
    fclose(f);
    return found;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(320, 240, "music_audit");

    const char *files[] = {
        "assets/audio/menu_loop.wav",
        "assets/audio/race_loop.wav",
        "assets/audio/race_eurobeat_fever.wav",
        "assets/audio/race_eurobeat_climax.wav",
        "assets/audio/race_europop_tecnomania.wav",
        "assets/audio/race_techno_drive.wav",
        "assets/audio/race_nightdrive.wav",
        "assets/audio/race_chillwave_night.wav",
        "assets/audio/race_arcade_tune.wav",
        "assets/audio/race_hyperflight.wav",
        "assets/audio/race_funky_house.wav",
        "assets/audio/race_jrock_battle.wav",
        "assets/audio/race_pop_funnyfield.wav",
        "assets/audio/race_funk_trickstyle.wav",
        "assets/audio/menu_nightneon.wav",
        "assets/audio/menu_latenight.wav",
        "assets/audio/race_cosmic_accel.wav",
    };
    int n = (int)(sizeof(files) / sizeof(files[0]));
    for (int i = 0; i < n; i++) {
        const char *name = strrchr(files[i], '/') + 1;
        char msg[160];
        if (!FileExists(files[i])) {
            snprintf(msg, sizeof(msg), "%s existe", name);
            Check(msg, false);
            continue;
        }
        Music m = LoadMusicStream(files[i]);
        float len = (m.frameCount > 0) ? GetMusicTimeLength(m) : 0.0f;
        snprintf(msg, sizeof(msg), "%s carga (%.1f s)", name, len);
        Check(msg, m.frameCount > 0 && len > 0.0f);
        if (m.frameCount > 0) UnloadMusicStream(m);
        snprintf(msg, sizeof(msg), "%s declarado en LICENSES.md", name);
        Check(msg, LicensesMention(name));
    }
    printf("music_audit: %d fallos\n", g_fails);
    CloseWindow();
    return g_fails == 0 ? 0 : 1;
}

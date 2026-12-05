#include "credits.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CREDITS_MAX_LINES 256
#define CREDITS_MAX_CHARS 224

static char (*s_lines)[CREDITS_MAX_CHARS] = NULL;
static int s_count = 0;
static bool s_tried = false;

bool CreditsLoad(const char *path)
{
    s_tried = true;
    if (!path || !path[0]) return false;
    FILE *f = fopen(path, "r");
    if (!f) return false;

    if (!s_lines) {
        s_lines = (char (*)[CREDITS_MAX_CHARS])malloc(sizeof(*s_lines) * CREDITS_MAX_LINES);
        if (!s_lines) { fclose(f); return false; }
    }
    s_count = 0;
    char buf[512];
    while (fgets(buf, sizeof(buf), f) && s_count < CREDITS_MAX_LINES) {
        buf[strcspn(buf, "\r\n")] = '\0';
        if (!buf[0]) continue;
        snprintf(s_lines[s_count], CREDITS_MAX_CHARS, "%.*s", CREDITS_MAX_CHARS - 1, buf);
        s_count++;
    }
    fclose(f);
    return s_count > 0;
}

int CreditsCount(void) { return s_count; }

const char *CreditsLine(int i)
{
    if (i < 0 || i >= s_count) return NULL;
    return s_lines[i];
}

bool CreditsLineIsHeader(int i)
{
    const char *l = CreditsLine(i);
    return l && strncmp(l, "== ", 3) == 0;
}

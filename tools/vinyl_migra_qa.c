/* Sonda de migracion ShakoTan: ~/.local/share/1th-finishline/vinilos ->
   ~/.local/share/ShakoTan/vinilos sin perder PNGs del jugador.
   Corre en HOME temporal; exit 0 = migracion OK. */
#define _POSIX_C_SOURCE 200809L
#include "../include/vinyl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static bool DirExiste(const char *p)
{
    struct stat st;
    return stat(p, &st) == 0 && S_ISDIR(st.st_mode);
}

int main(void)
{
    char home[] = "/tmp/shakotan_migra_home";
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s/.local/share/1th-finishline/vinilos", home, home);
    if (system(cmd) != 0) return 1;
    setenv("HOME", home, 1);
    unsetenv("VINYL_DIR");

    FILE *f = fopen("/tmp/shakotan_migra_home/.local/share/1th-finishline/vinilos/franjas_test.png", "wb");
    if (!f) return 1;
    const unsigned char png1x1[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,0x49,0x48,
        0x44,0x52,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x08,0x06,0x00,0x00,
        0x00,0x1f,0x15,0xc4,0x89,0x00,0x00,0x00,0x0d,0x49,0x44,0x41,0x54,0x78,
        0x9c,0x63,0x00,0x01,0x00,0x00,0x05,0x00,0x01,0x0d,0x0a,0x2d,0xb4,0x00,
        0x00,0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82 };
    fwrite(png1x1, 1, sizeof(png1x1), f);
    fclose(f);

    VinylScan();

    char nuevo[256], viejo[256];
    snprintf(nuevo, sizeof(nuevo), "%s/.local/share/ShakoTan/vinilos", home);
    snprintf(viejo, sizeof(viejo), "%s/.local/share/1th-finishline/vinilos", home);

    int fallos = 0;
    if (!DirExiste(nuevo)) { printf("FALLO: no existe %s\n", nuevo); fallos++; }
    if (DirExiste(viejo)) { printf("FALLO: sigue existiendo %s (datos duplicados)\n", viejo); fallos++; }
    const char *dir = VinylDir();
    if (strstr(dir, "ShakoTan/vinilos") == NULL) {
        printf("FALLO: VinylDir=%s no apunta al dir nuevo\n", dir);
        fallos++;
    }
    bool encontrado = false;
    for (int i = 0; i < VinylCount(); i++)
        if (strcmp(VinylNameOf(i), "franjas_test.png") == 0) encontrado = true;
    if (!encontrado) { printf("FALLO: el PNG del jugador no se encontro tras migrar\n"); fallos++; }

    snprintf(cmd, sizeof(cmd), "rm -rf %s", home);
    if (system(cmd) != 0) fallos++;

    if (fallos == 0) printf("vinyl_migra_qa: OK (dir migrado, PNG intacto, VinylDir=%s)\n", dir);
    return fallos;
}

/* dialog.c - motor de dialogos data-driven (M4). Ver include/dialog.h
   para el formato. El parser es deliberadamente simple: bloques [x],
   clave = valor, opciones "etiqueta -> objetivo". */
#include "dialog.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void Trim(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r'
                     || s[n - 1] == '\n'))
        s[--n] = '\0';
    size_t off = 0;
    while (s[off] == ' ' || s[off] == '\t') off++;
    if (off > 0) memmove(s, s + off, n - off + 1);
}

bool DialogSceneLoad(const char *path, DialogState *d)
{
    memset(d, 0, sizeof(*d));
    d->cur = -1;
    FILE *f = fopen(path, "r");
    if (f == NULL) return false;

    char line[768];
    DialogNode *node = NULL;
    while (fgets(line, sizeof(line), f) != NULL) {
        Trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        if (line[0] == '[') {
            char *close = strchr(line, ']');
            if (close == NULL) continue;
            *close = '\0';
            char *name = line + 1;
            Trim(name);
            if (strncmp(name, "escena", 6) == 0 || strncmp(name, "retrato", 7) == 0) {
                node = NULL;
                if (strncmp(name, "retrato", 7) == 0) {
                    char *spk = name + 7;
                    Trim(spk);
                    if (d->scene.portraitCount < DIALOG_MAX_PORTRAITS) {
                        snprintf(d->scene.portraits[d->scene.portraitCount].speaker,
                                 DIALOG_MAX_ID, "%.*s", DIALOG_MAX_ID - 1, spk);
                        node = NULL;
                        /* el vrm se llena con la linea "vrm =" siguiente */
                        d->scene.portraitCount++;
                    }
                } else {
                    char *nm = strchr(name, ' ');
                    if (nm != NULL) {
                        Trim(++nm);
                        snprintf(d->scene.name, sizeof(d->scene.name), "%s", nm);
                    }
                }
                continue;
            }
            if (d->scene.nodeCount >= DIALOG_MAX_NODES) continue;
            node = &d->scene.nodes[d->scene.nodeCount++];
            memset(node, 0, sizeof(*node));
            snprintf(node->id, DIALOG_MAX_ID, "%.*s", DIALOG_MAX_ID - 1, name);
            continue;
        }
        char *eq = strchr(line, '=');
        if (eq != NULL && node == NULL
            && d->scene.portraitCount > 0
            && d->scene.portraits[d->scene.portraitCount - 1].vrm[0] == '\0') {
            *eq = '\0';
            char *k = line, *v = eq + 1;
            Trim(k); Trim(v);
            if (strcmp(k, "vrm") == 0)
                snprintf(d->scene.portraits[d->scene.portraitCount - 1].vrm,
                         sizeof(d->scene.portraits[0].vrm), "%s", v);
            continue;
        }
        if (node == NULL) {
            if (eq != NULL) {
                *eq = '\0';
                char *k = line, *v = eq + 1;
                Trim(k); Trim(v);
                if (strcmp(k, "anim") == 0)
                    snprintf(d->scene.anim, sizeof(d->scene.anim), "%.31s", v);
                else if (strcmp(k, "fondo") == 0)
                    snprintf(d->scene.fondo, sizeof(d->scene.fondo), "%.63s", v);
            }
            continue;
        }
        if (eq != NULL) {
            *eq = '\0';
            char *k = line, *v = eq + 1;
            Trim(k); Trim(v);
            if (strcmp(k, "hablante") == 0)
                snprintf(node->speaker, DIALOG_MAX_ID, "%.*s", DIALOG_MAX_ID - 1, v);
            else if (strcmp(k, "texto") == 0)
                snprintf(node->text, DIALOG_MAX_TEXT, "%s", v);
            else if (strcmp(k, "siguiente") == 0)
                snprintf(node->next, DIALOG_MAX_ID, "%.*s", DIALOG_MAX_ID - 1, v);
            else if (strcmp(k, "set") == 0)
                snprintf(node->set, DIALOG_MAX_ID, "%.*s", DIALOG_MAX_ID - 1, v);
            else if (strcmp(k, "fondo") == 0)
                snprintf(node->fondo, sizeof(node->fondo), "%.63s", v);
            else if (strcmp(k, "anim") == 0)
                snprintf(node->anim, sizeof(node->anim), "%.31s", v);
            else if (strcmp(k, "opcion") == 0 && node->optionCount < DIALOG_MAX_OPTIONS) {
                DialogOption *o = &node->options[node->optionCount];
                char *arr = strstr(v, "->");
                if (arr != NULL) {
                    *arr = '\0';
                    snprintf(o->label, sizeof(o->label), "%s", v);
                    Trim(o->label);
                    snprintf(o->target, DIALOG_MAX_ID, "%.*s", DIALOG_MAX_ID - 1, arr + 2);
                    Trim(o->target);
                } else {
                    snprintf(o->label, sizeof(o->label), "%s", v);
                    snprintf(o->target, DIALOG_MAX_ID, "fin");
                }
                node->optionCount++;
            }
        } else if ((strncmp(line, "cond ", 5) == 0 || strncmp(line, "cond\t", 5) == 0)
                   && node->optionCount > 0) {
            /* "cond bandera" tras una opcion: condiciona esa opcion */
            DialogOption *o = &node->options[node->optionCount - 1];
            snprintf(o->cond, DIALOG_MAX_ID, "%.*s", DIALOG_MAX_ID - 1,
                     line + 5);
            Trim(o->cond);
        } else if (strncmp(line, "cond ", 5) == 0) {
            /* cond de nodo: se guarda en set invertido? No soportado aun */
        }
    }
    fclose(f);
    return d->scene.nodeCount > 0;
}

void DialogUnload(DialogState *d)
{
    (void)d; /* no hay recursos dinamicos en la escena */
}

bool DialogFlagActive(const DialogState *d, const char *flag)
{
    if (flag[0] == '\0') return true;
    for (int i = 0; i < d->flagCount; i++)
        if (strcmp(d->flags[i], flag) == 0) return true;
    return false;
}

static void DialogSetFlag(DialogState *d, const char *flag)
{
    char tmp[DIALOG_MAX_ID];
    snprintf(tmp, sizeof(tmp), "%.*s", DIALOG_MAX_ID - 1, flag);
    if (tmp[0] == '\0' || DialogFlagActive(d, tmp)) return;
    if (d->flagCount < DIALOG_MAX_FLAGS)
        snprintf(d->flags[d->flagCount++], DIALOG_MAX_ID, "%s", tmp);
}

const DialogNode *DialogCurrent(const DialogState *d)
{
    if (d->cur < 0 || d->cur >= d->scene.nodeCount) return NULL;
    return &d->scene.nodes[d->cur];
}

void DialogJump(DialogState *d, const char *id)
{
    if (id[0] == '\0' || strcmp(id, "fin") == 0) {
        d->cur = -1;
        d->finished = true;
        return;
    }
    for (int i = 0; i < d->scene.nodeCount; i++) {
        if (strcmp(d->scene.nodes[i].id, id) == 0) {
            d->cur = i;
            d->selected = 0;
            DialogSetFlag(d, d->scene.nodes[i].set);
            return;
        }
    }
    d->cur = -1;
    d->finished = true;
}

void DialogMoveSelection(DialogState *d, int delta)
{
    const DialogNode *n = DialogCurrent(d);
    if (n == NULL || n->optionCount <= 0) return;
    /* solo opciones visibles por condicion */
    int visible[4], nv = 0;
    for (int i = 0; i < n->optionCount; i++)
        if (DialogFlagActive(d, n->options[i].cond)) visible[nv++] = i;
    if (nv == 0) return;
    int pos = 0;
    for (int i = 0; i < nv; i++)
        if (visible[i] == d->selected) { pos = i; break; }
    pos = (pos + delta + nv) % nv;
    d->selected = visible[pos];
}

void DialogAdvance(DialogState *d)
{
    const DialogNode *n = DialogCurrent(d);
    if (n == NULL) { d->finished = true; return; }
    if (n->optionCount > 0) {
        if (d->selected < n->optionCount)
            DialogJump(d, n->options[d->selected].target);
        return;
    }
    DialogJump(d, n->next);
}

const char *DialogPortraitVrm(const DialogState *d, const char *speaker)
{
    for (int i = 0; i < d->scene.portraitCount; i++)
        if (strcmp(d->scene.portraits[i].speaker, speaker) == 0)
            return d->scene.portraits[i].vrm;
    return NULL;
}

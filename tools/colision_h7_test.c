/* Hito 7 (b): colisiones mas precisas — matriz antes/desde/despues.
 * Casos concretos sobre la via real del Mundo (WorldBuild):
 *  A) morro primero contra muro: con el unico circulo central (r=1.15)
 *     el morro entraba ~1 m en el muro antes del primer contacto.
 *  B) cola primero (marcha atras): mismo defecto por detras.
 *  C) roce a 45 grados: el rebote no debe ganar energia.
 *  D) golpe excentrico en el morro: el coche DEBE girar (yawRate != 0).
 * usage: colision_h7_test
 */
#include "raylib.h"
#include "car.h"
#include "world.h"
#include "track.h"
#include <stdio.h>
#include <math.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static Car MakeCar(float x, float z, float yaw, float vx, float vz)
{
    Car c;
    CarInit(&c);
    c.position = (Vector3){ x, 0.5f, z };
    c.yaw = yaw;
    c.velocity = (Vector3){ vx, 0.0f, vz };
    return c;
}

/* profundidad del MORRO dentro del muro: distancia que el punto de morro
 * (centro + 2.2 m adelante) queda mas alla del plano del muro */
static float NoseOvershoot(const Car *c)
{
    Vector3 fwd = CarForward(c);
    Vector3 nose = { c->position.x + fwd.x * 2.2f, c->position.y,
                     c->position.z + fwd.z * 2.2f };
    Vector2 n;
    float pen = 0.0f;
    float worst = 0.0f;
    for (float r = 0.05f; r <= 1.6f; r += 0.05f) {
        if (TrackWallHit(nose, r, &n, &pen)) {
            if (pen > worst) worst = pen;
            break;
        }
    }
    (void)n;
    return worst;
}

int main(void)
{
    InitWindow(320, 200, "colision_h7_test");

    /* pista "Mundo" (la via real con guardarrayas) via TrackSelect */
    TrackSelect(2);
    bool built = TrackIsWorldTrack();
    if (!built) { printf("FAIL: WorldBuild\n"); return 1; }

    /* punto de via con muro cerca: barremos la trazada buscando un tramo
     * donde la via este flanqueada (TrackWallHit responde a pocos metros) */
    int nRoute = WorldRouteCount();
    int base = -1;
    Vector2 wn; float wp;
    for (int i = 0; i < nRoute && base < 0; i += 7) {
        Vector3 p = WorldRoutePoint(i);
        if (TrackWallHit((Vector3){ p.x, 0.5f, p.z }, 30.0f, &wn, &wp))
            base = i;
    }
    if (base < 0) { printf("FAIL: sin muros en la via\n"); return 1; }
    Vector3 bp = WorldRoutePoint(base);
    printf("COLISION caso base: ruta %d (%.1f, %.1f) normal=(%.2f,%.2f) pen=%.2f\n",
           base, bp.x, bp.z, wn.x, wn.y, wp);

    /* normal del muro apunta HACIA la via: la posicion de contacto del
     * centro con el muro es bp + n*(wp+radio) */
    float cx = bp.x + wn.x * (wp + 1.15f);
    float cz = bp.z + wn.y * (wp + 1.15f);
    /* yaw que mira CONTRA la normal (morro hacia el muro) */
    float yawIn = atan2f(-wn.x, -wn.y);

    /* ---- Caso A: morro primero ---- */
    /* antes: simulamos el esquema viejo (un solo circulo) avanzando el
     * coche hacia el muro y midiendo el overshoot del morro en el frame
     * del PRIMER contacto del circulo central */
    Car old_ = MakeCar(cx - wn.x * 30.0f, cz - wn.y * 30.0f, yawIn,
                       wn.x * 20.0f, wn.y * 20.0f);
    float oldOver = 0.0f;
    for (int s = 0; s < 400; s++) {
        old_.position.x += old_.velocity.x * 0.016f;
        old_.position.z += old_.velocity.z * 0.016f;
        Vector2 n2; float p2;
        if (TrackWallHit(old_.position, 1.15f, &n2, &p2)) {
            oldOver = NoseOvershoot(&old_);
            break;
        }
    }
    /* despues: CarWallResolve detiene el morro en el muro */
    Car new_ = MakeCar(cx - wn.x * 30.0f, cz - wn.y * 30.0f, yawIn,
                       wn.x * 20.0f, wn.y * 20.0f);
    float newOver = 0.0f;
    for (int s = 0; s < 400; s++) {
        new_.position.x += new_.velocity.x * 0.016f;
        new_.position.z += new_.velocity.z * 0.016f;
        CarWallResolve(&new_, NULL);
        if (new_.velocity.x * wn.x + new_.velocity.z * wn.y < 0.5f) {
            newOver = NoseOvershoot(&new_);
            break;
        }
    }
    char buf[128];
    snprintf(buf, sizeof(buf), "morro dentro del muro: antes %.2f m -> despues %.2f m",
             oldOver, newOver);
    Check("A morro primero", newOver < 0.20f && newOver < oldOver, buf);

    /* ---- Caso B: cola primero (reversa) ---- */
    Car rb = MakeCar(cx + wn.x * 30.0f, cz + wn.y * 30.0f, yawIn,
                     wn.x * 12.0f, wn.y * 12.0f);
    rb.yaw = yawIn + PI; /* cola hacia el muro */
    rb.velocity.x = -wn.x * 12.0f;
    rb.velocity.z = -wn.y * 12.0f;
    float rearOver = 0.0f;
    for (int s = 0; s < 400; s++) {
        rb.position.x += rb.velocity.x * 0.016f;
        rb.position.z += rb.velocity.z * 0.016f;
        CarWallResolve(&rb, NULL);
        if (rb.velocity.x * (-wn.x) + rb.velocity.z * (-wn.y) < 0.5f) {
            /* overshoot de la COLA: mismo sondeo con el morro invertido */
            Vector3 fwd = CarForward(&rb);
            Vector3 tail = { rb.position.x - fwd.x * 2.2f, rb.position.y,
                             rb.position.z - fwd.z * 2.2f };
            Vector2 n3; float p3;
            if (TrackWallHit(tail, 0.05f, &n3, &p3)) rearOver = p3;
            break;
        }
    }
    snprintf(buf, sizeof(buf), "cola dentro del muro: %.2f m", rearOver);
    Check("B cola primero", rearOver < 0.20f, buf);

    /* ---- Caso C: roce a 45 grados no gana energia ---- */
    float vin = 24.0f;
    Car g = MakeCar(cx - wn.x * 6.0f, cz - wn.y * 6.0f, yawIn, 0, 0);
    g.velocity.x = (wn.x * 0.7071f + wn.y * 0.7071f) * vin;
    g.velocity.z = (wn.y * 0.7071f - wn.x * 0.7071f) * vin;
    for (int s = 0; s < 240; s++) {
        g.position.x += g.velocity.x * 0.016f;
        g.position.z += g.velocity.z * 0.016f;
        CarWallResolve(&g, NULL);
    }
    float vout = sqrtf(g.velocity.x * g.velocity.x + g.velocity.z * g.velocity.z);
    snprintf(buf, sizeof(buf), "v %.1f -> %.1f m/s tras roce 45 grados", vin, vout);
    Check("C roce 45 no gana energia", vout <= vin * 1.05f, buf);

    /* ---- Caso D: golpe excentrico en morro gira el coche ---- */
    /* aproximacion RASANTE: el morro roza el muro por un lado */
    Car e = MakeCar(cx - wn.x * 1.2f, cz - wn.y * 1.2f, yawIn, 0, 0);
    Vector3 rt = { wn.y, 0.0f, -wn.x }; /* tangente del muro */
    e.velocity.x = rt.x * 18.0f + wn.x * 1.5f;
    e.velocity.z = rt.y * 18.0f + wn.y * 1.5f;
    for (int s = 0; s < 240; s++) {
        e.position.x += e.velocity.x * 0.016f;
        e.position.z += e.velocity.z * 0.016f;
        CarWallResolve(&e, NULL);
    }
    snprintf(buf, sizeof(buf), "yawRate %.2f rad/s tras roce rasante", e.yawRate);
    Check("D golpe excentrico gira", fabsf(e.yawRate) > 0.05f, buf);

    printf("%s\n", g_fails == 0 ? "COLISION_H7 TODO OK" : "COLISION_H7 FALLOS");
    CloseWindow();
    return g_fails == 0 ? 0 : 1;
}

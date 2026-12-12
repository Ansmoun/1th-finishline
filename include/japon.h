#ifndef JAPON_H
#define JAPON_H

#include "raylib.h"
#include <stdbool.h>

bool    JaponLoadData(void);
void    JaponDataUnload(void);
bool    JaponBuild(void);
void    JaponDraw(void);
void    JaponLampFlareDraw(Vector3 lamp, Vector3 listener, float onF);
void    JaponUnload(void);
float   JaponHeightAt(float x, float z);
float   JaponHeightFar(float x, float z);
bool    JaponLoadWorld(const char *dir);
void    JaponWorldUnload(void);
void    JaponEnsureTiles(float x, float z, float radius);
int     JaponWorldTileCount(void);
int     JaponWorldResidentCount(void);
void    JaponSlopeAt(float x, float z, float *sX, float *sZ);
bool    JaponOnRoad(float x, float z);
bool    JaponWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen);
Vector3 JaponStartPos(void);
float   JaponStartYaw(void);
/* seccion de salida (TrackSelect): fraccion 0..1 del bucle donde arranca
 * la salida; frac < 0 = bucle completo con la salida por defecto */
void    JaponSetSectionFrac(float frac);
/* acceso de lectura al eje de la ruta principal (gancho ALFA: minimapa,
 * colocacion de rivales/eventos); y = altura del terreno en el punto */
int     JaponRouteCount(void);
Vector3 JaponRoutePoint(int i);
/* C7/C8: longitud total de la ruta en metros de arco (s final);
 * para pasar de fraccion de JaponProgressAt a metros de JaponSectionAt. */
float   JaponRouteLength(void);
/* GANCHO QA: campos por punto de la trazada VIVA (remuestreada C1 a paso
 * <= 2 m en carga; el indice vive en [0, JaponRouteCount())). wall =
 * mascara de bits de valla del punto, hl/hr = semiancho lateral. */
unsigned char JaponRouteWall(int i);
void    JaponRouteHalves(int i, float *hlOut, float *hrOut);
/* QA composicion C4: crestas con silencio visual (sin vegetacion alta en
 * JPN_CREST_R = 55 m) y hitos fotograficos (arbol solitario grande junto
 * a la horquilla). GANCHO QA/ALFA */
int     JaponCrestCount(void);
Vector3 JaponCrestPos(int i);
int     JaponLandmarkCount(void);
Vector3 JaponLandmarkPos(int i);
/* QA C4: 1 si un arbol 3D se colocaria en (x,z) con las reglas vigentes
 * (cluster + via + altitud + pendiente + crestas + hitos). */
int     JaponTreeProbe(float x, float z);
/* QA criterio (b) C3: walktest terreno-vs-calzada. Recorre la ruta
 * principal y todas las vias secundarias comparando la superficie de la
 * calzada (ribbon) contra las mallas de terreno renderizadas (lod0-fine
 * 4 m, lod0 8 m, lod1 16 m, lod2 32 m). Devuelve el numero de muestras
 * con holgura < 0 (terreno atravesando la calzada, tolerancia 0);
 * worstOut = peor holgura en m (negativa = penetracion), worstLodOut =
 * lod del peor caso (-1 = lod0-fine). GANCHO QA/ALFA */
int     JaponWalktestCalzada(float *worstOut, int *worstLodOut);
/* QA criterio (a) C3: subdivision adaptativa del W-beam. Devuelve el
 * numero de sub-secciones (1-8) para que el error de cuerda (sagitta
 * del arco de radio r estimado del tramo) baje de 5 cm en horquillas.
 * GANCHO QA/ALFA */
int     JaponRailSubdiv(float ax, float az, float bx, float bz,
                        float cx, float cz, float segLen);
/* Hito 3: QA numerica de entorno para la sonda japon_entorno_probe:
 * cobertura del guardarraya W-beam en curvas (r<40 m, criterio B7),
 * hueco maximo entre postes (rejilla de 4 m) y conteo de rocas
 * instanciadas (arbustos near-field + rocas de talud horneadas).
 * GANCHO QA/BRAVO */
typedef struct {
    int   routeSegs;
    int   curveSegs;      /* tramos con r < 40 m */
    int   railSegs;       /* tramos con guardarraya (alguna mano) */
    int   wallCurveSegs;  /* curvas con guardarraya */
    float maxPostGap;     /* hueco maximo entre postes (m) */
    int   rockBushInst;   /* rocas near-field (bush3d) en chunks de ruta */
    int   rockSlopeInst;  /* rocas de talud horneadas en chunks de ruta */
} JpnEntornoQA;
void    JaponEntornoQA(JpnEntornoQA *out);
/* C7: secciones nombradas por hitos reales de Gunma a lo largo del bucle
 * (Pueblo de Ogo -> Subida al Akagi -> Cima -> Bajada al Onuma -> Orilla
 * -> Regreso). Boundaries derivados del perfil real (pueblo, macizo
 * 1350 m, valle 600 m, minimo del valle, reentrada). GANCHO ALFA: HUD
 * (indicador de seccion) y minimapa (C8, colorear la trazada por
 * seccion). JaponSectionAt acepta metros de arco (s de la ruta);
 * JaponSectionStart expone el boundary para dibujar los limites. */
int     JaponSectionCount(void);
const char *JaponSectionName(int idx);
float   JaponSectionStart(int idx);
int     JaponSectionAt(float sMeters);
float   JaponProgressAt(float x, float z, float *distOut);
void    JaponProgressReset(void);
float   JaponRoadLength(void);
int     JaponTriangleCount(void);
int     JaponSignCount(void);
void    JaponSetListener(Vector3 pos);
void    JaponSetDrawDistance(float d);
/* ciclo dia/noche (M5): horas 0-24; por defecto 15.0 (tarde clara) y el
 * reloj AVANZA solo (JaponSetClockAuto, 1 h de juego cada 5 min reales).
 * JaponGetSkyColor es para que main.c lo use en ClearBackground;
 * JaponSetTimeOfDay invalida chunks si cambia la franja de niebla */
void    JaponSetTimeOfDay(float hours);
/* avance manual del reloj del mundo (M5); el avance automatico por frame
 * ya vive en JaponSetListener (TimeTick), este gancho queda para la
 * carrera rapida (saltar a una hora concreta) y para tests; GANCHO ALFA */
void    JaponAdvanceTime(float hoursDelta);
/* progresion horaria automatica (C5): on por defecto. La carrera rapida
 * puede fijar hora de salida (JaponSetTimeOfDay), clima (JaponSetRain /
 * JaponSetRainAuto) y congelar o liberar la progresion aqui */
void    JaponSetClockAuto(bool on);
bool    JaponClockAuto(void);
float   JaponGetTimeOfDay(void);
void    JaponSkyPalette(float hours, Color *sky, Color *ambient, float *night);
Color   JaponGetSkyColor(void);
float   JaponGetNightFactor(void);
bool    JaponIsNight(void);
float   JaponGetDrawDistance(void);
const char *JaponPerfLine(void);
Vector3 JaponRespawnNearest(float x, float z, float *yawOut);
/* trafico NPC (M7): 14 coches en dos sentidos (mano japonesa) sobre la ruta;
 * JaponTrafficTick avanza la simulacion (JaponSetListener ya lo llama cada
 * frame con GetFrameTime) y JaponWallHit los colisiona salvo ghost=true */
void    JaponTrafficTick(float dt);
void    JaponTrafficSetGhost(bool ghost);
bool    JaponTrafficGhost(void);
/* F2 (carrera rapida configurable, patch sugerido por ALFA §17):
 * SetEnabled(false) = sin trafico NPC (ni en marcha ni aparcado);
 * SetDensity(d 0..1) = multiplicador manual sobre la flota (0 = nada,
 * 1 = todo JPN_TRAFFIC_N); d < 0 vuelve al modo AUTO por hora del dia.
 * TRAFICO: AUTO|OFF|LIGERO|DENSO del setup lee los getters. */
void    JaponTrafficSetEnabled(bool on);
bool    JaponTrafficEnabled(void);
void    JaponTrafficSetDensity(float d);
float   JaponTrafficDensity(void);
int     JaponTrafficCount(void);
int     JaponTrafficActiveCount(void);
Vector3 JaponTrafficPos(int i);
/* peatones NPC (M8): DESCARTADOS por orden del admin 2026-12-09; quedan
 * como stub (count 0, pos nula) para no romper el gancho ALFA */
int     JaponPedCount(void);
Vector3 JaponPedPos(int i);
/* efectos C6: marcas de derrape (anillo 512, se desvanecen en 12 s) y
 * polvo fuera de pista (64 puffs); wrappers TrackSkidMark/TrackDustPuff */
void    JaponSkidAdd(float x, float z, float strength);
void    JaponDustAdd(float x, float z);
int     JaponSkidCount(void);
/* mobiliario urbano (M10): farolas y tiendas de los dos pueblos; las farolas
 * brillan de noche (LampGlowDraw) y las ventanas via shader (alpha 254) */
int     JaponFurnitureCount(void);
/* B2/#21: arboles 3D near-field colocados en chunks residentes (QA/test) */
int     JaponTree3DCount(void);
int     JaponBush3DCount(void);
int     JaponFence3DCount(void);
int     JaponField3DCount(void);
/* B5/#28: obra de tierra y chevrones horneados en chunks residentes (QA) */
int     JaponEarthworksCount(void);
int     JaponChevronCount(void);
/* M11: ambiente por region (gancho ALFA: seleccion del loop de audio
 * ambiental). Region: 0 = ciudad, 1 = touge, 2 = rural (criterios de la
 * propuesta M4: ciudad por radio de pueblo, touge por cota >= base+55 m).
 * JaponAmbienceQuery da la terna completa (region, hora 0-24, lluvia 0-1)
 * en una llamada por frame para mezclar el loop. */
int     JaponRegionAt(float x, float z);
const char *JaponRegionName(int region);
void    JaponAmbienceQuery(float x, float z, int *region, float *hora,
                           float *lluvia);
/* B5/#28: profundidad de corte del terreno junto a la via en el punto i
 * (max de ambos lados, m; 0 = terreno a ras) — QA de muros/cunetas */
float   JaponCutDepth(int i);
/* acceso de lectura al mobiliario (gancho ALFA: minimapa/HUD); kind:
 * 0 farola, 1 tienda, 2 basura, 3 aviso, 4 marquesina, 5 semaforo, 6 cebra */
Vector3 JaponFurniturePos(int i, int *kindOut);
/* lluvia ligera (M12): 260 gotas alrededor del oyente; nivel 0 = seco,
 * 1 = maximo. JaponRainLevel es para el hook de sonido de M11 (ALFA) */
void    JaponSetRain(float level);
float   JaponRainLevel(void);
/* ciclo de clima automatico (M12): si se activa, el nivel de lluvia cambia
 * solo cada 70-160 s entre seco/ligero/medio con transicion lenta. Gancho
 * ALFA: activarlo al empezar partida (o atarlo a capitulo/region) */
void    JaponSetRainAuto(bool on);
/* semaforos urbanos (M10): ciclo de 16 s con fases complementarias por
 * sentido; para tests/debug, la UI no lo necesita */
int     JaponSignalCount(void);
int     JaponSignalPhase(float t, int dir);
/* rivales IA (C2): 3 coches con fisica real, pure pursuit sobre la ruta y
 * rubber-banding +-250 m; colision coche-coche via JaponWallHit (C4) */
int     JaponRivalCount(void);
Vector3 JaponRivalPos(int i);
float   JaponRivalYaw(int i);   /* B8/#30: rumbo del rival (QA faros) */
float   JaponRivalBrake(int i); /* B9/#15: freno 0-1 del rival (luz trasera) */
float   JaponRivalSpeed(int i); /* B9/#15: velocidad del rival (HUD/capturas) */
void    JaponRivalTeleport(int i, float s); /* B9: QA/dev, coloca al rival en
                                             * el metro s de la ruta */
float   JaponRivalProgress(int i);
/* J2: posiciones de carrera. Gancho ALFA: en el fin de vuelta de main.c,
 * llamar Economy_OnLapComplete(lapTime, JaponRaceRank(pos.x, pos.z)) */
int     JaponRaceRank(float x, float z);
int     JaponRaceTotal(void);
/* J3/J6: duelo SP estilo TXR (auto-arranca con un rival a <45 m a >8 m/s;
 * liga nocturna 21-24 h encadena duelos con skill creciente). Gancho ALFA:
 * dibujar barras con JaponSpPlayer/JaponSpRival; resultado por polling */
void    JaponSpReset(void);
bool    JaponSpActive(void);
float   JaponSpPlayer(void);
float   JaponSpRival(void);
int     JaponSpRivalIdx(void);
int     JaponSpResult(void);
int     JaponSpLeagueWins(void);
/* J4: sprint punto-a-punto sobre la ruta */
bool    JaponSprintStart(float x, float z, float lenKm);
void    JaponSprintStop(void);
bool    JaponSprintActive(void);
float   JaponSprintProgress(float x, float z);
/* J5: puntuacion de drift. Gancho ALFA: cada frame en main.c llamar
 * JaponDriftSample(car->driftAmount, dt) y pintar JaponDriftScore() */
void    JaponDriftSample(float driftAmount, float dt);
/* B7/#29: variante con recompensa angulo x velocidad (recomendada:
 * JaponDriftSampleEx(car->driftAmount, car->absVel, dt)); la vieja
 * sigue valida (tasa base sin velocidad). Gancho ALFA (HUD drift J5). */
void    JaponDriftSampleEx(float driftAmount, float speed, float dt);
float   JaponDriftScore(void);
float   JaponDriftCurrent(void);
void    JaponDriftReset(void);

#endif

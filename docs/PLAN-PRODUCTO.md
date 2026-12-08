> **HISTORICO (v2, 2026-12-05)**: este plan esta superado. Los objetivos
> vigentes son `ia-read/FEEDBACK-ADMIN-2026-12-08.md` (veredictos del admin,
> plan de tandas) y `ia-read/ORDEN-ALFA-2026-12-09.md` /
> `ia-read/ORDEN-BRAVO-2026-12-09.md`. Muchas tareas de aqui ya estan hechas
> o descartadas; no ejecute nada de este archivo sin verificar vigencia.

# PLAN-PRODUCTO — Todo lo que falta para el juego acabado (v2, 2026-12-05)

Sustituye (y elimina) a la antigua `ia-read/ORDEN-7.5H-UI-Y-MUNDO.md`. Sin presupuestos de tiempo: la unidad es la
tarea, cada una etiquetada y asignada. Reglas de `PRIMORDIAL.md`/`DIRECCION.md`
siguen vigentes; VRM de main intocables como archivos, veredicto visual final = admin.
**ACTUALIZACIÓN 2026-12-07 (orden del admin):** se levanta la prohibición de porteo de
coches del 2026-12-05 y el plan Wings 3D queda EN PAUSA indefinida (sin tiempo; resultado
sería mediocre hasta agarrar el hilo). Camino de coches aprobado: **portear de fuentes
libres coherentes con la temática street/stunt rally** (Stunt Rally CC0/CC-BY/CC-BY-SA,
VDrift GPL) con licencia verificada por asset (patrón `assets/decor/LICENSES.md`).
Música: melodías de **Bach = dominio público** (m. 1750); arreglos propios eurobeat/
j-rave sobre piezas de Bach son libres — prohibido usar grabaciones/arreglos de terceros
(esos SÍ tienen derechos).

---

## 0. Mandato de la sesión agéntica (orden del admin — cumplela tal cual)

**Condición ÚNICA de parada: 7 horas y 30 minutos de trabajo efectivo transcurridas.** Cualquier
otro motivo de parada está DENEGADO y es ERRÓNEO: ni bloqueos percibidos, ni dudas de diseño,
ni "esperar validación", ni acabar la lista. Si aparece algo que requeriría feedback del admin,
NO se espera: se decide con este documento como criterio, se implementa la mejor versión
razonable y se anota en el informe final como DECISIÓN SIN VEREDICTO para que el admin la
revise despierto.

**El admin estará DORMIDO durante toda la sesión: no esperes su feedback en ningún momento.**

**Orden de ejecución de tareas (dentro de tu área, §3):**
1. Primero TODAS las marcadas **(IA)**, en orden de tabla.
2. Después las **(IA+HUMANO)**: produce tú la parte automatizable y deja el lado humano como
   PROPUESTA documentada (candidatos + capturas) para su veredicto.
3. Después las **(HUMANO)** de tu área: produce el mejor artefacto posible (propuestas,
   candidatos, guiones borrador, capturas) etiquetado como PROPUESTA — nunca bloquees por ellas.
4. Si agotas todas tus tareas y aún queda tiempo: **auto-analiza qué se puede pulir** (guíate
   por los 6 criterios de §1 y por coherencia con lo ya hecho), elige tú mismo y procede,
   registrando cada pulido en el informe.

**Ramas:** ALFA trabaja en la rama `vibe/alfa`, BRAVO en `vibe/bravo` (ambas desde main actual).
**Commit + push a tu rama cada 20 MINUTOS como máximo** (y siempre al completar cada tarea):
es la protección contra perder datos; pasar de 20 min sin commitear y pushear es un error.
Un commit puede ser intermedio (WIP) si la tarea no está cerrada — mejor un WIP subido que
trabajo perdido. Las tareas de ALFA y BRAVO NO
tienen correlación: estricta partición de archivos de §2 — tocar un archivo del otro es un
error grave. `common.h` y `main.c` son de ALFA; si BRAVO necesita un gancho en ellos, lo
expone como función en su propia cabecera y lo deja anotado en su informe para que ALFA lo
conecte (nunca lo edita BRAVO).

**Primeros pasos obligatorios (ambas IA, en este orden):**
1. Clonar el repo y leer: `docs/PLAN-PRODUCTO.md` (este documento) + `ia-read/PRIMORDIAL.md` +
   `ia-read/DIRECCION.md` + `ia-read/BACKLOG-CALIDAD-DE-JUEGO.md` + `docs/HOJA_DE_RUTA.md`.
2. Instalar raylib con las instrucciones del README (sección "Instalar raylib desde cero"):
   `git clone --depth 1 https://github.com/raysan5/raylib` + `cd raylib/src &&
   make PLATFORM=PLATFORM_DESKTOP`. En entorno sin display (sandbox/contenedor) compilar y
   enlazar con `RAYLIB_PLATFORM=PLATFORM_MEMORY`.
3. Verificar: `RAYLIB_BASE=<ruta> bash build.sh` compila y el smoke headless de 25 s termina
   con exit 124. Sin este paso verde NO se empieza a trabajar.
4. Crear tu rama y empezar por tu primera tarea (IA).

**Cierre obligatorio (independiente de en qué tarea estés al llegar a 7h30m):** commitear y
push lo que esté estable, y escribir `ia-read/ENTREGA-<ALFA|BRAVO>-<fecha>.md` con: tareas
hechas, tareas a medio hacer (con file:line de dónde quedó), PROPUESTAS pendientes de
veredicto del admin, decisiones tomadas sin veredicto, y qué tarea recomiendas como primera
de la sesión siguiente. Nada sin commitear.

---

## 1. Etapas del desarrollo y cuándo esto es un "producto"

Etapas estándar de la industria aplicadas a este proyecto:

| Etapa | Definición | Dónde estamos |
|---|---|---|
| Concepto | Idea + pilares | HECHO (DIRECCION.md) |
| Preproducción / Prototipo | Tecnología base jugable: física, mundo, carga, menús | **HECHO** — pero es TODO lo que hay |
| **Vertical slice** | Un corte del juego final de principio a fin con CALIDAD de producto: 1 región con ambiente, 1 carrera contra un rival, 1 garaje funcional, 1 capítulo de historia, HUD/fuente/velocímetro nuevos, audio completo del momento | **SIGUIENTE HITO — no alcanzado** |
| Alpha (feature-complete) | Toda la mecánica existe; falta contenido | — |
| Beta (content-complete) | Todo el contenido dentro: guion completo, elenco, rivales, regiones, música final | — |
| Gold / Producto | Beta + pulido + validación del admin + packaging (icono, branding, build estable) | — |

**Referencia de premisa casi idéntica — Tokyo Xtreme Racer (Genki, 2025):** salió a Early Access
con el bucle completo (batallas por la autopista contra ~200 rivales con barra de SP), 48 coches,
personalización con vinilos, UNA región (Shuto), historia hasta el capítulo 2 y música final.
El producto "completo" llegó después cerrando guion, coches y rivales. Lectura para nosotros:
**un juego así es "producto" cuando el bucle (correr→ganar→personalizar→historia avanza) es
complete, coherente y con identidad — no cuando sobran contenido.** NFS Underground 2 (roam+
taller+historia) y Initial D (touge+escalera de rivales) marcan el mismo estándar.

**Definición operativa de PRODUCTO para 1th-finishline (los 6 criterios, todos obligatorios):**
1. Bucle completo: elegir evento → correr (contra rivales/ghost) → cobrar → comprar/en el GARAGE → avanzar capítulo.
2. Mundo con identidad: día/noche, tráfico, NPCs, regiones con carácter (hoy: páramo con carretera).
3. Personajes presentados con calidad: VRM optimizados, retratos correctos, elenco con roles.
4. Historia jugable de principio a fin (capítulos + eventos sandbox).
5. Audio completo: música + coche + ambiente + UI.
6. UI/HUD con identidad propia (fuente, velocímetro, menús, telemetría) y cero bugs bloqueantes.

## 2. Reparto ALFA / BRAVO

- **ALFA — "La cara y la progresión"**: todo lo 2D, lo audible y lo narrativo: HUD, fuentes,
  velocímetro, telemetría, menús, GARAGE, personajes/VRM, historia, audio, save, resultados.
- **BRAVO — "El mundo y las máquinas"**: todo lo 3D y simulado: mundo/ambiente, tráfico/NPC,
  rivales, física, coches, luces, efectos, streaming, rendimiento.

Reparto de archivos (partición disjunta, para trabajar en paralelo sin pisarse):

| Dueño | Archivos |
|---|---|
| ALFA | hud.c, menu.c, select.c, ui_core.c, options.c, dialog.c, dialog_ui.c, portrait.c, credits.c, economy.c, save.c, parts.c, tuning.c, vinyl.c, audio_sys.c, anim_vrm.c, common.h, main.c |
| BRAVO | world.c, japon.c, japon_debug.c, track.c, track_model.c, route.c, decor.c, camera.c, car.c, model.c, model_vd.c, tools/mundo_japon/* |

Regla de integración: BRAVO expone funciones con cabecera propia y NO toca main.c/common.h;
ALFA es dueña de main.c y conecta los ganchos de BRAVO (rivales, día/noche, tráfico) en una
única pasada de integración. Los assets nuevos de BRAVO van a `assets/mundo_japon/` y de ALFA
a `assets/ui/`, `assets/audio/`, `assets/dialogos/`. Verificación por commit: build.sh + smoke
headless 25 s (exit 124) + harnesses en TODO OK. Commits en español, push a main (o ramas
`vibe/alfa-*`/`vibe/bravo-*` si se lanzan en paralelo; integración con merge --no-ff).

---

## 3. Lista maestra de tareas

Etiquetas: **(IA)** = automatizable por agente end-to-end; **(HUMANO)** = requiere al admin
(decisión, gusto o contenido); **(IA+HUMANO)** = la IA produce candidatos, el admin elige.

### MUNDO Y AMBIENTACIÓN — BRAVO
| # | Tarea | Etiqueta |
|---|---|---|
| M1 | Regen del mundo con fixes 6d10810 (intersecciones trancadas, guardarrail) — los assets jugables NUNCA se hornearon | (IA) |
| M2 | Barreras consistentes en todo el mapa: sin muros fantasma en cruces, alturas correctas, sin zonas atrapables | (IA) |
| M3 | Carretera: asfalto tileable + marcas viales + variación por región (hoy repite y "gira") | (IA+HUMANO) |
| M4 | Fraccionamiento oficial en regiones (touge/ciudad/rural) como DATOS, con orden de construcción | (IA propone → HUMANO aprueba) |
| M5 | Ciclo día/noche: cielo, sol/luna, iluminación, ventanas encendidas, farola encendida — la identidad del juego es nocturna y no existe la noche | (IA) |
| M6 | Niebla y ambiente por región/hora + recorte de dibujado (hoy: páramo visible hasta el horizonte vacío) | (IA) |
| M7 | Tráfico NPC: coches circulando por las rutas (colisionables o "fantasma" según modo) | (IA) |
| M8 | Peatones NPC en núcleos urbanos (billboards o VRM low-poly) | (IA) |
| M9 | Vegetación y decor variados por región (árboles nuevos no-infantiles, arbustos, campos, vallas) | (IA+HUMANO) |
| M10 | Mobiliario urbano: semáforos, señales, farolas (encendidas de noche), tiendas con letreros | (IA) |
| M11 | Vida: sonido ambiental por región/hora, detalle menor (avisos, basura, marquesinas) | (IA) |
| M12 | Clima simple (lluvia ligera con shader barato) — OPCIONAL | (IA) |

### PERSONAJES Y REPRESENTACIÓN — ALFA
| # | Tarea | Etiqueta |
|---|---|---|
| P1 | Optimización VRM: decimate a presupuesto de tris, atlas de texturas, LOD — hoy "supermal optimizados" (31-62k tris c/u) | (IA) |
| P2 | Estilo visual coherente PS2/cel-shading: shader toon propio + contorno + paleta unificada (hoy "mal representados") | (IA propone → HUMANO aprueba) |
| P3 | Remapeo hablante→VRM correcto en todos los diálogos (retratos fieles al personaje) | (HUMANO) |
| P4 | Elenco final: elegir ~8 de los 21 VRMs con roles (rivales, amigos, dueño de taller) y revisar licencias | (HUMANO) |
| P5 | Animaciones básicas (idle, hablar, caminar) en diálogos y en el mundo | (IA) |
| P6 | Rivales con identidad: coche + retrato + nombre + frases de reto/victoria/derrota | (IA; nombres HUMANO opcional) |

### COCHE Y CONDUCCIÓN — BRAVO
| # | Tarea | Etiqueta |
|---|---|---|
| C1 | Iteración de manejo: queja concreta del admin → ajuste de 1 de los 4 parámetros (asistente, alineación, techo trasero, floor) | (HUMANO feedback + IA ajusta) |
| C2 | Rivales de carrera: IA siguiendo la ruta con skill/rubber-banding por evento | (IA) |
| C3 | Ghost del récord personal (los datos ya se guardan) | (IA) |
| C4 | Colisión coche-coche (imprescindible para rivales) | (IA) |
| C5 | Luces emisivas del coche: freno/marcha atrás + faros funcionales de noche | (IA) |
| C6 | Efectos: marcas de neumático, polvo fuera de pista, chispas al chocar, llama de escape | (IA) |
| C7 | Sistema de anclas por coche + receptor del pipeline Wings→juego (piezas del admin) | (IA infra) + (HUMANO modelos) |
| C8 | Rines como piezas (2-3 estilos procedurales) | (IA) |
| C9 | Harness de regresión de física (umbrales: 0-100, lat-g máxima, deslizamiento) para no romper C1 al tocar nada | (IA) |

### UI / HUD / PANTALLAS — ALFA
| # | Tarea | Etiqueta |
|---|---|---|
| U1 | Fuente nueva con identidad (hoy Rajdhani genérica "feísima"): estilo arcade japonés, jerarquía tipográfica | (IA propone → HUMANO aprueba) |
| U2 | HUD v2: zonas ancladas y escalables; fusionar DrawLapHud+DrawTrackStrip (mismo rect hoy); expulsar el cheat-sheet a pausa | (IA) |
| U3 | Velocímetro circular NUEVO dibujado por código (el PNG actual es feo y de baja resolución), con marcha/RPM integrados, sin duplicar la velocidad | (IA propone → HUMANO aprueba) |
| U4 | Telemetría real (F1): g-lat/g-long, slip por eje, transferencia de carga, inputs, basada en lo que car.c ya calcula; fuera la redundante/inútil actual | (IA) |
| U5 | GARAGE completo: nuevo GAME_STATE_GARAGE con pestañas (rendimiento/carrocería/vinilos/rines), compra con dinero, preview girando, stats antes/después | (IA) |
| U6 | Menús con identidad: fondo animado (coche en carretera nocturna), transiciones, iconografía | (IA) |
| U7 | Pantalla de resultados (tiempo, récord, dinero ganado, posición) tras cada vuelta/carrera/evento | (IA) |
| U8 | Selección de pista y de coche decentes: grid con thumbs, ficha (longitud/CP/dificultad), coche rotando con ficha de specs | (IA) |
| U9 | Tutorial/onboarding en el juego (secuencia guiada al primer arranque) | (IA) |
| U10 | Reasignación de teclas en UI + gamepad verificado en menús | (IA) |
| U11 | Opciones extendidas: volúmenes separados (música/SFX/motor), FOV de cámara, brillo, calidad de decor | (IA) |
| U12 | Minimapa/GPS en carrera (existe solo en debug) | (IA) |
| U13 | Escalado de toda la UI a cualquier resolución | (IA) |

### HISTORIA Y PROGRESIÓN — ALFA
| # | Tarea | Etiqueta |
|---|---|---|
| H1 | Sistema de capítulos: estado narrativo persistente, disparadores (ganar X, dinero Y, lugar Z), gating de eventos | (IA) |
| H2 | Plantillas de eventos sandbox: duelo en ruta, reto de tiempo, entrega — instanciables por datos | (IA) |
| H3 | Guion de la historia completa + escenas (el motor de diálogos está ocioso con 1 sola escena) | (HUMANO escribe; IA formatea a dialogos/*.txt) |
| H4 | Economía balanceada: curva de precios/pagos por capítulo | (IA propone → HUMANO aprueba) |
| H5 | Puntos de interés físicos en el mundo: taller/garaje, puntos de reunión nocturna, líneas de salida | (IA) |
| H6 | Persistencia del progreso narrativo (SaveVerdict ya existe sin usar) | (IA) |

### AUDIO — ALFA
| # | Tarea | Etiqueta |
|---|---|---|
| A1 | Música: menú + carrera + resultados (generada o CC con licencia documentada) — hoy no existe NADA de música | (IA genera → HUMANO aprueba) |
| A2 | SFX del coche: derrape, viento, choques, nitro, cambios de marcha | (IA) |
| A3 | Motor: re-evaluar fix de costuras (A3 del backlog); si sigue roto, límite de pitch por marcha | (IA) |
| A4 | Ambiente por región/hora (grillos, ciudad, túneles) | (IA) |
| A5 | Sonidos de UI (navegar, confirmar, cobrar) | (IA) |

### MODOS DE JUEGO — BRAVO (hooks) + ALFA (pantallas)
| # | Tarea | Etiqueta |
|---|---|---|
| J1 | Contrarreloj pulida (hoy lo único que existe) + récord ghost + resultados | (IA) |
| J2 | Carrera contra rivales con posiciones (Economy_PayoutForPosition ya existe huérfana) | (IA) |
| J3 | Batalla estilo TXR: duelo 1v1 por la ruta con barra de SP — identidad de género barata de implementar | (IA) |
| J4 | Sprint punto-a-punto en el mundo abierto | (IA) |
| J5 | Modo drift con puntuación en pantalla (los puntos ya existen ocultos) | (IA) |
| J6 | Eventos nocturnos programados (liga de rivales por orden) | (IA) |

### TÉCNICA / QA / RELEASE — ALFA y BRAVO según tabla
| # | Tarea | Etiqueta | IA |
|---|---|---|---|
| Q1 | Presupuesto Celeron 847: medición de frame, LOD real, culling, perfil de streaming | (IA) | BRAVO |
| Q2 | Save robusto: slots múltiples, versionado, integridad | (IA) | ALFA |
| Q3 | Validación in-game de los fixes aplicados (intersecciones, audio, guardarrail) | (HUMANO) | — |
| Q4 | Icono, branding, página del juego, changelog | (HUMANO; IA maqueta) | ALFA |
| Q5 | Licencias completas de TODOS los assets nuevos | (IA) | ambas |
| Q6 | Playtests estructurados con lista de verificación | (HUMANO) | — |
| Q7 | Build de release etiquetado + install.sh verificado en Void | (IA) | BRAVO |

## 4. Hitos (sin tiempos — por criterio, no por calendario)

- **VERTICAL SLICE (el próximo objetivo)**: M1-M6 + P1-P2 + C1-C3 + U1-U4 + U5 básico + H1 + A1-A2 + J1 (región única). Criterio de paso: **una persona externa juega 20 minutos sin preguntar nada y describe el juego como "de noche, con rivales y taller"**.
- **ALPHA**: toda tarea (IA) de la lista hecha; faltan contenido y guion.
- **BETA**: H3 completo + P4 (elenco) + M4 todas las regiones + A1 música final + J2-J6.
- **PRODUCTO (Gold)**: Q3 + Q6 pasados, H4 aprobado, Q4/Q7 hechos. = los 6 criterios de §1.

## 5. Fuera de alcance (no discutir de nuevo)

- Portear/converter coches de otros juegos (orden del admin).
- Sliders de cuerpo/cara in-game para VRM (licencia pixiv).
- PBR/postproceso (presupuesto Celeron 847).
- Reemplazo de assets del catálogo sin orden explícita.

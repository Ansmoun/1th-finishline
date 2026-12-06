> **REFERENCIA PARCIALMENTE HISTÓRICA (ACTUALIZACION-2026-12-05).** La línea de coches
> de este informe fue cancelada (prohibido portear: ver `docs/PLAN-PRODUCTO.md` §5).
> Las fuentes de personajes/otros assets se conservan como referencia de licencias.

# Investigación de assets — candidatos que encajan con la dirección

> **Estado (2026-12-04):** investigación cerrada. Coches ejecutados (ver
> `INFORME_CARS_MIDPOLY.md`); personajes: línea 2D archivada, decisión vigente
> VRM 3D (`DECISIONES.md`). Se conserva como referencia de fuentes con licencia.

Investigación de coordinación (2026-12-04) tras el énfasis del administrador:
**los assets son la mayor preocupación del proyecto**. Objetivo: fuentes de
modelos 3D con licencia compatible con GPL 3 (CC0/CC-BY/CC-BY-SA ideal;
JAMÁS "free for personal use"), **preferentemente por partes/modulares**,
que se acerquen al look de DIRECCION §1bis (vibrante, mid-poly, anime-3D de
formas simples, NO chibi, NO Kenney plano).

Regla transversal: **ningún asset entra al juego sin su fila en LICENSES con
fuente+autor+licencia+enlace**, y sin verificación de carga (patrón
`check_glb` + render de verificación). Esta lista es de CANDIDATOS, no de
assets aceptados.

---

## 1. Personajes (el hueco más difícil: "anime 3D" CC0 casi no existe)

La honestidad primero: **no hay, hoy, un pack CC0 de personajes "anime 3D
mid-poly" de calidad reconocible como tal**. Lo que sí existe es una base
modular riggeada sobre la que construir el look propio. Estrategia
recomendada: **cuerpo modular libre + cabezas/pelo propios** (la parte que
hace que se lea "anime"), y animaciones prestadas de packs CC0.

| Fuente | Licencia | Qué da | Encaje | Enlace |
|---|---|---|---|---|
| **Quaternius — Universal Base Characters** | CC0 | 6 humanos riggeados (rig humanoid estándar, topología para animar) | BASE ideal: cuerpo neutro, proporciones normales (no chibi) | quaternius.com/packs/universalbasecharacters.html |
| **Quaternius — Modular Character Outfits** | CC0 | 12 outfits, **62 piezas intercambiables**, 3 variantes de textura | Personalización por partes: el sistema de ropa del juego casi gratis | quaternius.com (packs) |
| **Quaternius — Ultimate Animated Character Pack** | CC0 | 50+ personajes animados | Referencia de animaciones y auto-placeholders | quaternius.com/packs/ultimatedanimatedcharacter |
| **KayKit (Kay Lousberg) — packs de personajes** | CC0 | Rigged+animados, **25+ accesorios por pack**, series mensuales 1-6 (14-15 c/u, estilo "con piernas"), FBX/GLTF | Accesorios, NPCs variados; estilo cartoon-corporal sólido — evaluar contra el look objetivo | kaylousberg.itch.io / GitHub: KayKit-Game-Assets (git clone OK) |
| **Polygonal Mind — 100 Avatars (R1+R2)** | CC0 | 167 humanos riggeados en FBX/glTF (Sketchfab/Poly Pizza) | Variedad de NPCs; evaluar calidad por modelo | Sketchfab (canal Polygonal Mind) |
| **KayKit — Character Animations** | CC0 | 133 animaciones humanoides (Rig_Medium/Large), retargeteable | Animación fluida del personaje: idle/walk/run/emotes | kaylousberg.com/game-assets/character-animations |
| Animaciones CMU mocap (RancidMilk fbx/gltf) | Dominio público (CMU) | Biblioteca masiva de mocap convertida | Fuente extra de clips para retarget | rancidmilk.itch.io/free-character-animations |

⚠️ **VRoid/VRM: NO usable como asset incluido.** Los modelos VRM tienen
licencia por-modelo con redistribución frecuentemente prohibida, y los
modelos hechos con VRoid Studio usan partes base de pixiv con condiciones
propias. Un juego GPL 3 distribuye los modelos = redistribución. Prohibido
incluirlos salvo licencia CC0/redistribución-explícita verificada por modelo
(documentada en LICENSES). VRoid Studio sí sirve como **herramienta de
referencia** para las proporciones/anatomía del look anime.

## 2. Coches (bodykits modulares — prioridad del sistema de tuning)

| Fuente | Licencia | Qué da | Encaje | Enlace |
|---|---|---|---|---|
| **IceMaan — Free Low Poly Car (3 variantes)** | CC0 | **3 body kits + 4 llantas + alerones**, multi-material, sin texturas, FBX | El candidato directo para el **sistema de bodykit por piezas** | icemaan.itch.io (3 packs: car, car2, car3) |
| itch.io — serie "Modular Car" (1992 Sedan, 1959 Mini, 1995 Van) | VERIFICAR por pack | Coches modulares por piezas | Verificar licencia antes de cualquier uso | itch.io tag "cars + modular" |
| **Quaternius — LowPoly Cars** | CC0 | Coches low-poly completos | NPCs/tráfico, quizá jugador si el estilo encaja | quaternius.itch.io/lowpoly-cars |
| "JDM Style LowPoly Car Pack — Nepenthe" | VERIFICAR | Coches JDM estilizados | El estilo que buscamos para el catálogo final; licencia primero | itch.io tag cars+low-poly |
| designersoup — Low Poly Car Pack | ⚠️ COMPLEJA | Coches atractivos | **Cuidado**: hay discusión pública de que la licencia declarada contradice CC0 ("crayon license"). Descartado hasta aclaración | designersoup.itch.io |
| Catálogo actual VDrift/SR (ya en repo) | GPL / CC0-CC-BY-SA | 14 coches GLB funcionales | **Banco de pruebas**, igual que las pistas TORCS (ver §4) | assets/cars/ |

## 3. Entorno (carreteras abandonadas → ciudad semirural)

| Fuente | Licencia | Qué da | Encaje | Enlace |
|---|---|---|---|---|
| **Quaternius — Modular Streets Pack** | CC0 | Calles modulares combinables | Retícula de ciudad del mundo abierto | quaternius.com/packs/modularstreets.html |
| **Quaternius — Buildings (100+ texturizados)** | CC0 | Edificios low-poly con textura horneada, incl. pack modular de carreteras | Relleno urbano masivo a bajo coste | quaternius.com |
| **Quaternius — Farm Buildings / Nature** | CC0 | Rural: granjas, árboles, props | La parte "semirural" y "carreteras desoladas" | quaternius.com |
| **KayKit — City Builder Bits** | CC0 (verificar página del pack) | Props urbanos modulares estilo KayKit | Props de calle, mobiliario | kaylousberg.itch.io |
| **Kenney — Retro Urban Kit (PS1-style)** | CC0 | Piezas urbanas estilo PS1 | ⚠️ Con pinzas (regla del administrador): evaluar que no arrastre el look "Kenney plano" | kenney.nl |
| OpenGameArt colecciones CC0 (espejos zuujis-cc0 en GitHub) | CC0 | Miscelánea 3D (clonables con git, sin wget) | Búsqueda dirigida por necesidad | github.com/zuujis-cc0 |
| Poly Pizza / Sketchfab filtro CC0 | CC0/CC-BY por modelo | Archivo Google Poly + todo Sketchfab | Búsqueda dirigida; verificar licencia POR modelo | poly.pizza, sketchfab.com |

## 4. Sobre los coches que "desentonan" — recomendación de coordinador

Tratar el catálogo actual de 14 coches **igual que las pistas TORCS**: son
banco de pruebas, no producto final. Opciones, de menor a mayor esfuerzo:

1. **Clasificar** en una tabla: cuáles sirven (encajan con el look objetivo)
   y cuáles desentonan — con render de referencia por coche. Lo decide el
   administrador a la vista (su veredicto visual manda).
2. Los que desentonan **no se tiran**: quedan como pruebas de física/sistemas
   y como set de comparación del pipeline de conversión.
3. El catálogo final se construye en paralelo con el sistema de bodykit:
   coches base propios (o de kits modulares verificados) + piezas — así el
   "desentono" se corrige por diseño, no parcheando texturas.

## 5. Plan de verificación (próxima sesión ALFA)

1. Bajar candidatos vía `git clone` (KayKit tiene espejos GitHub) o descarga
   directa de itch (el sandbox puede descargar de itch.io; Sketchfab requiere
   cuenta — evaluar en sesión activa).
2. Pipeline: FBX/GLTF→GLB con `tools/cars/convert.py` (o variante), `check_glb`,
   render de verificación estilo `carsnap` pero para personajes/props
   (`charsnap`), con la misma disciplina de veredicto del usuario.
3. Tabla de veredicto por asset: encaja / no encaja + por qué. NADA entra a
   `assets/` sin ella.
4. Verificar la licencia de Quaternius **por pack**: los packs nuevos usan
   "Quaternius Asset License (QAL)" (no es CC0); usar solo packs cuyo campo
   License diga CC0 y guardarlo en LICENSES.

## Veredicto del administrador (sesion activa 2026-12-04): personaje procedural DESCARTADO

El prototipo `tools/chars/anime_char.py` (primitivas parametricas) fue
evaluado visualmente por el administrador y RECHAZADO: "parece un prototipo
de video 3D del 85". Confirmado con evidencia: un personaje anime NO se
construye con figuras basicas; necesita un **molde real (base mesh
esculturada, compuesta)**. NINGUN agente debe reinvertir tiempo en
personaje procedural. El prototipo queda como banco de pruebas del pipeline
(GLB + texturas + charsnap + verificacion), no como direccion de arte.

La ruta valida sigue siendo la tabla de arriba: base modular riggeada
(Quaternius Universal Base) + cabezas/pelo que vendan el look anime +
outfits por piezas (Quaternius Modular Outfits, 62 piezas). El veredicto
visual de cada candidato lo da el administrador via charsnap ANTES de
entrar a assets/.

## 2.5D: analisis de la idea del administrador

Preguntado por el administrador. Respuesta tecnica:

- **NO para el jugador ni personajes personalizables**: la personalizacion
  extrema por piezas (bodykit, vinilos propios, ropa) en 2D implica
  pre-renderizar sheets de sprites por CADA combinacion de piezas x angulo
  x animacion = explosion combinatoria. En 3D es solo cambiar mallas.
- **NO para la estetica objetivo**: el look descrito (mid-poly recorriendo
  carreteras con camara persiguiendo, dia/noche) necesita volumen real;
  sprites planos lo rompen.
- **SI como optimizacion puntual**: NPCs/trafico lejano en billboard o
  impostores (sprites renderizados desde el propio modelo 3D, tecnica
  estandar de LOD). Eso es 2.5D como herramienta de rendimiento, no como
  estilo. Anotado como opcion para la fase de optimizacion del mundo
  abierto (ver MUNDO_ABIERTO.md).

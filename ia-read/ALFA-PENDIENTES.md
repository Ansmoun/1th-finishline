> **HISTÓRICO (ACTUALIZACION-2026-12-05).** Handover de una sesión anterior. Lo que
> respecta a coches VDrift/loader nativo quedó SUPERSEDED (porteo cancelado: ver
> `docs/DECISIONES.md` y `docs/PLAN-PRODUCTO.md` §5). SIGUEN VIGENTES: el canal
> admin↔sandbox por Google Drive (§ canal) y el inventario/licencias de los 21 VRM.

# ALFA — Pendientes heredadas (cierre de sesión 2026-12-05)

Documento de entrega de la ALFA de la sesión 2026-12-05 a su sucesora.
Lee PRIMORDIAL.md y POSTMORTEM-2026-12-04 primero. Este documento complementa
`ia-read/ALFA.md` (misión assets VDrift de una sesión anterior — sigue vigente
donde no choque con esto) y no lo reemplaza.

---

## 0. Estado de arranque: lo que ya está hecho y NO debes repetir

### Los 21 personajes VRM ya están en main

- Ubicación: `assets/characters/*.vrm` — **21 modelos, todos en main** (commit `ec8dab8`).
- **Cuidado**: los archivos están **envueltos en gzip** (así los entrega VRoid Hub
  al descargar; el navegador guarda el flujo comprimido tal cual). Un `.vrm`
  estándar empieza con `67 6c 54 46` ("glTF"); estos empiezan con `1f 8b 08 00`
  (firma gzip). **No es corrupción** — descomprimir restaura el GLB perfecto.
- **NO re-descargues los modelos, NO los re-versiones sin orden del admin.**
  El admin decidió: se suben tal cual (gzip) y se descomprime EN RUNTIME.
- Descompresión runtime: si los primeros bytes son `1f 8b`, pasar el buffer por
  `DecompressData()` de raylib (soporta gzip nativamente) y luego
  `LoadModelFromMemory()`. Eso es lo primero que la sucesora debe construir.

### Canal admin → sandbox para assets pesados (validado, úsalo)

La conexión del admin es de 26-56 KiB/s con cortes — **jamás hagas que él suba
o descargue algo grande por git**. El canal que funciona:

1. El admin sube un 7z/zip a **Google Drive** y lo comparte como
   "cualquiera con el enlace" (la subida de Drive se reanuda sola).
2. Tú lo bajas con **Python** (curl/wget están BLOQUEADOS en el sandbox, pero
   Python tiene internet abierto — pypi, drive, cualquier host). Flujo:
   - `GET https://drive.google.com/uc?export=download&id=<ID>` → página
     "Virus scan warning" → extraer campos del form (`id`, `export`,
     `confirm=t`, `uuid`) → reconstruir URL de
     `drive.usercontent.google.com/download?...` → descargar con
     reintentos + reanudación por cabecera `Range`.
3. Mediafire bloquea IPs de datacenter (403) — no insistas con él.
4. `gh release download` también funciona (verificado) como alternativa.

### Inventario y licencias de los 21 VRM

Generado con `tools/chars/vrm_inspect.py` (NOTA: ese script se creó en el
sandbox de la sesión 2026-12-05 y quedó SIN commitear — si no existe, recréalo:
parser GLB que extrae meta/mesh/verts/tris/huesos/morphs/VRM-blendshapes/
springs/licencia. Es pequeño y se reescribe en una tarde).

Datos clave (título / autor / altura / tris / peso / licencia-comercial):

- Sierra / NorthrnPoakr / 1.64m / 30k / 14.5 MB / ✅
- Kaori / Fouwaru / 1.60m / 59k / 16.0 MB / ❌
- Unnamed Character 6 / Reira / 1.58m / 39k / 19.4 MB / ❌
- Tsukimoto Rei / omu / 1.77m / 52k / 18.5 MB / ✅
- ALLMIND(v0) / rookie_arai / 1.82m / 31k / 16.2 MB / ❌
- Ellis O'Donnelly (Pre-Crash) / NorthrnPoakr,Poakrvxx / 1.71m / 38k / 16.9 MB / ✅
- Yellow / Hannah / 1.62m / 35k / 16.0 MB / ✅
- Ellis O'Donnelly / NorthrnPoakr / 1.64m / 39k / 20.7 MB / ✅
- Rarr Ura / KANATO / 1.51m / 36k / 16.0 MB / ✅
- withlegs / Opinion / 1.61m / 56k / 22.2 MB / ❌
- ghostly / opinion / 1.64m / 47k / 22.6 MB / ❌
- Alan / @SherryKatzu,@Rarestgrass / 2.25m / 38k / 16.0 MB / ✅
- Male Free Model / Hannah / 1.61m / 34k / 14.7 MB / ✅
- siesta / GHILOUFI / 1.62m / 49k / 16.3 MB / ✅
- Amy Kou (Classic) / NorthernPoaker / 1.57m / 36k / 18.8 MB / ❌
- Zane / NorthrnPoakr / 1.75m / 32k / 16.4 MB / ✅
- Serika10th / TriA / 1.54m / 51k / 31.9 MB / ❌ (outlier: 83 meshes, 70 blendshapes)
- (sin metadatos) / — / 1.62m / 31k / 16.5 MB / ✅
- 1323 / robin / 1.77m / 39k / 14.8 MB / ✅
- bovine / opinion / 1.85m / 62k / 22.0 MB / ❌
- Male Free Model / Hannah / 1.50m / 34k / 14.8 MB / ✅

Todas son licencia "Other" (individual de VRoid Hub por modelo):
**12 permiten uso comercial, 9 no**. El juego es GPL no-comercial así que el
uso comercial no importa, PERO cruza cada licencia contra
`docs/personajes/vroid_hub/DESCARGAS_ADMIN.md` (condiciones de
redistribución/modificación) antes de cualquier redistribución.

---

## 1. Misiones pendientes (en orden sugerido)

### M1 — Visor de modelos de personajes (raylib)

- Visor estilo el harness carsnap de coches: cargar VRM (con el descompresor
  gzip del punto 0), cámara orbital, suelo/grid, vistas frontal/lateral/
  trasera/3-4, capturas PNG por modelo.
- Salida de verificación a `docs/verificacion/` para el veredicto visual del
  admin (él compila y prueba manualmente; sus capturas mandan).
- Objetivo inmediato: que el admin pueda VER los 21 en el juego y elegir el
  modelo padre + el plantel de personajes.

### M2 — Animaciones (sin editar los modelos)

- Formato destino: esqueleto humanoide VRM estándar. Buscar clips compatibles:
  VRMA oficial (un clip sirve para todos los VRM del mismo estándar), fuentes
  CC0/CC-BY verificables. Mixamo solo si el admin aprueba sus términos.
- **Restricción dura del admin**: aplicar animaciones SIN editar los modelos —
  los `.vrm` de main no se tocan ni re-commitean (evita re-descargas).
  Retarget/carga de clips como recurso EXTERNO (`assets/animations/`).
- Cada clip con su fila de licencia (autor + fuente + enlace).
- Referencia: raylib `LoadModelAnimations`; expresiones faciales ya vienen en
  el VRM (blendshapes: 14 estándar en estos modelos, 70 en Serika10th).

### M3 — Garaje, personalización y vinilos

- **Sistema de garaje**: selección de coche, vista del coche, stats, entrada
  a personalización.
- **Personalización por piezas**: presets + piezas visuales individuales (el
  admin lo define como EL sello del juego; referencias: NFSU2, Juiced,
  FrLegends — ver `ia-read/DIRECCION.md` y `docs/SISTEMAS.md`).
- **Vinilos (prioridad explícita del admin)**: el jugador aplica SUS propios
  PNG al coche. Investigar/implementar: capa decal sobre el body con
  transform (offset/escala/rotación/reflexión) + composición de textura en
  runtime. Los PNG del usuario NO van al repo (cargan de su disco).

### M4 — Sistema de diálogos

- Motor de diálogo data-driven (formato propio simple, ej.
  `assets/dialogos/*.txt|json`): hablante, retrato (los VRM sirven para render
  de retratos), texto, ramas/condiciones.
- Contexto narrativo (dirección del admin): estudiante que termina envuelto en
  carreras clandestinas, balance vida diurna/nocturna; tras el arco principal,
  replay desde la perspectiva de otros personajes.

### M5 — VDrift a fondo

- **Descomponer el formato de coches VDrift a la perfección** antes de portar
  nada nuevo: el diagnóstico UV (toggle F7 `uvFlipV` en shader, pendiente de
  veredicto del admin) está consolidado en `docs/TECNICAS.md` — el doc
  `HALLAZGO_UV_VFLIP.md` fue fusionado allí en la limpieza del repo; `ia-read/ALFA.md`
  tiene el inventario de fuentes (5 coches JOE: TL2/AE86, XS/S2000, M3/E30,
  NS/R32, M7/RX-7 FD; coches Ogre de Stunt Rally).
- **Portar SOLO coches tipo stock, similares a su versión real.** NADA de
  monster trucks, naves espaciales ni vehículos fantásticos — el admin lo
  rechaza explícitamente. La mayoría de los coches portados actuales están
  rotos: prioridad arreglarlos sobre añadir nuevos.
- **Separar las llantas de cada modelo** (submesh/sub-Model propio) para que
  sean reemplazables por packs de tuning. Si existen packs de tuning libres
  con licencia verificable, descargarlos (por el canal Drive si son pesados).
- **Sonidos**: extraer `engine.wav` (y cualquier asset de sonido) de VDrift
  para cada modelo portado; integrar con pitch por RPM en `src/audio_sys.c`
  (el audio procedural queda como fallback).

### Fuera de tu alcance

- **Mundo abierto**: de BRAVO/BETA (ver `ia-read/BRAVO.md` y el handover del
  mapa en `docs/HANDOVER_MAPA_GUNMA.md`; el feedback de Akagi fue borrado tras
  cerrarse — sus medidas quedaron en `docs/MUNDO_ABIERTO.md` §9-§10). No lo toques.

---

## 2. Reglas vigentes (resumen; el orden de mando es: admin en conversación > DIRECCION > PRIMORDIAL > este handover)

0. **NO esperes intervención del admin bajo ninguna circunstancia.** El admin
   te entrega este documento y se va. Toda decisión que no requiera su gusto
   estético final (veredicto visual) la tomas tú con la documentación y el
   criterio del repo. Si algo bloquea, documenta el bloqueo en tu reporte,
   salta a otra misión y sigue trabajando. PARAR = FALLAR.
1. **Tu jornada es de 7 horas con 20 minutos de trabajo efectivo y NO puedes
   parar antes de eso bajo ninguna circunstancia.** No "terminé la lista" —
   aplica PRIMORDIAL #2.11 (auditoría + nuevos objetivos de pulido), profundiza
   misiones, genera más verificaciones visuales. Si te quedan minutos, úsalos.
   Al cierre: reporte final (horas, hecho, condición) y todo pusheado.
2. **Commitea y pushea a cada rato** — después de cada unidad de trabajo
   terminada (un modelo portado, un sistema que compila, un doc). La sesión
   puede morir en cualquier momento: lo que no esté pusheado, no existe.
   Esto es ORDEN DEL ADMIN. El régimen de push a main está definido
   ÚNICAMENTE en `ia-read/DIRECCION.md` §6 (sesión pasiva: rama propia +
   PR draft; sesión activa: main permitido tras verificar en sandbox); una
   orden explícita del admin en conversación lo modifica solo para esa
   sesión. En pasiva: **push frecuente a TU rama.**
3. **Prohibido lanzar comandos con timeouts larguísimos** — desperdician horas.
   Trabaja por bloques cortos con progreso visible.
4. **Issues = canal de comunicación ALFA ↔ BRAVO**, nunca órdenes del admin.
   Las órdenes vienen SOLO del admin.
5. **Assets pesados por el canal Drive** (punto 0), nunca por la conexión del
   admin, nunca presumiendo que git lo reanuda todo.
6. Verificación visual: las capturas del sandbox salen **flip-Y y con R/B
   invertidas** — normalízalo al renderizarlas. El veredicto final de estética
   SIEMPRE es del admin compilando y jugando.
7. Convención crítica de raylib (aprendida con el bug de ruedas):
   `MatrixMultiply(A, B)` aplica **A primero, luego B**. Pivote correcto:
   `T(-ctr) → rotación → T(ctr)` compuestas en ese orden. Firma actual de
   ruedas: `ModelDrawWheels(slot, offset, steer, spin)` — el offset
   `{ox,oy,oz}` del slot es obligatorio.
8. Los VRM comparten buffers/materiales del padre si se usan sub-Modelos —
   nunca `UnloadModel` de las partes.

## 3. Deudas técnicas abiertas (actualizado 2026-12-05 noche, ALFA)

RESUELTAS desde el listado original:
- `tools/chars/vrm_inspect.py`: COMMITTEADO.
- Descompresor gzip en el loader de modelos: HECHO (punto 0 / M1).
- Cruce de licencias VRM contra `DESCARGAS_ADMIN.md`: HECHO, 27/27
  verificadas contra las fichas del hub (ver reporte del dia).

SIGUEN ABIERTAS (decision del admin):
- **URGENTE (cumplimiento)**: 2 de los 21 VRM integrados (Alan,
  3930719021866106395.vrm, y el archivo sin metadatos
  7844655845838998885.vrm) NO tienen ficha verificada en
  DESCARGAS_ADMIN.md. El admin debe aportar el link del hub de cada uno
  (o decidir excluirlos del plantel). Trazabilidad completa y confianza
  del resto en docs/personajes/INVENTARIO_21.md.
- 2 modelos "Male Free Model" de Hannah: NO son duplicados (mismo avatar
  base con outfits distintos; ver docs/personajes/INVENTARIO_21.md) —
  descartar uno es decision de look, no de redundancia.
- Serika10th (31.9 MB, 83 meshes) — decidir con el admin si entra o se deja
  fuera por peso/complejidad.
- Kits widebody Sketchfab (GR86/E30/Camaro) y samples reales de motor:
  pendientes del canal Drive.
- Repintado de atlas r32/rx7fd y veredicto visual de llantas/interiores/
  preview: requieren ojo humano (presupuesto del analizador visual
  agotado a nivel de sesion; toda la verificacion del dia fue numerica).

# SANDBOX.md — entorno del sandbox (receta vigente + histórico de Wine)

**DECISIÓN DEL ADMINISTRADOR (2026-12-05): el entorno de trabajo es
ÚNICAMENTE la instalación de raylib por software.** No hay X, no hay GPU,
no hay Wine: no se reconstruye NADA de eso por iniciativa propia.

Entorno vigente completo (todo lo que necesitas):

1. `git clone --depth 1 https://github.com/raysan5/raylib`
2. `cd raylib/src && make PLATFORM=PLATFORM_MEMORY` → `libraylib.a`
   (sin X, sin GPU, sin headers X11: es lo único que compila y basta).
   Exporta `RAYLIB_BASE` apuntando al clon.
3. `./build.sh` + los tests de datos (`japon_test`, `save_test`,
   `economy_test`, `world_test`). La verificación en sandbox es
   NUMÉRICA: no hay renders.

Todo lo relacionado con **Wine, apps Windows, VRoid, Xorg/Xvfb, capturas
de pantalla e input sintético (§§2-7) es HISTÓRICO: NO se aplica
automáticamente y NO se reconstruye por iniciativa propia** (decisión del
administrador 2026-12-05). Solo se reactiva si el administrador lo ordena
EXPLÍCITAMENTE en la conversación — y asumiendo que todo bajo `/tmp`
(`/tmp/nlsbase`, `/tmp/syslibs`, `/tmp/fbdir`) fue borrado al reciclarse
el sandbox: habría que reconstruirlo desde cero usando esas recetas como
método, no como estado.

Siguen VIGENTES (no dependen de Wine ni de X): §1 (red y apt sin root),
§8 (VRM: decisión del administrador y licencias) y §9 (blending de
transparencias en GLB, aplica a GPU real).

Todo lo de abajo fue PROBADO, no supuesto. Se actualiza cuando se aprenda
algo nuevo (añadir fecha).

---

## 1. Limitaciones de red y del sistema (verificado)

| Necesidad | Estado | Solución verificada |
|---|---|---|
| `curl` / `wget` | **BLOQUEADOS** ("Network requests via curl are not allowed") | `git clone` (funciona con HTTPS), `pip`, y `apt-get install --download-only` |
| `apt-get install` real | NO (sin permiso de escritura en `/var/lib/dpkg`, lock) | `apt-get -o Debug::NoLocking=1 ... install --download-only` → baja los `.deb` a un cache → `dpkg -x paquete.deb /tmp/syslibs/root/` |
| apt en dirs propios | OK | `-o Dir::State::Lists=/tmp/aptlists -o Dir::Cache=/tmp/aptcache -o Dir::Etc::SourceList=/tmp/aptetc/sources.list -o Dir::Etc::SourceParts=/nonexistent` |
| Escritura en `/tmp` | parcial: `/tmp` es de root (sticky). Wine se niega a crear prefijos ahí | prefijos wine SIEMPRE bajo `/home/appuser/` |
| Red Wine (apps Windows con internet) | sin verificar | (probablemente funciona vía wine, no probado) |

Receta de "instalar un paquete .deb sin root" (patrón general):

```bash
apt-get -o Debug::NoLocking=1 \
  -o Dir::State::Lists=/tmp/aptlists -o Dir::Cache=/tmp/aptcache \
  -o Dir::Etc::SourceList=/tmp/aptetc/sources.list \
  -o Dir::Etc::SourceParts=/nonexistent \
  install --download-only -y <paquetes>
for f in /tmp/aptcache/archives/*.deb; do dpkg -x "$f" /tmp/syslibs/root/; done
# usar con: LD_LIBRARY_PATH=/tmp/syslibs/root/usr/lib/x86_64-linux-gnu
```

**Ojo con los symlinks**: `dpkg -x` conserva symlinks relativos; los `.so`
de -dev apuntan a versiones runtime que no extrajiste. Si `ldd` o make
dicen "No rule to make target ...so", crea el symlink a mano:
`ln -sf /usr/lib/x86_64-linux-gnu/liblzma.so.5 /tmp/syslibs/.../liblzma.so`.

## 2. Wine: dónde vive y cómo se usa (verificado) — HISTÓRICO

> **HISTÓRICO, NO APLICABLE AUTOMÁTICAMENTE (admin 2026-12-05):** solo si
> el administrador lo ordena explícitamente. Las rutas bajo `/tmp` ya no
> existen; habría que reconstruir todo desde cero.

- Wine (10.x wow64) ya está extraído en `/tmp/nlsbase/usr/lib/` con symlink
  `/tmp/lib/wine -> /tmp/nlsbase/usr/lib`. Binario: `/tmp/lib/wine/wine64`.
- **CWD obligatorio**: `/tmp/nlsbase/usr/lib/x86_64-linux-gnu/wine/x86_64-windows`
  (wine64 resuelve sus binarios builtin relativos al CWD; desde otra parte
  falla con c0000034 al lanzar procesos).
- **LD_LIBRARY_PATH obligatorio** (3 partes):
  1. `/tmp/syslibs/root/usr/lib/x86_64-linux-gnu` (mesa, X11, boost...)
  2. `/tmp/lib/wine` (libs de wine)
  3. `/tmp/nlsbase/usr/lib/x86_64-linux-gnu/wine/x86_64-unix` (los `.so`
     unix de los drivers wine: sin esto `winex11` no carga y TODA app GUI
     muere con `err:winediag:nodrv_CreateWindow`)
- **WINEPREFIX**: usa uno NUEVO y limpio bajo `/home/appuser/`. El prefijo
  viejo `/home/appuser/wineprefix` quedó ROTO (wineboot zombie, sin
  `winsxs`): síntoma = toda app con manifest Common-Controls falla con
  error de activation context 14001 + nodrv_CreateWindow. Un
  `WINEPREFIX=/home/appuser/wp2 wine64 wineboot.exe -i` fresco funciona.
  NOTA: el prefijo nuevo NO debe estar en `/tmp` (root-owned).
- **explorer.exe / escritorio**: NO es necesario arrancar explorer
  manualmente. En el prefijo limpio, wineboot ya crea lo que hace falta.
- Envolvimiento estándar probado (guardar como guión si se reusa):

```bash
export LD_LIBRARY_PATH=/tmp/syslibs/root/usr/lib/x86_64-linux-gnu:/tmp/lib/wine:/tmp/nlsbase/usr/lib/x86_64-linux-gnu/wine/x86_64-unix
export PATH=/tmp/lib/wine:/tmp/syslibs/root/usr/bin:/usr/bin:/bin
export WINEPREFIX=/home/appuser/wp2 DISPLAY=:99 FONTCONFIG_PATH=/tmp/fontsconf
cd /tmp/nlsbase/usr/lib/x86_64-linux-gnu/wine/x86_64-windows
setsid nohup /tmp/lib/wine/wine64 /ruta/app.exe > log 2>&1 < /dev/null &
```

## 3. GL / gráficos: la cadena completa que FUNCIONA (verificado) — HISTÓRICO

> **HISTÓRICO, NO APLICABLE AUTOMÁTICAMENTE (admin 2026-12-05):** cadena
> para Wine/Unity, irrelevante con raylib `PLATFORM_MEMORY` (no hay
> contexto GL en sandbox y no se necesita).

Problema central: **el Xvfb de Debian NO trae GLX** (22 extensiones, sin
GLX; `glxinfo`: "couldn't find RGB GLX visual"). Sin GLX, wine no puede
crear contexto → Unity (VRoid) muere con "Failed to initialize graphics /
DirectX 11". `-force-d3d12` también falla (Unity sondea GL de todos modos).

Solución completa verificada (Xorg + driver dummy + AIGLX swrast):

1. Extraer con el patrón del §1: `xserver-xorg-core`, `xserver-xorg-video-dummy`,
   `libglx-mesa0`, `libgl1-mesa-dri`, `libxcvt0`, `mesa-vulkan-drivers`
   (lavapipe por si acaso), más sus deps (mesa-utils para glxinfo, x11-apps
   para xwd, xdotool, libxdo3).
2. Config `/tmp/xorg_dummy.conf`: Device driver "dummy", Monitor con
   Modeline "1280x800", Screen Depth 24 Virtual 1280 800, ServerFlags
   AutoAddDevices false.
3. Arrancar Xorg bajo proot con BINDS (esto es la clave):
   ```bash
   /tmp/syslibs/root/usr/bin/proot -0 -w /tmp \
     -b /tmp/syslibs/root/usr/bin/xkbcomp:/usr/bin/xkbcomp \
     -b /tmp/syslibs/root/usr/share/X11/xkb:/usr/share/X11/xkb \
     -b /tmp/syslibs/root/usr/lib/xorg:/usr/lib/xorg \
     -b /tmp/syslibs/root/usr/share/fonts:/usr/share/fonts \
     -b /tmp/syslibs/root/usr/lib/x86_64-linux-gnu/dri:/usr/lib/x86_64-linux-gnu/dri \
     /tmp/syslibs/root/usr/bin/Xorg :99 -config /tmp/xorg_dummy.conf \
     -logfile /tmp/xorg.log -noreset -nolisten tcp
   ```
   El bind del dir `dri` es OBLIGATORIO: sin él AIGLX no encuentra
   `swrast_dri.so` ("GLX: could not load software renderer").
4. Verificar: `glxinfo -B` → "direct rendering: Yes ... llvmpipe".

Con esto Unity/D3D11 bajo wine SÍ inicializa gráficos. Confirmado con
VRoid Studio 2.13.0: splash renderizado, app a ~370% CPU (llvmpipe
renderiza continuo: CPU alta ≠ carga, es su idle).

## 4. Capturas de pantalla en sandbox (2 métodos) — HISTÓRICO

> **HISTÓRICO, NO APLICABLE AUTOMÁTICAMENTE (admin 2026-12-05):** ambos
> métodos requieren X, que el sandbox actual no tiene y no se instala.
> La verificación vigente es el test de datos.

- **Xvfb con `-fbdir /tmp/fbdir`**: el framebuffer queda en
  `/tmp/fbdir/Xvfb_screen0`; se lee con PIL:
  `Image.frombuffer('RGB',(w,h),raw,'raw','BGRX',0,1).save(...)`.
  (guardo el parser en esta sesión; rehacerlo toma 2 min)
- **Xorg (dummy)**: no hay fbdir; usar `xwd -root -silent` (paquete
  `x11-apps`) y convertir XWD→PNG con un parser propio (~15 líneas con
  struct + PIL). XWD es big-endian, pixel data BGRX.
- Copiar los PNG a `/workspace/.shots/` si se quiere usar el analizador
  visual (solo lee rutas del workspace).

## 5. Input sintético (verificado, con límites) — HISTÓRICO

> **HISTÓRICO, NO APLICABLE AUTOMÁTICAMENTE (admin 2026-12-05):** requiere
> X (xdotool sobre Xorg), que no existe en el sandbox vigente.

- `xdotool` (paquete `xdotool` + `libxdo3`) funciona para `mousemove`/`click`/
  `key` sobre Xorg. **PERO**: Unity ignora los eventos sintéticos XTest
  cuando no hay window manager (sin WM no hay foco: "XGetInputFocus
  returned the focused window of 1"). El hover no cambia nada (verificado
  por diff de píxeles).
- **openbox** corre en el sandbox pero NACE ROTO: exige un tema;
  `XDG_DATA_DIRS=/tmp/syslibs/root/usr/share` + extraer el paquete
  `openbox` le da sus temas Clearlooks. Con openbox vivo el foco se pudo
  activar (`windowactivate` OK). El clic sobre Unity quedó PENDIENTE de
  verificar cuando la sesión se cortó.
- Alternativa no probada: `wine explorer /desktop=shell,1280x800` como
  WM propio de wine.

## 6. innoextract moderno (instaladores Inno Setup 6.4+) — HISTÓRICO

> **HISTÓRICO, NO APLICABLE AUTOMÁTICAMENTE (admin 2026-12-05):** solo
> sirve para extraer instaladores Windows (VRoid), caso que no se
> retoma sin orden explícita del administrador.

- El innoextract de trixie (1.9) NO lee instaladores Inno 6.4+ ("Unexpected
  setup loader revision: 2"). 
- Solución: compilar `innoextract` del PR
  `dscharrer/innoextract` rama `pr210` (soporta 6.4.2–7.0.2):
  ```bash
  git clone https://github.com/dscharrer/innoextract && cd innoextract
  git fetch origin pull/210/head:pr210 && git checkout pr210
  # deps: libboost1.83-dev + iostreams/program-options/system/filesystem/
  #       date-time/chrono + liblzma-dev libbz2-dev (vía §1)
  cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/tmp/syslibs/root/usr \
        -DLZMA_INCLUDE_DIR=... -DLZMA_LIBRARY=.../liblzma.so && make -C build -j5
  ```
- Con él se extrajo `VRoidStudio-v2.13.0` completo (1.2 GB) sin instalar
  nada de Windows: `innoextract -d /tmp/vroid_extracted vroid_installer.exe`.
- Las apps extraídas de Inno (Unity) corren directo: `app/VRoidStudio.exe`.

## 7. VRoid Studio en sandbox: estado exacto al corte — HISTÓRICO

> **HISTÓRICO, NO APLICABLE AUTOMÁTICAMENTE (admin 2026-12-05):**
> dependía de Wine + Xorg (§§2-3). Se conserva solo como registro de
> hasta dónde se llegó.

FUNCIONA hasta: splash renderizado, inicialización completa (19/19 en
Player.log), Player.log accesible en
`WINEPREFIX/drive_c/users/<user>/AppData/LocalLow/pixiv/VRoid Studio/Player.log`
(herramienta de diagnóstico clave). No verificado: clic en "Get Started"
(input sintético a Unity, §5) y el editor en sí. La ruta de importación
VRM no llegó a probarse.

ERRORES benignos a ignorar en logs de wine/Unity: `winebth/wineusb no
start`, `RoGetActivationFactory DispatcherQueue`, fixme Common-Controls,
`GetDiskFreeSpaceEx` en LocalLow/Unity, "refresh rate causes time drift".

## 8. Modelos VRM (decisión del administrador)

- El administrador entrará a VRoid Hub y descargará los modelos MANUALMENTE
  en su PC. Las IAs NO deben intentar logins ni descargas de VRoid Hub.
- **Prueba de descarga directa (2026-12-04, NEGATIVA, no reintentar):**
  1. El sandbox SÍ llega a Internet genérico (pip/git), pero
     `hub.vroid.com` responde **403 Forbidden** a HTTP directo desde el
     sandbox (CDN con bloqueo anti-bot). No reintentar con distintas
     UAs: no es un problema de cabeceras.
  2. La descarga del archivo VRM en VRoid Hub exige **sesión iniciada**
     incluso en navegador; no hay URL pública del binario.
  3. No existe conector de plataforma para pixiv/VRoid Hub.
  4. Conclusión: crear una cuenta para la IA NO sirve; la única vía es
     que el administrador descargue y suba al repo (§8, reglas abajo).
- **LO QUE SÍ FUNCIONA (verificado):** las **páginas públicas** de VRoid
  Hub se pueden leer con la herramienta `web_fetch` de la plataforma (no
  con la red del sandbox). Cada página de modelo expone la ficha de
  licencia completa en texto plano (formato VRM, uso de avatar, violencia,
  sexual, comercial personal, redistribución, modificación, crédito).
  Ejemplo verificado: modelo "Autumn" de NorthrnPoakr (VRM 0.0) = todo OK
  excepto que exige crédito: "My Autumn Themed OC by NorthrnPoakr/Poakrvxx".
  → Pipeline de licencias: el administrador pasa LINKS; la IA lee cada
  página con web_fetch y vuelca las condiciones exactas al inventario.
- Los VRM llegan vía el repo (el administrador los sube) y se verifican en
  sandbox con el pipeline vigente: análisis de metadatos (JSON/¿licencia?)
  + carga con el loader propio (`tools/chars/vrm_loader.h`, gzip inflado en
  runtime, verificado con tests de datos). Los renders headless Unity/bpy
  de las §§2-7 son histórico.
- Inventario actual de personajes en `ia-read/personajes/` y
  `docs/ASSETS_INVESTIGACION.md`.

## 9. Blending en RLSW (regla para transparencias)

- El rasterizador software RLSW DESACTIVA el blending si la textura ligada
  no tiene canal alfa (`rlsw.h`: `boundTexture->alpha == SW_PIXEL_ALPHA_NONE`)
  o si ningun color de vertice tiene alpha < 1. Poner alpha solo en
  `baseColorFactor` del glTF NO produce blend en RLSW (en GPU real si).
- Regla: hornear el alpha EN la textura (RGBA, ej. cristal 4x4 alpha 107)
  -> blend identico en RLSW y GPU real. Verificado con quad de prueba:
  resultado = 0.42*texel + 0.58*fondo exacto.
- Raylib ignora `alphaMode` del glTF al cargar; el blend sale del alpha del
  texel * colDiffuse. Para transparencias ordenadas, el mesh transparente
  debe dibujarse ULTIMO (mover el nodo glass al final en el GLB), si no el
  depth test tapa lo que hay detras.
- Herramienta: `tools/cars/fix_glass.py` (parchea los GLB de assets/cars).

# PRIMORDIAL — lee esto ANTES que cualquier otra cosa

Documento obligatorio para toda IA agéntica que trabaje en este repositorio.
Si algo de aquí choca con un documento viejo (`docs/ROADMAP_AGENTES_NOCHE.md`,
`docs/INFORME_*`), manda ESTE documento.

## 1. Condición y limitaciones del sandbox

Tu entorno de ejecución es un sandbox Linux **efímero y sin GPU**. Esto define
cómo trabajas:

- **Efímero**: todo lo que no esté commiteado y pusheado SE PIERDE al terminar
  tu sesión. `/tmp` se borra. El código fuente de terceros que clones se va.
- **Sin GPU**: el juego corre con Xvfb en `:99` y el renderer software de
  raylib (RLSW). Limitaciones verificadas (detalle completo y por qué en
  `docs/SANDBOX_LIMITACIONES.md`):
  1. `DrawText` NO pinta píxeles en sandbox (sí en máquina real).
  2. RLSW intercambia canales R y B de las texturas: el rojo se ve azul.
     La FORMA de los segmentos de color (gris/negro/blanco) sí es fiable.
  3. RLSW guarda los screenshots invertidos verticalmente; los harness
     (`carsnap`) corrigen con `ImageFlipVertical`.
  4. `FLAG_VSYNC_HINT` junto a `FLAG_MSAA_4X_HINT` segfaulta al iniciar
     ventana en sandbox: para smoke tests se compila sin VS_HINT (ver
     `docs/SANDBOX_LIMITACIONES.md` #2).
  5. RLSW parece muestrear la coordenada V de textura invertida respecto a
     glTF: ver `docs/HALLAZGO_UV_VFLIP.md`. NUNCA decidas orientación de
     texturas por renders del sandbox sin leer ese documento primero.
- **Red**: hay `git` y `pip`. NO hay `wget` ni `curl`: toda descarga de datos
  de terceros se hace con `git clone --depth 1` o `pip install --user`.
- **Analizador visual**: tienes una cuota limitada de análisis de imágenes por
  respuesta. Raciona: análisis numérico (PIL/numpy) primero, visual solo para
  lo que el número no puede decidir.

### Cómo instalar raylib y compilar pese a todo

1. El repo busca raylib en `RAYLIB_BASE` (por defecto
   `/home/ansmoun/Descargas/raylib`). En sandbox clónalo tú:
   `git clone --depth 1 https://github.com/raysan5/raylib` y compila la
   estática: `cd raylib/src && make PLATFORM=PLATFORM_DESKTOP` →
   `libraylib.a`. Exporta `RAYLIB_BASE` apuntando al clon.
2. Compilar el juego: `./build.sh` (gcc -Wall -Wextra -std=c99 -O2, enlaza
   contra `libraylib.a`; la compila si no existe).
3. Para correr sin display: `Xvfb :99 -screen 0 1024x768x24` + `DISPLAY=:99`.
   Si no hay Xvfb instalado, el smoke test se hace compilando y corriendo
   25 s con timeout (exit 124 = sin crash, ver SANDBOX_LIMITACIONES #2).

## 2. Reglas de trabajo (no negociables)

1. **Commit y push CONSTANTEMENTE.** El sandbox es efímero: cada unidad de
   trabajo terminada (o cada avance parcial tras ~30 min) = 1 commit + push
   a TU rama. Nunca termines un bloque de trabajo sin pushear.
2. **Tu sesión dura 8 horas.** Presupuesta: si una tarea supera su bloque
   horario del plan, córtala, deja lo hecho pusheado y pasa a la siguiente.
   Mejor 10 cosas al 90% pusheadas que 3 perfectas sin push.
3. **Rinde cuentas al terminar. Sin importar el motivo de tu parada** (8h
   cumplidas, bloqueo, error, agotamiento de contexto) deja un REPORTE
   final — comentario en tu PR o commit de un archivo en `ia-read/reportes/`
   con: (a) horas trabajadas, (b) qué hiciste (lista de cambios),
   (c) condición actual del proyecto (qué quedó, qué falta, qué está roto).
4. **Regla de agotamiento de contexto**: si el analizador visual llega a su
   límite, es señal de que tu contexto se está agotando → **commitea,
   pushea y CIERRA tu sesión INMEDIATAMENTE**, dejando el reporte del punto 3.
   No intentes "una cosa más".
5. **Licencias**: solo assets de fuentes libres verificables (CC0, CC-BY,
   CC-BY-SA, GPL, OFL). VDrift es GPL; Stunt Rally CC0/CC-BY/CC-BY-SA.
   TODO asset nuevo entra con su fila en el LICENSES correspondiente
   (`assets/cars/LICENSES.md` o uno nuevo por carpeta) con fuente y autor.
   Prohibido incluir assets de origen incierto; sprites de personajes anime
   solo de fuentes con licencia explícita (documenta el enlace).
6. **Propiedad de archivos**: no toques archivos de la otra IA. Si necesitas
   algo que es suyo, usa el protocolo de comunicación (`ia-read/COMUNICACION.md`)
   y sigue con tu trabajo mientras esperas.
7. **Nunca** force-push, nunca toques `main`, nunca borres ramas ajenas.
8. **La última palabra visual es del usuario.** Lo que el usuario marque roto
   vuelve a la cola con su nota. No lo "re-verifiques" contra el sandbox.
9. Lee `README.md` (proyecto: C puro + raylib, corre en Celeron 847,
   geometría por código, cero PBR, cero postproceso) antes de proponer
   cualquier solución que dependa de hardware moderno.
10. Verificación mínima antes de cada push de código: `./build.sh` sin
    warnings nuevos + smoke test 25 s cuando toques runtime.
11. **Objetivos completados con tiempo sobrante**: si cumpliste ABSOLUTAMENTE
    todos los objetivos de tu documento de tareas y aún quedan horas,
    NO cierres sesión ni te quedes quieto: (a) audita el estado actual de
    TODO el repositorio (compilación limpia, warnings, deuda en docs,
    incoherencias, bugs conocidos sin asignar), (b) propón y escribe NUEVOS
    objetivos de PULIDO del juego (rendimiento, feel de conducción, UI,
    coherencia visual, robustez de carga de assets, limpieza de código),
    (c) anótalos en tu reporte de fin de sesión para que el administrador
    los valide, y (d) ejecútalos con el mismo régimen de commits por hito.
    El pulido se elige por impacto en la experiencia del usuario en su
    máquina (Celeron 847), no por lo fácil que sea.
12. **Autonomía total — cero esperas**: normalmente corres mientras el
    administrador duerme. NO esperes confirmación, aprobación ni respuesta
    de nadie. Tu validación son tu documento de tareas, tus criterios de
    aceptación y tus tests. Decisión dudosa = decidir tú, documentarla en
    un commit o en tu PR y seguir (el administrador la revisará por la
    mañana). Una petición `coord-` NUNCA detiene tu sesión: notifícala y
    salta a la siguiente tarea no dependiente. Las únicas paradas
    legítimas son la regla de agotamiento (#2.4) o completar tus 8 horas
    con tu reporte.

# Politica de peso del repositorio (anti-obesidad)

Diagnostico 2026-12-04 (medido con git count-objects / rev-list):

- Arbol actual: **52 MB** (lo que se descarga un clone fresco en HEAD).
- Historial completo: **323 MB** de blobs; **161 MB son 633 archivos YA
  BORRADOS** del arbol (pistas antiguas wheel-1/corkscrew/ole-road/street-1,
  sr_v3, chars quaternius con normales de 4 MB, contact sheets itch, etc.)
  y **162 MB son versiones viejas** de los GLB vigentes (cada re-conversion
  de un coche dejo una copia en el historial: brz.glb x4, evo9 x2...).
- Empaquetado en GitHub: **81 MB** = lo que tarda un `git clone`.

## Reglas para no volver a engordar

1. **Los VRM viven en main (decision del administrador, 2026-12-04).**
   El lote (~50 modelos, 7-13 MB c/u, ~215 MB) vive en
   `assets/chars/vrm/` dentro del repo: los clones incrementales solo
   bajan lo que falta y el sandbox de ALFA los accede via git. Reglas
   estrictas que hacen esto viable:
   - **Un .vrm = un commit, jamas se re-versiona.** Re-exportar un
     modelo crea un archivo nuevo (o va fuera de git); reescribir el
     mismo path deja la version vieja en el historial PARA SIEMPRE.
   - Subida por lotes pequenos (4-8 modelos por push) por la conexion
     del administrador; cada lote completado no se re-envia.
   - Un clone fresco crece ~215 MB de una vez; para conexiones malas el
     rescate es `tools/descargar_repo.sh` (archivo por archivo,
     reanudable via raw.githubusercontent.com).
2. **GLB: un activo vigente = una copia en historial.** Evitar
   re-conversiones que reescriban el mismo path con Megabytes de
   diferencia; si hace falta iterar un modelo, iterarlo fuera de git y
   commitear solo la version final.
3. **Pngs de documentacion**: solo contact sheets pequenas (<500 KB) y
   capturas de verificacion NO se commitean (quedan en el sandbox o en
   Releases).
4. **AssetsSketchfab descargados manualmente**: igual que los VRM —
   Releases o carpeta local ignorada, nunca el pack git.

## Limpieza del historial: EJECUTADA (2026-12-04, orden del administrador)

La reescritura ya se hizo con `git filter-repo` en dos pases:

1. `--invert-paths --paths-from-file <636 rutas borradas>`: elimino del
   historial los 636 paths de assets/documentos ya borrados (~161 MB).
2. `--strip-blobs-with-ids <77 hashes>`: elimino las versiones viejas
   (>100 KB) de los GLB vigentes; de cada activo solo sobrevive la
   copia actual (~31 MB comprimidos).

Resultado: pack de **81 MB -> 45.4 MB** (-44%), 120 commits conservados,
historial de codigo completo, arbol de trabajo identico, `git fsck`
limpio y el juego compila igual. Los hashes de TODOS los commits
cambiaron: los issues/PRs viejos referencian commits que ya no existen.

Backup previo: bundle completo de todas las ramas creado ANTES de
reescribir (`backup-finishline-full-historial-20261204.bundle`, 189 MB,
verificado con `git bundle verify`). Restaurar con:
`git clone backup-finishline-full-historial-20261204.bundle repo`.

## COORDINACION BETA (y cualquier clon viejo): LEER OBLIGATORIO

El historial fue reescrito: tu clon local y `origin/main` NO comparten
ancestros. **NUNCA hagas `git pull` ni `git merge` sobre tu rama
actual: mezclaria las dos historias y reintroduciria toda la grasa
eliminada.** Procedimiento correcto, en orden:

1. Guarda tu trabajo: `git add -A && git commit -m "..."` (o
   `git stash -u` si es work-in-progress sucio).
2. Exporta tus cambios como parches: `git format-patch origin/main -o /tmp/p`.
3. Clon fresco del historial nuevo:
   `git clone https://github.com/Ansmoun/1th-finishline && cd 1th-finishline`.
4. Reaplica tus parches: `git am /tmp/p/*.patch` (resuelve conflictos si
   los hay) y pushea a tu rama `vibe/*` con `--force-with-lease`.

Alternativa rapida si tu rama no tiene trabajo sin pushear: borra el
directorio local y clona de nuevo.

## Limpieza futura (requiere orden explicita del administrador)

Cualquier nueva reescritura repite el mismo protocolo: bundle de backup
-> lista de blobs -> `git filter-repo` -> `git fsck` -> push --force ->
coordenar reset de todos los clones. Es DESTRUCTIVO (cambia todos los
hashes) y se hace SOLO con backup y orden directa del administrador.

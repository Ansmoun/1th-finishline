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

1. **Los VRM NO entran al git.** El lote del administrador (~215 MB 7z,
   ~50 modelos) va a GitHub **Releases** (hasta 2 GB por archivo, no
   descargable en clone ni cuenta en el pack) o a itch.io. El repo guarda
   solo: links + fichas de licencia (docs/personajes/vroid_hub/) y un
   script loader que apunta a una carpeta local `assets/chars/vrm/`
   (ignorada por git).
2. **GLB: un activo vigente = una copia en historial.** Evitar
   re-conversiones que reescriban el mismo path con Megabytes de
   diferencia; si hace falta iterar un modelo, iterarlo fuera de git y
   commitear solo la version final.
3. **Pngs de documentacion**: solo contact sheets pequenas (<500 KB) y
   capturas de verificacion NO se commitean (quedan en el sandbox o en
   Releases).
4. **AssetsSketchfab descargados manualmente**: igual que los VRM —
   Releases o carpeta local ignorada, nunca el pack git.

## Limpieza del historial (requiere orden explicita del administrador)

Se puede eliminar el 48% del peso (los blobs borrados y versiones viejas)
reescribiendo el historial con `git filter-repo`. Es DESTRUCTIVO (fuerza
un push --force, cambia todos los hashes, los issues/PRs referencian
commits viejos) y se hace SOLO con backup y orden directa. Si el peso
empieza a molestar de verdad (uploads lentos, clones caros), es el
proximo paso; hoy con 81 MB no es urgente.

# Licencias de las pistas (assets/tracks)

Las pistas provienen de los datos oficiales de TORCS (torcs-data, paquete
`tracks/road/*`), cuya licencia es GPL; el proyecto acepta GPL para poder
usarlas. Recorte 2026-12-04 por orden del administrador: se conservan solo
las dos alpinas (las únicas que el veredicto visual dio por buenas); el
resto de pistas TORCS fue eliminado. Las pistas de TORCS son SOLO banco de
pruebas: el producto final tendrá pistas propias.

## Origen

| Archivo        | Pista TORCS original |
|----------------|----------------------|
| alpine-1.glb   | tracks/road/alpine-1 |
| alpine-2.glb   | tracks/road/alpine-2 |
| aalborg.glb    | tracks/road/aalborg  |
| ole-road-1.glb | tracks/road/ole-road-1 |
| ruudskogen.glb | tracks/road/ruudskogen |
| etrack4.glb    | tracks/road/e-track-4 |

Aalborg y Ole Road-1 añadidas en el hito 6 (orden 2026-12-12) desde el
paquete Debian torcs-data 1.3.7+dfsg-5 (GPL, DFSG): autores de las pistas
TORCS (torcs-data, Eric Espie y colaboradores). Ruudskogen añadida el 2026-12-13
(orden 2026-12-13, punto 2) desde el mismo paquete: misma fuente y licencia. Rutas generadas con
tools/route_extract.py (strips TKMN del .acc). E-Track 4 añadida el 2026-12-13
desde el mismo paquete: misma fuente y licencia (texturas compartidas de
data/textures de torcs-data).

## Conversion

- Mallas .acc -> GLB con `tools/acc2glb.py` de este repositorio: un mesh por
  textura base, clasificado en other (decoracion), rail (vallas/muros con
  colision) y road (asfalto). Texturas PNG embebidas y reescaladas a un maximo
  de 384 px por lado para reducir peso.
- Mascaras `.road`/`.rail`: rangos de indices de malla (other, rail, road en
  orden alfabetico) que el juego usa para altura/asfalto y colision de vallas.
- Punto de salida calculado con `tools/spawn.py` (tramo recto mas largo sobre
  el asfalto, validado caminando +/-30 m en la direccion de salida) y
  miniatura generada con `tools/trackthumb.c`.

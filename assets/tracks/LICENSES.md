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

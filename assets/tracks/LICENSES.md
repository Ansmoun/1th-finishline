# Licencias de las pistas (assets/tracks)

Las 9 pistas provienen de los datos oficiales de TORCS (torcs-data, paquete
`tracks/road/*`), cuya licencia es GPL; el proyecto acepta GPL para poder
usarlas.

## Origen

| Archivo        | Pista TORCS original |
|----------------|----------------------|
| alpine-1.glb   | tracks/road/alpine-1 |
| alpine-2.glb   | tracks/road/alpine-2 |
| street-1.glb   | tracks/road/street-1 |
| eroad.glb      | tracks/road/eroad    |
| aalborg.glb    | tracks/road/aalborg  |
| ole-road-1.glb | tracks/road/ole-road-1 |
| g-track-3.glb  | tracks/road/g-track-3 |
| corkscrew.glb  | tracks/road/corkscrew |
| wheel-1.glb    | tracks/road/wheel-1  |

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

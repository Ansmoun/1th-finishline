# Wings 3D — piezas del ae86 (para el admin)

Este directorio contiene el ae86 en OBJ para abrir y editar en Wings 3D.
Unidades: **metros reales** (el coche mide 4.29 m de largo).

## Archivos

| Archivo    | Qué es                          | Tamaño         |
|------------|---------------------------------|----------------|
| body.obj   | carrocería (todas las chapas)   | 14k verts      |
| interior.obj | salpicadero/asientos/habitáculo | 1.8k verts    |
| glass.obj  | cristales                       | 276 verts      |

## Convención de ejes (igual que Wings: Y arriba)

- **X** = lateral (derecha positiva)
- **Y** = arriba
- **-Z** = frente del coche (el coche mira hacia -Z)

Los 3 OBJ comparten el mismo origen, así que si los abres juntos en una
misma escena encajan como en el juego.

## Flujo de trabajo acordado

1. Tú modelas **piezas nuevas como objetos separados** (no edites las chapas
   del body por ahora): alerón, faldones, lip delantero, parachoques, etc.
2. Exporta cada pieza como su propio `nombre.obj` (File > Export > Wavefront
   .obj) con la MISMA orientación y escala de esta escena (siempre empieza
   tu pieza abriendo uno de estos OBJ como base o marcándote la referencia).
3. Sube el OBJ (o me pasas el archivo) y yo lo convierto a GLB, le doy
   material y lo anclo al coche en el juego vía el sistema de anclajes.

Consejos Wings (lo mínimo para empezar):

- Clic derecho sobre el objeto = menú de operaciones. Las básicas:
  **Move / Scale / Rotate** (con eje elegido), **Bevel** y **Extrude
  Region** para dar volumen, **Loop Cut** (tecla C sobre una arista) para
  dividir.
- Tab cambia entre caras/aristas/vértices (modos de selección).
- Para empezar una pieza: crea un cubo (clic derecho > Cube), súbelo a su
  sitio con Move, y esculpe con Bevel/Extrude.
- No toques las UVs del body.obj todavía (los texels están puestos a mano).

## Por qué piezas y no el coche entero

El coche padre (la carrocería) viene de VDrift y no lo tocamos; las piezas
de tuning son objetos nuevos que se acoplan por anclajes — así el tuning
visual del juego (tuning.c, vinilos, color) sigue funcionando igual.

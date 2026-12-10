# INSTRUCCION AL ADMIN — regenerar los VRM optimizados en tu maquina

Los VRM originales (31-62k tris) SOLO existen en tu maquina: en el sandbox y
en el repo `assets/characters/` esta vacio. Los `assets/characters_opt/*`
actuales fueron generados con un decimador que agrupaba vertices SOLO por
posicion y se quedaba un UV/normal arbitrario por cluster: eso colapsaba las
costuras de cara/pelo/ojos y producia el efecto "plastico derretido" (ojos a
~20 tris, cara fundida). El decimador YA ESTA REESCRITO (claves
posicion+UV+normal: jamas cruza una costura; materiales de cara protegidos).

## Pasos en tu maquina (una vez)

```bash
cd <tu-copia-del-repo>
git pull                      # trae el decimador nuevo

# 1. asegurarte de que los VRM ORIGINALES estan en assets/characters/
ls assets/characters/*.vrm    # deben listar tus modelos originales
#    (si los tienes en otro lado, copialos a assets/characters/)

# 2. regenerar las variantes optimizadas
python3 tools/chars/vrm_optimize.py
#    genera assets/characters_opt/<nombre>__lo16000.vrm y __lo6000.vrm
#    (requiere python3 con numpy y Pillow)

# 3. mirar el log: cada prim de cara debe decir "se queda SIN decimar
#    (preserva costuras)" o decimarse sin quejas; los de cuerpo/pelo se
#    reducen normalmente.

# 4. PROBAR EN EL JUEGO antes de subir: los personajes en el selector,
#    el taller y un dialogo. La cara NO debe verse fundida.

# 5. si el veredicto visual es bueno:
git add assets/characters_opt
git commit -m "Regenerar characters_opt con el decimador nuevo (sin melt)"
git push origin main
```

## Que cambia respecto a los lo16000 actuales

- Las UVs de salida son SIEMPRE UVs exactas de la entrada (nunca promedios):
  0 triangulos cruzan costuras (verificado con GLB sintetico en sandbox).
- Ojos/cejas/boca (materiales Face/Eye/Mayu/Mouth/Hoho/Tang/Lash/Brow/Iris/
  Lip) van protegidos: si su budget no alcanza sin perder rasgos, el prim se
  queda SIN decimar completo. Puede que el total supere los 16000 tris
  declarados: es a proposito, pesado pero bonito gana a ligero pero derretido.
- El tamaño de archivo baja igual por el dedupe/resize de texturas.

## Si aun asi algo se ve mal

Guarda captura y dimelo QUÉ personaje y QUÉ zona (cara/pelo/ropa): el
decimador tiene dos perillas (`FACE_HINTS` y `min_cells` del prim protegido,
en `tools/chars/vrm_optimize.py`) que se pueden ajustar sin reescribir nada.

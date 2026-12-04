# Candidatos de personaje (material de decision)

Generados 2026-12-04 en sandbox desde AvatarSample_A (oficial VRoid, licencia
de uso libre con edicion). NO son verificacion acumulada: son opciones para el
veredicto del administrador; se borran o reemplazan con cada ronda.

- `base_original.png`: personaje tal cual sale de la herramienta (castano,
  chaqueta beige).
- `variante_rubi.png`: recolor de textura multiplicativo (pelo a rubio -> salio
  castano claro por el sombreado horneado; proxima pasada con recolor HSV).
- `variante_rosa.png`: recolor multiplicativo exitoso (pelo rosa, ropa oscura).

Metodo: las texturas del VRM son editables por material (5 texturas por
variante, Pil/numpy sobre los pixels embebidos). Esto mismo es el mecanismo de
personalizacion de color in-game (tint/variantes de textura).

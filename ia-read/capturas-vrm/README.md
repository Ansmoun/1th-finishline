# Capturas de verificacion VRM (megumi 2892192094985798905)

Todas renderizadas en el sandbox con el pipeline de retratos del juego
(camara -Z, RT 1024x1280). Renderer software RLSW.

## Archivos

- megumi_SIN_optimizar_bind.png — VRM ORIGINAL (sin optimizar) en bind
- megumi_SIN_optimizar_idle.png — VRM ORIGINAL con clip idle
- megumi_SIN_optimizar_idle_cara.png — cara 1:1 del original en idle
- megumi_bind.png / megumi_idle.png — variante __hq ACTUAL (geometria
  completa + texturas 1024) mismo encuadre para comparar
- megumi_idle_cara.png — cara 1:1 de la variante __hq
- lamina_original_vs_flipuv_vs_hq.png — 3 paneles en idle:
  IZQ = original | CENTRO = original con UVs invertidas (--flip-uv) |
  DER = variante __hq actual
- megumi_bind_ANTES_camara+Z_espalda.png — referencia historica (antes
  del fix de camara)

## Estado de la causa raiz (confirmada)

Los fixes aplicados y verificados:

1. Camara de retratos: estaba en +Z (espalda), fix a -Z.
2. Indices reescritos como FLOAT por el reempaquetado (raylib los
   rechazaba -> mallas no indexadas -> triangulos basura). Fix: dtype
   preservado. Reempaquetado sin decimar vs original = diff 0.0.
3. Skins identicas colapsadas (raylib solo carga skins[0]).
4. RT de retratos 512x640 -> 1024x1280.
5. La DECIMACION del LOD (pelo 17601->2300 tris) era la deformacion
   residual: sustituida por la variante __hq (geometria completa +
   texturas 1024). Verificacion final: __hq vs ORIGINAL diff 0.0 en
   megumi (pixel-identico, bind y animado); en los otros 16 ids el
   unico residual es el remuestreo de textura (demostrado con control
   a textura completa = diff 0.0, geometria 100% intacta).

## PRUEBA DECISIVA en tu PC (distinguir optimizacion vs mapeado)

El sandbox NO puede reproducir tu GPU, asi que haz este test A/B con el
VRM ORIGINAL que ahora esta en assets/characters/2892192094985798905.vrm:

1. Mueve temporalmente los derivados de megumi fuera de characters_opt:
   `mv assets/characters_opt/2892192094985798905__hq.vrm /tmp/`
   `mv assets/characters_opt/2892192094985798905__lo6000.vrm /tmp/`
   (el juego prefiere la variante _opt si existe; al moverla cargara el
   original).
2. Abre el modo historia y mira a megumi. Luego RESTAURA los archivos.

Interpretacion:

- ORIGINAL se ve MAL en tu GPU (y se ve bien en las capturas de aqui):
  el problema NO es la optimizacion, es el mapeado/carga. Si se ve como
  el panel CENTRO de la lamina (rasgos faciales verticalmente
  invertidos: cejas/ojos/boca al reves) -> convencion V de texturas:
  regenerar con `python3 tools/chars/vrm_optimize.py --in
  assets/characters --out assets/characters_opt --flip-uv`.
- ORIGINAL se ve BIEN y el __hq MAL: mandame una captura de lo que ves,
  porque en el sandbox ambos renders son PIXEL-IDENTICOS (diff 0.0).

Nota historica: las capturas megumi_bind/idle/idle_cara anteriores se
hicieron con __lo16000 decimado; las actuales usan __hq.

# Capturas de verificacion VRM (megumi 2892192094985798905)

Todas renderizadas en el sandbox con el pipeline de retratos del juego
(camara -Z, RT 1024x1280). Renderer software RLSW.

## Archivos

- megumi_SIN_optimizar_bind.png — VRM ORIGINAL (sin optimizar) en bind
- megumi_SIN_optimizar_idle.png — VRM ORIGINAL con clip idle
- megumi_SIN_optimizar_idle_cara.png — cara 1:1 del original en idle
- megumi_bind.png / megumi_idle.png — optimizado ACTUAL (con fix de
  indices) mismo encuadre para comparar
- megumi_idle_cara.png — cara 1:1 del optimizado
- lamina_original_vs_flipuv_vs_optimizado.png — 3 paneles en idle:
  IZQ = original | CENTRO = original con UVs invertidas (--flip-uv) |
  DER = optimizado actual
- megumi_bind_ANTES_camara+Z_espalda.png — referencia historica (antes
  del fix de camara)

## Estado de la causa raiz (confirmada)

Las "texturas rotas" eran el reempaquetado escribiendo INDICES como
FLOAT (componentType 5126, prohibido por glTF): raylib rechazaba los
indices y dibujaba mallas no indexadas = triangulos basura. FIX
aplicado y verificado: el reempaquetado SIN decimar es píxel-idéntico
al original (diff 0.0 sobre 1024x1280). Los 34 characters_opt estan
regenerados con el fix.

## PRUEBA DECISIVA en tu PC (distinguir optimizacion vs mapeado)

El sandbox NO puede reproducir tu GPU, asi que haz este test A/B con el
VRM ORIGINAL que ahora esta en assets/characters/2892192094985798905.vrm:

1. Mueve temporalmente los derivados de megumi fuera de characters_opt:
   `mv assets/characters_opt/2892192094985798905__lo16000.vrm /tmp/`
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
- ORIGINAL se ve BIEN y el optimizado MAL: mandame una captura de lo
  que ves (con el optimizado), porque en el sandbox ambos renders son
  practicamente identicos (solo cambia el nivel de detalle del pelo y
  la ropa por la decimacion).

Nota: el pelo y la ropa del optimizado tienen MENOS triangulos (LOD
16000/6000); una ligera perdida de detalle en el pelo es esperada y no
es el bug.

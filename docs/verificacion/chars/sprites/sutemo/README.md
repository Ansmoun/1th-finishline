# Verificación — sprites paperdoll Sutemo (plan B 2.5D personajes)

Candidato a base de personajes vía **2.5D** (sprites anime estilo novela
visual compuestos por capas, al estilo paperdoll; movimiento/vida por código
como Danganronpa: balanceo sutil, parallax, inclinación por velocidad).

## Fuente y licencia
- Ver `assets/chars/sprites/sutemo/LICENSES`. Autor: **sutemo**.
- Gratis para uso personal y comercial; no revender el sprite solo.
- **NoranekoGames (Aiko) fue DESCARTADA**: su licencia prohíbe uso con IA.
- xiael "Mikhail" (CC-BY, partes individuales) es un segundo candidato
  menos completo: https://xiael.itch.io/free-sprite-mikhail

## Qué se verificó (fuente de verdad: escaneo de píxeles)
1. Descarga itch.io por el flujo csrf → download_url → file/{id} → mirror R2.
2. Extracción de las 161 capas del PSD a PNGs individuales con psd-tools
   (`layer.topil()`; `composite(force=True)` NO basta para capas apagadas —
   renderiza vacío). 0 PNGs vacíos.
3. Composición manual por capas en orden Z del PSD (alpha_composite en
   `layer.offset`). `psd.composite()` ignora cambios de visibilidad —
   por eso el compositor es manual: `tools/chars/sprites/compose_sutemo.py`.
4. 6 combos de demostración (3 femeninos + 3 masculinos) cambiando
   peinado+color+traje+expresión: pares difieren en 322k–486k píxeles
   (la personalización FUNCIONA por código, sin editar arte).
5. Segunda opinión del analizador visual sobre la hoja de contactos:
   compuestos correctos, sin partes desalineadas ni ropa/pelo faltante.

## Archivos
- `hoja_contactos_sutemo.png` — los 6 combos (empezar por aquí).
- `female_*.png`, `male_*.png` — los 6 combos a resolución completa.
- Partes extraídas: `assets/chars/sprites/sutemo/{female,male}/`.

## Preguntas para el veredicto del administrador
1. ¿El estilo de estos sprites encaja con la estética buscada
   ("vibrante entremedio NFSU2/InitialD", anime con vida) mejor que el
   modelo padre 3D CC0 (demasiado realista)?
2. ¿Aceptamos la ruta 2.5D para personajes personalizables
   (pelo/ropa/color/expresión por capas) con estos packs como base?
3. Si es sí: ¿el formato VN (medio cuerpo, de cintura hacia arriba) sirve
   para diálogos/historia, mientras en el mundo 3D los coches y el entorno
   llevan el peso visual? (los sprites son thigh-up, no full-body).

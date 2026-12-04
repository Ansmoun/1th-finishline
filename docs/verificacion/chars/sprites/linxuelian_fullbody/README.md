# Verificación — full-body paperdoll LinXueLian (FBFFFM001 Fullbody Girl 1200px)

Candidato **full-body** para el 2.5D de personajes (pedido del administrador:
tamaño completo, expresiones, outfits). Complemento del pack Sutemo
(medio cuerpo, partes infinitas) para escenas que necesiten cuerpo entero.

## Fuente y licencia (importante)
- Fuente: https://linxuelian.itch.io/customchar-fbfffm001-fullbodyfemale
- Autora: LinXueLian — https://linxuelian.itch.io/
- Gratis, uso comercial permitido pidiendo **link back** a su página.
- **PROHIBIDA LA RE-SUBIDA de los archivos** (NO REUPLOADS). Por eso los
  PNGs NO se vendorizan en este repo: se descargan a mano (o con el flujo
  itch.io documentado) y se mantienen FUERA del control de versiones.
  Los únicos archivos aquí son renders compuestos de verificación.

## Estructura verificada (14 zips, 721 PNGs, 31MB en local)
- Lienzo único 800x1200 por capa: composicion = alpha_composite en (0,0),
  SIN offsets. Orden por numeración de carpetas (00 base -> 11 encima).
- BASE_BODY: 4 tonos de piel (Light/Mocha/Chocolate + variantes blush/darken),
  5 bocas (Blah/Laugh/Smile/Talk/Upturned), cejas por emoción x 4 colores.
- Pelo: 3 sets (YuelanMaiden hairback+bangs, TaiyakinaHair, Adora_Hair)
  x ~14-22 colores cada uno.
- Ojos: Taiyakina (15 colores), Megarin (+ eyeshadow).
- Outfits: ModernaSet (blusa+falda), Gwendy_Dress (75 variantes,
  incluye kimonos), Baeseek (blusa+pantalones lowrise), MaryJaneSlippers,
  ChunkyChoker, hairbows, huadian, sashes.
- Compatibilidad: todo el ecosistema FBFFFM001 es intercambiable.

## Qué se verificó
1. Descarga itch.io (flujo csrf -> download_url -> file/{id} -> mirror R2).
2. 3 composiciones full-body mezclando sets (piel/peinado/ojos/cejas/boca/
   outfit): pares difieren en 184k-186k píxeles. Ver pila:
   `hoja_fullbody_linx.png` (f1 casual moderna, f2 kimono, f3 casual negra).
3. Analizador visual: cuerpos completos pies-cabeza, capas alineadas,
   caras coherentes, sin partes dobles ni faltantes.

## Brechas honestas
- **1 sola pose** (de pie, frente). No hay poses múltiples en este pack.
- **No hay equivalente masculino full-body customizable**: el HMLF001 es
  busto 800px; solo existe "Full-body Farmer Boy 1440px" (farming, único).
- La combinación exacta (full-body + multi-pose + paperdoll por partes +
  dibujado a mano + gratis + comercial) NO aparece en itch.io/OpenGameArt.
  Los packs que sí la ofrecen (studentspub) son generados con IA — sus
  propias descripciones incluyen los prompts — y algunos marcados
  "rating_questionable": riesgo estético y de licencia comunitaria.

## Preguntas para el veredicto del administrador
1. ¿FBFFFM001 sirve como base full-body femenina (historia/menús/eventos)?
2. Dado que no existe multi-pose libre dibujado a mano: ¿aceptamos la
   técnica Danganronpa (1 pose + movimiento por código: balanceo, inclinación,
   parallax, sprites de expresión) como estándar del 2.5D?
3. Para el gap masculino full-body: ¿usar el Farmer Boy como prueba,
   pedir packs a BETA para investigar más, o evaluar los packs IA-gen
   (studentspub) con las reservas dichas?

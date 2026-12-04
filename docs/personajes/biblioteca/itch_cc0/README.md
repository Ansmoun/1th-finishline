# Cosecha itch.io: 88 personajes CC0 verificados por metadatos internos

Fecha: 2026-12-04 (sesión activa ALFA). Mismo método y política que la cosecha
ToxSam: **los .vrm NO se vendorizan en el repo** — solo láminas de muestra,
inventario con licencia y URLs de origen. Los .vrm viven en el sandbox y se
integran solo los elegidos por el administrador.

## Fuentes (2 autores, 6 packs, descarga directa abierta)

| Pack | Cant. | Licencia EN EL ARCHIVO VRM | Autor (metadatos) |
|---|---|---|---|
| Broadside2037 · Pink Hair | 16 | CC0 + comercial Allow + Everyone | Vector Meldrew · Broadside |
| Broadside2037 · Wolf (cascos) | 16 | CC0 + comercial Allow + Everyone | idem |
| Broadside2037 · Cyberpunk (cascos) | 16 | CC0 + comercial Allow + Everyone | idem |
| Broadside2037 · Bunny (orejas/cascos) | 16 | CC0 + comercial Allow + Everyone | idem |
| Broadside2037 · Skull (cascos) | 16 | CC0 + comercial Allow + Everyone | idem |
| sdesharches · Cyber-Fantasy #1 + Dark SciFi #2 (LBG Studios) | 8 | CC0 + comercial Allow + Everyone | LBG Studios |

Verificación: los metadatos `meta` DENTRO de cada archivo .vrm dicen
`licenseName: CC0`, `commercialUssageName: Allow`, `allowedUserName: Everyone`
(88/88, cero excepciones). Dominio público real: uso en el juego, modificación
y redistribución permitidos sin atribución obligatoria (crédito apreciado).
Inventario completo con bytes y URLs: `inventario_itch.json`.

## Qué es cada pack (para decidir su rol en el juego)

- **Pink Hair (16)**: rostros DESCUBIERTOS, estilo VRoid anime coherente,
  streetwear (sudaderas, zapatillas, pantalones anchos). Es el pack clave:
  candidatos directos para el elenco con cara (protagonista, crew, rivales).
  Ver `sheet_pinkhair_16.png` (16 de cuerpo completo, vista 3/4) y
  `pinkhair_muestra_34.png`.
- **Wolf / Cyberpunk / Bunny / Skull (64)**: mismo cuerpo y calidad VRoid,
  pero con CASCO o máscara que cubre la cara (lobo, casco cyberpunk, orejas,
  calavera). NO sirven para el elenco con cara, pero son perfectos para:
  corredores anónimos del mundo abierto, rivales de encounter aleatorio,
  bandas rivales identificables por su casco ( lenguaje visual de banda ).
  Muestras: `wolf_muestra_34.png`, `cyberpunk_muestra_34.png`,
  `bunny_muestra_34.png`, `skull_muestra_34.png`.
- **LBG Studios (8)**: 4 de fantasía (Ronin, Archmage, Valkyrie, Demon:
  menos útiles para nuestra dirección) y 4 DARK SCIFI temáticos (Nyx
  Operator, Orion Striker, Vega Pilot, Zero Assassin: útiles para facciones
  callejeras de estética técnica). Desconocemos si tienen blendshapes
  faciales: verificar antes de usarlos como elenco con expresiones.

## Notas técnicas de esta cosecha

- Descarga vía itch.io directo (widget `/file/{upload_id}` con csrf; para
  sdesharches fue necesario el flujo `generate_download_url` + POST
  `/file/{id}`: documentado porque el rate-limit de itch.io devolvió 429
  varias veces y el método de reintento con backoff fue lo que funcionó).
- Render de muestras en sandbox con bpy 5.0.1 headless (Cycles CPU, 32
  samples). OJO: la vista "a_full_front" de nuestro script muestra la
  ESPALDA del VRM (los VRM miran hacia -Z); la vista correcta de rostro es
  "a_full_34". No es un defecto de los modelos.
- Tamaños: Broadside ~6 MB por .vrm (ligeros, aptos para el juego);
  LBG ~15-60 MB por .vrm (hay que revisar pesos si se integran).

## Totales de la biblioteca tras esta cosecha

- CC0 limpio y verificado: 31 (ToxSam) + 88 (itch.io) = **119 personajes**.
- De los 88 nuevos: 16 con cara visible (elenco potencial) + 68 con casco /
  fantasía (NPCs, bandas, encounters) + 4 dark-scifi temáticos.

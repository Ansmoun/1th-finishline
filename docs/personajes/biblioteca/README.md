# Biblioteca VRM: material de decisión (cosecha ToxSam + cosecha itch.io)

**NUEVO (2026-12-04, sesión activa)**: segunda cosecha desde itch.io con
88 personajes CC0 verificados por metadatos internos (Broadside2037: 5 packs
streetwear/cascos; LBG Studios: 8 VRM). Detalle, muestras renderizadas y
totales: `itch_cc0/README.md`. Total biblioteca CC0 limpia: **119**.

Fecha: 2026-12-04. Origen: registro abierto `ToxSam/open-source-avatars`
(metadatos CC0), que agrega colecciones de avatares VRM con licencia clara y
enlaces directos (Arweave/IPFS). Descarga selectiva desde el sandbox; **los
archivos .vrm NO se vendorizan en el repo** — solo láminas, inventario y
licencias. Los .vrm viven en el sandbox y se integran solo los elegidos.

## Por qué NO es VRoid Hub (plataforma Pixiv)

La API de VRoid Hub exige OAuth con cuenta y registro de desarrollador, y la
inmensa mayoría de sus modelos es view-only: están ofuscados a propósito y sus
autores NO permiten descarga. Existen herramientas que bypasean esa ofuscación,
pero usarlas viola los términos de VRoid Hub y el copyright de los autores:
descartadas. VRoid Hub solo sirve si algún día hay una cuenta y se descargan
modelos cuyo autor permitió explícitamente la descarga (con sus condiciones).
Las colecciones de abajo son el equivalente legítimo: cientos de personajes
únicos, descarga abierta y licencia verificada por archivo.

## Contenido de la cosecha (48 de una selección de 50; 2 sin archivo VRM válido)

Licencias verificadas DENTRO de cada archivo VRM (metadatos del propio
modelo, fuente autoritativa; el label del registro puede mentir y en
algunos casos miente):

| Colección | Cant. | Licencia EN EL ARCHIVO | ¿Usable en el juego? |
|---|---|---|---|
| 100Avatars R1/R2/R3 (Polygonal Mind) | 24 | **CC0 + Everyone + comercial Allow** | **SÍ, limpia** |
| Grifters Squaddies (ToxSam) | 5 | **CC0 + Everyone + comercial Allow** | **SÍ, limpia** |
| ToxSam | 2 | **CC0 + Everyone + comercial Allow** | **SÍ, limpia** |
| VIPE Heroes Genesis | 13 | CC_BY + **ExplicitlyLicensedPerson** | **NO sin permiso escrito** |
| Halloween Rising | 2 | Other + ExplicitlyLicensedPerson | NO |
| Xmas Chibis | 2 | **Redistribution_Prohibited** | NO |

**Corrección importante (2026-12-04):** una versión anterior de este README
decía que VIPE era "CC-BY compatible". Eso era el label del registro y está
mal: los archivos dicen `allowedUserName: ExplicitlyLicensedPerson` — solo
quien tenga licencia explícita del autor (en la práctica, holders del NFT)
puede usarlos como avatar. Hay un issue abierto en el registro cuestionando
exactamente esto y otro usuario llegó a la misma conclusión ("no voy a
arriesgarme"). Usar VIPE en el juego requiere permiso escrito de
Polygonal Mind / VIPE (twitter.com/vipeio // twitter.com/polygonalmind).
Xmas Chibis además prohíbe redistribución; Halloween es igual de restringido.

### Lo que sí queda disponible con licencia limpia (31 de 48)

- 100Avatars R1-R3 (24): estilo stylized diverso, NO anime, low-poly, sin
  expresiones faciales. CC0 puro.
- Grifters (5) y ToxSam (2): CC0 + Everyone confirmado en archivo; hay 812
  Grifters más en el registro.

Estilo: anime 3D streetwear coherente (los renders en `m3_modular/`), rig
estandar compatible con VRM/Mixamo.

## Archivos

- `contact_sheet_1.png`, `contact_sheet_2.png`: los 48 personajes etiquetados
  (nombre + colección + licencia) para el veredicto visual del administrador.
- `vipe_fullbody_sheet.png`: los 13 VIPE de cuerpo completo renderizados en
  sandbox (las miniaturas oficiales solo muestran el rostro; los "marcos tipo
  carta" son el formato PFP de las miniaturas, no parte del modelo 3D).
- `inventario.json`: nombre, colección, licencia, bytes, URL de origen y
  miniatura de cada personaje.

## Notas para la decisión

- VIPE es lo más cercano a la dirección aprobada (anime 3D mid-poly con
  expresiones), pero es CC-BY: exige atribución en los créditos (compatible
  con nuestra política: código GPL 3, assets bajo licencia de su creador).
- 100Avatars: CC0 puro y diseños muy variados, pero estilo NO anime y sin
  blendshapes faciales (sin parpadeo/lip-sync).
- Grifters: CC0 y con rig completo; 812 variantes disponibles si hace falta
  ampliar (mismo cuerpo base repetido).
- Los registros completos quedan documentados: total 4.274 avatares en
  `ToxSam/open-source-avatars` (r1/r2/r3 = 300 CC0, grifters = 812 CC0,
  VIPE = 3000 CC-BY, etc.). Se puede ampliar la cosecha en cualquier momento
  con el mismo método.

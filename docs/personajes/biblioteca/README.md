# Biblioteca VRM: 48 personajes únicos descargados (material de decisión)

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

| Colección | Cant. | Licencia | Estilo | Peso aprox. |
|---|---|---|---|---|
| VIPE Heroes Genesis | 13 | **CC-BY** (atribución) | anime 3D, mid-poly (12.9k verts, 77 huesos) | ~70 MB |
| Grifters Squaddies | 5 | CC0 | streetwear cartoon (variantes de 20 cuerpos; hay 812 en el registro) | ~70 MB |
| 100Avatars R1/R2/R3 (Polygonal Mind) | 25 | CC0 | stylized diverso (criaturas, objetos, personas; low-poly 2.7k verts, SIN expresiones faciales) | ~45 MB |
| Halloween Rising / Xmas Chibis / ToxSam / NeonGlitch | 5 | CC0 | temáticos | ~28 MB |

Total: ~290 MB en sandbox. Verificación: magia glTF en los 48; importación bpy
OK en muestra de 3 familias (malla + esqueleto completos).

## Archivos

- `contact_sheet_1.png`, `contact_sheet_2.png`: los 48 personajes etiquetados
  (nombre + colección + licencia) para el veredicto visual del administrador.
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

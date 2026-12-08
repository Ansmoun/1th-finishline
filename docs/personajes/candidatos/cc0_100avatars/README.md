# Candidatos de personajes — 100Avatars (Polygonal Mind)

Fuente: https://github.com/madjin/100avatars (repositorio público del pack original)
Autor: Polygonal Mind (Daniel Garcia, A.K.A. ToSam) — reto "100 avatares en 100 días" (2018),
riggeados con Mixamo, con visemas. 300 avatares principales + 200 variantes "Voxel".
Licencia: **CC-BY 4.0** (ver `CCLicense.md`; pide atribución y no revender sin modificación mayor).
Peso total del pack: ~1,58 GB (500 VRMs; mediana 2,6 MB).

## Qué hay aquí

- `modelos/` — 12 VRMs de muestra repartidos por todo el catálogo (10 normales + 2 voxel),
  elegidos con peso <= 3 MB para no inflar el repo. Origen exacto de cada uno en
  `manifest_muestra.json` (tamaños verificados byte a byte contra la API de GitHub).
- `previews/` — 49 PNG oficiales del repo de origen (los de la muestra + 42 extra repartidos).
- `hoja_contacto_01..04.png` — cuadrículas 8x2 de los previews para evaluación rápida del admin.
- `README-original.md` / `CCLicense.md` — docs de origen, sin modificar.

## Veredicto visual inicial (IA, 2026-12-06 — pendiente del veredicto del admin)

Estilo low-poly memético/absurdo (objetos y vegetales antropomórficos, personajes simpáticos
de VRChat). **Encaje estético bajo con el objetivo mid-poly anime PS2** (decisión vigente en
DECISIONES.md): no son protagonistas viables para el reparto (P4).

Valor real de esta muestra: **banco de pruebas del pipeline VRM** (backlog P4 #14, P0).
Tener 12 VRMs heterogéneos (1,4–2,9 MB, con rig Mixamo y visemas) permite reproducir y
depurar el bug de renderizado/cuelgues sin depender de los 21 VRM actuales del juego.
Si el admin aprueba, útiles como NPC/secundarios con recolor (ver `../vroid_recolor/`).

## Cómo descargar el resto

Vía Python (urllib/requests; las utilidades de descarga por línea de comandos están
bloqueadas en sandbox — ver docs/TECNICAS.md §1.5):
`https://raw.githubusercontent.com/madjin/100avatars/master/<ruta-del-manifiesto>`, o
`git clone --filter=blob:none --no-checkout` + `git sparse-checkout` de las carpetas elegidas.

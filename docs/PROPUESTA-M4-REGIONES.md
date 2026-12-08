# PROPUESTA M4 — Fraccionamiento de la ruta en regiones como DATOS

**Autor**: BRAVO (IA) · **Estado**: PROPUESTA — pendiente veredicto del admin.
**Fuente de datos**: `build/propuesta_regiones.json` (regenerable con
`python3 tools/mundo_japon/propuesta_regiones.py`; NO toca assets).

## 1. Qué es

Clasificación determinista de los 6618 puntos de `roads.bin` (52.7 km) en tres
regiones — **ciudad / touge / rural** — fusionadas en spans continuos de
≥250 m. Es la base para variar decoración, tráfico, ambiente sonoro y eventos
POR REGIÓN en vez de por heurísticas locales repetidas.

## 2. Criterios (a aprobar)

| Región | Criterio |
|---|---|
| ciudad | dentro del radio del centro de pueblo (meta compilado: Ogo r=820 m, Maebashi r=1600 m) |
| touge | pendiente media local ≥ 4.5 % (ventana ~192 m) **o** cota ≥ base+55 m (base = percentil 12 de cota = 505 m) |
| rural | resto |

## 3. Resultado sobre la ruta actual

| Región | km | % | spans |
|---|---|---|---|
| ciudad | 1.8 | 3.4 % | 2 (s=0–935 y s=51812–52690) |
| touge | 44.5 | 84.5 % | 5 (el principal: s=943–43401) |
| rural | 6.3 | 11.9 % | 4 (s=43409–45016, 45360–48431, 49078–49694, 50237–51236) |

Lectura: el bucle es esencialmente un touge de montaña con un núcleo urbano en
cada extremo y tramos rurales de transición en el tramo final (valle). Los 4
spans rurales cortos (0.3–3.1 km) son degradaciones naturales del criterio de
cota en el valle; si el admin prefiere menos fragmentación, subir
`SPAN_MIN_M` a 400 m los fundiría en 2.

## 4. Qué consumiría las regiones (si se aprueba)

1. **Ya regional por posición** (no necesita este dato): tinte de asfalto
   (RibbonTint: hormigón urbano vs asfalto de montaña), terreno urbano
   (GroundColorH), densidad de edificios/árboles.
2. **Tráfico (M7)**: mezcla y densidad por span (ciudad: más coches lentos;
   touge: casi vacío; rural: medio) — hoy es uniforme.
3. **M11 vida**: gancho `JaponRegionAt(x, z)` para que ALFA seleccione el
   loop de ambiente sonoro (ciudad: murmullo; touge: viento/insectos; rural:
   campos) y la hora.
4. **Eventos J***: colocación de duelos/rivales anclada a spans (p. ej. duelo
   touge arranca en s=943).

## 5. Coste de adoptarlo

Cero en assets: el JSON es dato de build. En `japon.c` serían ~40 líneas
(tabla de spans + búsqueda por s). DECISIÓN REVERSIBLE: si no se aprueba, no
se conecta nada y la herramienta queda como análisis.

## 6. Nota de reparación

El parser de `propuesta_regiones.py` leía 17 bytes por punto (el formato real
son 26: u32 n + u32 version + [4f + 2B + 2f]×n) y producía métricas basura
("ruta -0.0 km"); corregido en esta sesión y validado contra los 6618 puntos
(52.69 km = JaponRoadLength).

# PROPUESTA M4 — Fraccionamiento oficial en regiones como DATOS

**Autor**: BRAVO (IA) · **Estado**: pendiente de aprobación HUMANO
**Dato generado**: `build/propuesta_regiones.json` (regenerable con
`python3 tools/mundo_japon/propuesta_regiones.py`)

## Qué se propone

Convertir el "tipo de zona" en **datos versionados**, no en decisiones
repartidas por el código. Un único artefacto (`regions.bin` o sección
`regions` de `meta.json`) define, por span de ruta `[s0, s1)`:

```json
{ "region": "touge", "s0": 1234.5, "s1": 8901.2,
  "props": {
    "fog": [0.05, 0.06, 0.09], "fog_dist": 900,
    "draw_dist": 1600, "traffic_density": 0.3,
    "furniture": "montana", "ambient": "bosque",
    "encuentros": ["duelo_txr", "rival_wander"],
    "musica": "touge_night" } }
```

Cada sistema (M5/M6 niebla, M7 tráfico, M10/M11 mobiliario, modos J3/J6,
audio ALFA) lee de aquí en vez de hardcodear constantes. Las constantes
actuales (JPN_TOWN/JPN_TOWN2, niebla nocturna, densidad de tráfico) se
vuelven valores por defecto de cada región.

## Clasificación derivada de los datos actuales (46.2 km)

Generada sobre `roads.bin` con la herramienta citada (umbrales editables en
la cabecera del script):

| Región | % ruta | Spans | Criterio propuesto |
|---|---|---|---|
| touge | 82.5 % | 5 | pendiente sostenida ≥ 4.5 % (ventana ~96 m) o cota ≥ base+55 m |
| rural | 13.6 % | 4 | resto |
| ciudad | 3.7 % | 2 | radio 820/1600 m de los centros de pueblo del meta |

La ruta es un loop de montaña: el 82.5 % de touge es fiel a la identidad del
juego. Si el HUMANO quiere más contraste, subir `TOUGE_ALT` (55→90 m)
concentra el touge en las subidas reales y amplia el rural.

## Orden de construcción (lo que pide la tarea)

Al hornear el mundo, el generador construiría por región en este orden
(cada paso produce datos que el siguiente consume; ya es así de facto en
`build_japon.py`, la propuesta es hacerlo explícito y por región):

1. **Terreno** (heightmap + tiles) — común.
2. **Ruta + guardarrail/walls** (roads.bin, wall bits) — común.
3. **Ciudad**: parcelas → edificios → mobiliario urbano (tiendas, marquesinas,
   basura M10/M11) → farolas.
4. **Touge**: muros de contención → parapetos → vegetación (veg.png M9) →
   señales de curva (signs.png) → miradores.
5. **Rural**: arrozales/campos (ground) → vallados (rails.bin) → casetas.
6. **Poste**: niebla/paleta por región (M5/M6), puntos de spawn de tráfico
   (M7) y encuentros (J3/J6) etiquetados con el id de región.

## Preguntas para el veredicto HUMANO

1. ¿Umbrales touge (4.5 % / +55 m) correctos, o más contraste (+90 m)?
2. ¿3 regiones bastan o se añade "costa/río" para la variante futura?
3. ¿Formato: sección `regions` en `meta.json` (simple) o `regions.bin`
   paralelo (carga barata)? Se propone `meta.json` hasta que haya >100 spans.
4. ¿Los encuentros (J3/J6) se etiquetan por región desde el principio?

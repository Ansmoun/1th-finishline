# Investigación: modelo 3D coherente "de la manera que se saca el mapa"

Orden del admin (post-prototipo shophouse): investigar SIN codear ni generar.
Fecha: 2026-12-05. Autor: BRAVO (Coordinador).

## 1. Conclusión corta

**Sí existe la forma, y la base de datos ya está descargada.** El mapa se saca
de Overpass (OSM) + DEM; los edificios reales ya vienen de la misma fuente
(8,679 huellas en `buildings.bin`). Lo que falta no es descargar nada nuevo:
es **enriquecer y clasificar** lo que ya tenemos en caché y usarlo para
generar techos y fachadas coherentes sobre las huellas reales.

## 2. Evidencia medida (caché /workspace/akagi-cache)

### 2.1 Lo que el juego consume hoy

- `buildings.bin`: por edificio guarda SOLO `n` vértices + `base` f32 +
  `h` f32 + polígono 2D (x,z). Ver `src/japon.c:1193-1221`.
- Render actual (`src/japon.c:1618-1623`): extrusión con **tapa plana** de
  color gris uniforme (104,94,88). Cero variación, cero techos.
- Alturas hoy: celdas de ciudad = `building:levels * 3.1` (clamp 1..6
  niveles, default 2) en `build_japon.py:412-418`; pueblos town*.osm =
  `h` fija 6.0 (`build_japon.py:759`).

### 2.2 Lo que YA tenemos descargado y no usamos

**`gunma_buildings.osm` (143 MB, 417,223 huellas de toda la prefectura)**
— Overpass devuelve TODOS los tags de cada way, y este archivo ya tiene:

| tag                | edificios con el tag |
|--------------------|---------------------|
| `height`           | 113,176             |
| `building:levels`  | 20,895              |
| `roof:shape`       | 2,567               |

Distribución de `roof:shape` (prefectura, muestra real de Gunma):

| forma       | n     | % sobre taggeados |
|-------------|-------|-------------------|
| gabled      | 1,607 | 62.8%             |
| hipped      | 747   | 29.2%             |
| round       | 160   | 6.2%              |
| pyramidal   | 28    | 1.1%              |
| flat        | 22    | 0.9%              |
| dome/gambrel| 3     | 0.1%              |

**91.9% de los techos taggeados en Gunma son gabled o hipped** — exactamente
la estética minka/kawara documentada en el brief. Los datos confirman la
dirección artística: no hace falta inventar, hay que seguir los datos.

### 2.3 El cruce por ID ya funciona (verificado)

Las huellas de las celdas de Maebashi (`city_cell_*.json`, 10,553 edificios)
**ya están dentro** de `gunma_buildings.osm` — verificado por join de way-id
(muestra de 8 ids: 8/8 encontrados, con tags extra: `name` en japonés,
`office=government`, `source=Bing`). Un join por id enriquece la ciudad sin
una sola descarga nueva.

En Maebashi centro los tags de altura son escasos (300/10,553 con
`building:levels`, 1 con `height`), PERO la distribución de tipos sirve de
heurística de techo/fachada:

| building=    | n     | lectura            |
|--------------|-------|--------------------|
| yes          | 8,976 | genérico (decidir por tamaño/niveles) |
| house        | 833   | minka gabled       |
| apartments   | 169   | flat/parapeto      |
| roof         | 99    | solo techo (ignorar)|
| detached     | 91    | gabled             |
| industrial   | 67    | techo plano/shed   |
| school       | 54   | plano, 2-3 pisos    |
| retail       | 50    | shophouse shōwa    |
| commercial   | 35    | shophouse/shibuya  |
| hotel        | 23    | medio              |
| bungalow     | 19    | gabled bajo        |
| residential  | 18    | gabled             |

374 edificios tienen `name` en japonés (para letreros futuros).

### 2.4 Huérfano conocido

`town*.osm` (Haruna, 245 ways): 0 tags de altura/forma. El town usa h=6.0
fija. Para Haruna la coherencia saldría de heurística (pueblo de montaña →
minka gabled 1-2 pisos), no de tags.

## 3. Diseño propuesto (pendiente de aprobación, NO implementado)

1. **Clasificador offline** (herramienta nueva en tools/, no toca §5):
   join `city_cell_*.json` ↔ `gunma_buildings.osm` por way-id + heurística
   tipo/tamaño → por edificio: `roof_shape` (gabled/hipped/flat),
   `levels`, ancho de huella → selección de variante.
2. **Extensión de buildings.bin** (formato nuevo, ej. v2 con campo
   `style` u8 al final del registro — el loader actual puede seguir
   leyendo v1 si el archivo conserva el tamaño): gabled/hipped como tapa
   del extrusor en `src/japon.c` reutilizando la lógica de sofitos del
   prototipo `build_shophouses.py`.
3. **Paleta kawara** del brief (gris-azul 0.23/0.27/0.31, crema, madera)
   en vez del gris único actual.
4. Presupuesto: 8,679 edificios × ~40-120 tris extra por techo = 350k-1M
   tris en chunks — dentro de lo que ya maneja el sistema de chunks
   (verificar en fase de implementación).

Riesgos: huellas cóncavas/multipolígonos (el bin actual ya las maneja como
anillo simple); triangulación de tapa a dos aguas sobre anillos de N
vértices (elegir eje de cumbrera por bbox de la huella).

## 4. Skills (repo "agentic-skills")

No existe ningún repo llamado exactamente `agentic-skills`, ni en la cuenta
del admin (verificado `gh repo list Ansmoun`: spes-booting, 1th-finishline,
Musi, open-aurum, lane-*, LaneTK, V.E.I.N, Epifany). Se inspeccionaron los
3 candidatos más probables:

| repo                          | tamaño | veredicto para este problema |
|-------------------------------|--------|------------------------------|
| anthropics/skills             | 19 skills (docx/pdf/pptx/brand…) | Nada de geodata ni 3D. No aplica. |
| sickn33/agentic-awesome-skills| 3,288 skills (índice JSON revisado completo) | 2 ÚTILES como referencia técnica, ver abajo. |
| obra/superpowers              | 15 skills (proceso: TDD, debugging, plans) | Útil como disciplina de trabajo, no para geodata. |

Hallazgos concretos de agentic-awesome-skills:

- **`geospatial-python`** (ShianMike): higiene CRS, `shapely.make_valid`
  para polígonos bowtie, `estimate_utm_crs()` para métricas. Útil como
  checklist para el clasificador: reparar huellas inválidas antes de
  extruir (buffer(0) silenciosamente descarta partes — usar make_valid).
  Nota: propone GeoPandas/Shapely; nuestro pipeline usa stdlib+numpy, la
  idea exportable es `make_valid`/validación topológica, no la librería.
- **`threejs-geometry`**: BufferGeometry custom e instancing — valida el
  enfoque "malla indexada por-material por-prim" que ya usamos en
  obj2glb/build_shophouses; nada nuevo que adoptar.
- Nada de OSM/Overpass/heightmap específico en los 3,288 skills.

Conclusión de skills: **ninguna habilidad external resuelve esto**; la
solución es doméstica (nuestro clasificador + extrusor). geospatial-python
aporta un checklist de validación de huellas que copiaremos como regla.

## 5. Estado

- Investigación entregada al admin. Sin código, sin assets, sin cambios al
  pipeline. Esperando decisión sobre el diseño de §3 antes de implementar.

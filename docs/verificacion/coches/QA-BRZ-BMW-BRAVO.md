# QA dirigido BRZ / BMW (BRAVO, sesion 2026-12-08)

Complemento numerico del checklist E1 (`CHECKLIST-COCHES.md`, criterios de
ALFA: texturas/visible/cristal/interior/ruedas). Aqui se cierran los dos
criterios del FEEDBACK que faltaban (**luces** y **bajo**), se revalida el
fix E2 de Z-fighting de rines y se diagnostica el quirk magenta de sr_xz.

Coches: `brz.glb` (Subaru BRZ Varis, idx 1), `sr_xz.glb` (BMW M3 GT2, idx 2),
`sr_lk4.glb` (BMW X3, idx 6). Herramientas: `tools/cars/rim_zprobe.c`,
`tools/cars/coche_audit.c`, parser GLB propio (numpy).

## 1. Luces — procedurales del motor (por diseño, no defecto del GLB)

Ninguno de los 3 GLB trae materiales de luces (parser GLB: `luces=[]`,
`emisivos=[]`). No es defecto: las luces son **procedurales**
(`ModelDrawCarLights`, model.c:593-640, hito C5): faros/cubos emisivos
posicionados con `slot->tuning.bmin/bmax` de la bbox real del coche y
`dimsValid` (car_audit: brz dim=4.47 m, sr_xz dim=4.75 m). Estados: freno
rojo (255,36,26), marcha atras blanca, faros (255,244,200), halo B4 de
noche con freno/reversa. Todos los coches con `dimsValid` las reciben.

## 2. Bajo — cierre geometrico verificado

Caras con normal.y < -0.7 en la banda inferior del bbox (8% de la altura):
- brz:   **226** caras de cierre (mesh 0 del cuerpo)
- sr_xz: **95** caras de cierre (mesh 3)
- sr_lk4: **644** caras de cierre (mesh 2)

Ninguno de los 3 es una concha abierta por debajo.

## 3. E2 Z-fighting de rines (FEEDBACK E2, BMW) — revalidado

`rim_zprobe` (0 caras axiales coplanares con el rin procedural tras
`TuningCycleWheels` + bake, umbral |normal|>0.85 con centroide en el
neumatico):
- sr_xz (M3 GT2): antes=**3080** -> despues=**0** OK
- sr_lk4 (X3):    antes=**3072** -> despues=**0** OK
- Flota completa: 16/16 coches con 0 caras coplanares (`ZFIX OK`).
- `wheeltest`: 16/16 OK, ciclo de sets envuelto a 0 exacto.

## 4. Quirk magenta de sr_xz (94 px) — diagnosticado, no es defecto de asset

Reproduccion con `coche_audit 2`: px magenta (simetrico al swap R/B de
RLSW) front=190, rear=92. Analisis numpy de la vista frontal:
- Colores dominantes del speckle: (255,0,253) x94, (0,0,255) x12 (rojo
  intercambiado por RLSW = calipers rojos).
- Distancia al vecino mas cercano: **mediana 1.0 px**, p90 2.0 px, max
  12.8 px; solo 7/190 puntos con NN>4; densidad en su bbox 0.004.
- Patron: pixeles aislados/incrustados en colores del coche (76,76,76...),
  sin blobs contiguos. Una region de textura faltante seria una mancha
  contigua; esto es speckle del sampler bilineal de RLSW en costuras de
  textura de rueda/caliper (quirk ya documentado por ALFA como "RLSW 15.1").

Conclusion: sin accion sobre el asset ni sobre model.c (territorio
compartido de render); quirk cosmico del rasterizador software, <0.05% del
silhouette del coche.

## 5. Resumen BRZ/BMW

| coche | cristal | interior | ruedas | luces | bajo | rines sin Z-fight |
|-------|---------|----------|--------|-------|------|-------------------|
| brz   | SX_glass BLEND | int parametrico (E1 ALFA) | 4 (mask 8) | procedural dimsValid | 226 caras | n/a (sin rin previo: 5744->0) |
| sr_xz | XZ_glass BLEND | int=1 (AUD, trisInt=6691) | 8 | procedural dimsValid | 95 caras | 3080->0 |
| sr_lk4 | LK4_glass BLEND | int parametrico (E1 ALFA) | 8 | procedural dimsValid | 644 caras | 3072->0 |

QA BRZ/BMW: CUMPLE los 7 criterios (5 del checklist E1 + luces + bajo).

## 6. Extension a la flota completa (16 coches) — bajo + cristal + luces

Parser GLB (numpy) sobre los 16 GLB de assets/cars: caras de cierre del
bajo (normal.y < -0.7 en la banda inferior del 8 % de altura del bbox),
materiales BLEND (cristal) y materiales de luz/emisivos del GLB.

| coche | bajo (caras) | cristal BLEND | luces GLB | luces motor |
|-------|--------------|---------------|-----------|-------------|
| brz | 226 | 1 | - | procedural |
| evo9 | 52 | 1 | - | procedural |
| sr_360 | 778 | 1 | - | procedural |
| sr_3S | 97 | 1 | UPG06000_details(+mir) | procedural + mats |
| sr_CT | 490 | 1 | - | procedural |
| sr_FM | 76 | 1 | Taillight, Headlight | procedural + mats |
| sr_N1 | 76 | 1 | *_light x2 | procedural + mats |
| sr_S1 | 54 | 1 | *_light x2 | procedural + mats |
| sr_TC6 | 356 | 1 | - | procedural |
| sr_fn | 533 | 1 | - | procedural |
| sr_hi | 577 | 1 | - | procedural |
| sr_lk4 | 644 | 1 | - | procedural |
| sr_s8 | 344 | 1 | S8_rear_lights | procedural + mats |
| sr_sz | 215 | 1 | - | procedural |
| sr_xz | 95 | 1 | - | procedural |
| sr_y7 | 892 | 1 | - | procedural |

Resultado: **16/16 con bajo cerrado y cristal BLEND**; los 5 GLB con
materiales de luz propios se suman (no sustituyen) a las luces
procedurales del motor. Flujo minimo de flota: 52 caras (evo9).

## 7. Extension a la flota: ruedas + interior (16 coches)

Parser GLB numpy sobre nodos con nombre de rueda (wheel|tire|brake, mismo
clasificador que `ModelRegion`, model.c:44-57). Cuadrantes por signo de la
traslacion (X = lado, Z = eje; forward = -Z).

| coche | nodos rueda (FR/FL/RR/RL) | balance L/R | minY ruedas* | interior |
|-------|---------------------------|-------------|--------------|----------|
| brz   | 1/1/1/1  | OK | -0.73 | SX_interior (malla) |
| evo9  | 1/1/1/1  | OK | -0.71 | ES_interior (malla) |
| sr_360| 1/1/1/1  | OK | -0.74 | 360_interior (malla) |
| sr_3S | 3/3/3/3  | OK | -0.83 | 3S_interior (malla) |
| sr_CT | 1/1/1/1  | OK | -0.83 | CT_interior (malla) |
| sr_FM | 3/3/3/3  | OK | -0.82 | FM_interior (malla) |
| sr_N1 | 5/5/5/5  | OK | -0.83 | sin malla -> parametrico E1 |
| sr_S1 | 3/3/3/3 (+1 UPG15000_tire centrada) | OK | -0.93 | sin malla -> parametrico E1 |
| sr_TC6| 2/2/2/2  | OK | -0.83 | TC6_interior (malla) |
| sr_fn | 1/1/1/1  | OK | -0.80 | FN_interior (malla) |
| sr_hi | 1/1/1/1  | OK | -0.73 | HI_interior (malla) |
| sr_lk4| 1/1/1/1  | OK | -1.02 | LK4_interior (malla) |
| sr_s8 | 1/1/1/1  | OK | -0.93 | sin malla -> parametrico E1 |
| sr_sz | 1/1/1/1  | OK | -0.74 | SZ_interior (malla) |
| sr_xz | 1/1/1/1  | OK | -0.93 | XZ_interior (malla) |
| sr_y7 | 1/1/1/1  | OK | -0.96 | Y7_interior (malla) |

*minY del bbox local de las mallas de rueda: informativo, NO es la altura
de rodadura renderizada — el motor excluye las mallas de rueda del draw del
modelo (wheelMask) y las redibuja el sistema de tuning con ZFIX (wheeltest
16/16, rim_zprobe 0 coplanares).

- **Ruedas 16/16**: los 4 cuadrantes presentes en toda la flota y balance
  L/R exacto (los multiples nodos por cuadrante son sub-mallas: discos,
  calipers; siempre en numero par y simetrico, p. ej. sr_N1 5/5/5/5).
- **Interior 16/16**: 13 con malla nombrada (`*_interior`); sr_N1, sr_S1 y
  sr_s8 sin malla quedan cubiertos por el interior parametrico E1
  (`InteriorDrawMissing`, model.c:559, dibujado ANTES de las mallas para
  que el cristal BLEND blendea encima).

Tabla combinada (criterios checklist E1): la flota completa CUMPLE
cristal + interior + ruedas + luces + bajo + rines sin Z-fight.

### 7.1 Conciliacion con la auditoria de ALFA (§14/§15 de su ENTREGA)

ALFA listaba 9 coches "sin meshes de interior". Verificado con el criterio
EXACTO del motor (`RegionOfName`, model.c:44-57, sobre nombres de MATERIAL
del GLB, que es lo que alimenta `slot->meshRegion` y `InteriorFalta`):
solo **sr_N1, sr_S1 y sr_s8** carecen de material de interior
(22/22/7 materiales, ninguno con interior|seat|dash|cabin). Los otros 6
de la lista de ALFA (evo9, sr_sz, sr_fn, sr_lk4, sr_y7, sr_3S) SI traen
material `*_interior` (ES/SZ/FN/LK4/Y7/3S_interior) y su malla se clasifica
MODEL_REGION_INTERIOR -> el interior parametrico NO se dibuja para ellos
(`InteriorFalta` devuelve false): sin riesgo de doble interior. Las notas
"interior parametrico" del CHECKLIST-COCHES.md son etiquetas amplias; el
comportamiento real del motor queda documentado aqui.

# Licencias — assets/characters (21 VRM integrados)

**Estado 2026-12-06 (auditoria Q5 de ALFA): NINGUNO de los 21 archivos tiene
cadena de licencia verificada por ID.** Los nombres de archivo no corresponden
a ninguna ficha de `docs/personajes/vroid_hub/CREDITS.md` ni de
`DESCARGAS_ADMIN.md`, y los metadatos de licencia DENTRO de cada `.vrm`
(`meta.title/author/licenseName` de VRM 0.x) estan VACIOS en los 21.

La vinculo posible es indirecta: archivo -> titulo (tabla de
`docs/personajes/INVENTARIO_21.md`) -> ficha probable en CREDITS.md
(por parecido de titulo, no por ID). Es evidencia debil: dos archivos
pueden compartir titulo y ningun ID confirma el par.

| Archivo | Titulo (INVENTARIO_21) | Ficha probable (CREDITS.md) | Estado |
|---|---|---|---|
| `1017081504982463872.vrm` | Sierra | [Verdania] Sierra — NorthrnPoakr (3131697684733966571 / 8774796881440784545) | PROBABLE (titulo) |
| `1483167862239011394.vrm` | Kaori | Kaori — Shito (3733502519993352861 / 1716621993235778304) | PROBABLE (titulo) |
| `1620000625477528222.vrm` | Unnamed Character 6 | [Free] Character 6 + VRoid File — Dahlia (798195718463045479 / 7894967545845315150) | PROBABLE (titulo) |
| `1671762933147905481.vrm` | Tsukimoto Rei | Tsukimoto Rei — Opinion (3270538534582288144 / 8063777421820753636) | PROBABLE (titulo) |
| `1747537329115334711.vrm` | ALLMIND(v0) | AC6 allmind — rookie_arai (487406472149645120 / 5115329378792819588) | PROBABLE (titulo) |
| `178299437743975939.vrm` | Ellis O'Donnelly (Pre-Crash ver.) | Ellis - Casual Outfit — NorthrnPoakr (831595651939671131 / 8938357540340353688) | PROBABLE (titulo) |
| `2531419525577818593.vrm` | Yellow | Male Free Model "Yellow" — hannahciel25 (6436254208389465461 / 5132147205133357638) | PROBABLE (titulo) |
| `2892192094985798905.vrm` | Ellis O'Donnelly | Ellis - Casual Outfit — NorthrnPoakr (831595651939671131 / 8938357540340353688) | PROBABLE (titulo) |
| `2907990081993398625.vrm` | Rarr Ura | Rarr Ura 宇良らう — kana~ (3838146387025171815 / 1246730547794099729) | PROBABLE (titulo) |
| `3490374042844579208.vrm` | withlegs | snake "withlegs" — Opinion (7235271668860027973 / 5160669255189954378) | PROBABLE (titulo) |
| `3899746757365845562.vrm` | ghostly | prollyunfinished "ghostly" — Opinion (2082629728413220874 / 8455097279330592161) | PROBABLE (titulo) |
| `5839060371486938166.vrm` | Male Free Model | Male Free Model "Red"/"Orange" — hannahciel25 (6436254208389465461 / ?) | PROBABLE (titulo, ambiguo: 2 candidatos) |
| `6346838305366110180.vrm` | siesta | siesta "siesta" — GHILOUFI (5682435597998370480 / 8500889332032308695) | PROBABLE (titulo) |
| `6419875341821205278.vrm` | Amy Kou (Classic) | Amy Kou (Pre-War, Classic) — NorthrnPoakr (5425522981360425457 / 1713446118007513080) | PROBABLE (titulo) |
| `6526036773750884460.vrm` | Zane | [Verdania] Zane — NorthrnPoakr (3131697684733966571 / 4754822078010021611) | PROBABLE (titulo) |
| `7519101516443427808.vrm` | Serika10th | 地雷系Serika ([chaos;child] 尾上世莉架10th) — Trialcohol (9042106815876916386 / 3548288202362406156) | PROBABLE (titulo); OBLIGACION del autor: conservar su nombre al modificar (TriA X: @bambusetorum) |
| `8292392264913500438.vrm` | 1323 | 231311 — Robin_27 (825915650835212917 / 9088700415486476473) | PROBABLE (titulo, debil) |
| `8385614449951240169.vrm` | bovine | bovine "free to use1" — Opinion (70609926292446606 / 2665058334580346770) | PROBABLE (titulo) |
| `8861982719771861728.vrm` | Male Free Model | Male Free Model "Red"/"Orange" — hannahciel25 (6436254208389465461 / ?) | PROBABLE (titulo, ambiguo: 2 candidatos) |
| `3930719021866106395.vrm` | Alan | — sin candidato en CREDITS.md | **SIN CADENA** |
| `7844655845838998885.vrm` | (sin metadatos) | — sin candidato | **SIN CADENA (riesgo alto)** |

Obligaciones si se confirma el parecido (de CREDITS.md):

- hannahciel25 (Male Free Model x3): pedir credito en la descripcion.
- Trialcohol (Serika): conservar el nombre del autor al modificar el modelo.

## Accion requerida antes del release (Q5 / P4)

1. **Preferir la biblioteca CC0** (`docs/personajes/biblioteca/`, 119 modelos
   con licencia verificada DENTRO de cada archivo, rondas ToxSam + itch.io)
   para el elenco final: licencia limpia por construccion y sin cadena rota.
2. Si se mantiene un VRM de los 21, re-vincular su descarga con el historial
   del admin (ficha exacta) y dejar el par archivo<->ficha por ID en esta
   tabla; regenerar el archivo conservando `meta.author/licenseName`.
3. `3930719021866106395.vrm` (Alan) y `7844655845838998885.vrm` (sin
   metadatos): sin origen identificable — excluirlos del elenco salvo que el
   admin documente su descarga.

Auditoria automatizada: `python3 tools/licencias_audit.py`

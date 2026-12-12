# Licencias — rines de tuning GLB (hito 2)

5 sets de rueda completa (neumático + rin + pinza de freno) extraídos del pack
**Car Wheels Pack – 10 Unique Rim Designs** de DevPoly3D (Sketchfab), uno por
celda de la grilla 5x2 del original. Extraccion a coordenadas de pieza con el
pipeline propio de la sesion (join por celda, pivote en el centro del eje,
eje del axle = X, plano Y-Z, ancho normalizado 0.6 m).

| Archivo              | Celda    | Autor     | Licencia  | Origen                                                    |
|----------------------|----------|-----------|-----------|-----------------------------------------------------------|
| rin-devpoly-a.glb    | 1,1      | DevPoly3D | CC-BY 4.0 | sketchfab.com/3d-models/286627b6ee2a4c09ad3e008713f2daa6  |
| rin-devpoly-b.glb    | 2,1      | DevPoly3D | CC-BY 4.0 | sketchfab.com/3d-models/286627b6ee2a4c09ad3e008713f2daa6  |
| rin-devpoly-c.glb    | 3,2      | DevPoly3D | CC-BY 4.0 | sketchfab.com/3d-models/286627b6ee2a4c09ad3e008713f2daa6  |
| rin-devpoly-d.glb    | 4,1      | DevPoly3D | CC-BY 4.0 | sketchfab.com/3d-models/286627b6ee2a4c09ad3e008713f2daa6  |
| rin-devpoly-e.glb    | 5,2      | DevPoly3D | CC-BY 4.0 | sketchfab.com/3d-models/286627b6ee2a4c09ad3e008713f2daa6  |

- Descarga: 2026-12-12 via API de Sketchfab con token del admin (sesion BRAVO).
- 634-1380 tris por set, 5 materiales (Rubber/Rims/DarkRims/BreakPlate/Break).
- Montaje: tuning.c los expone como sets `TUNING_WHEELSET_COUNT +
  ModelRimStyleCount() + 1 .. +TUNING_RIMGLB_COUNT`.

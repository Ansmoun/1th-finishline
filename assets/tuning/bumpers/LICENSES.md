# Licencias — bumpers/parachoques GLB (BRAVO 2026-12-12 tarde)

Piezas en coordenadas de pieza: origen = punto de montaje, centro x=0,
base z=0, profundidad (Y) centrada. Arriba = +Z en Blender (glTF +Y al
exportar). Material unico plano blanco pintable por el tinte del motor.
El anclaje por bbox de cada coche es tarea de tuning.c (interface en
include/, propuesta en la ENTREGA); el signo de Y (frente/cola) lo
confirma la lamina cruda y el admin.

| Archivo                       | Pieza                                          | Autor        | Licencia  | Origen                                                    |
|-------------------------------|------------------------------------------------|--------------|-----------|-----------------------------------------------------------|
| bumper-s14-supermade.glb      | "Silvia S14 Supermade front bumper"            | yan555_      | CC-BY 4.0 | sketchfab.com/3d-models/25b6332ec4444f4fbda02807a5b07b74  |
| bumper-evo6-a.glb             | "Body kit car Mitsubishi Lancer VI Bumper"     | Oppenheimer  | CC-BY 4.0 | sketchfab.com/3d-models/89b4c0ed6de849228faba8641cc36d5a  |
| bumper-evo6-b.glb             | "Body kit car Mitsubishi Lancer VI Bumper"     | Oppenheimer  | CC-BY 4.0 | sketchfab.com/3d-models/89b4c0ed6de849228faba8641cc36d5a  |
| bumper-evo6-c.glb             | "Body kit car Mitsubishi Lancer VI Bumper"     | Oppenheimer  | CC-BY 4.0 | sketchfab.com/3d-models/89b4c0ed6de849228faba8641cc36d5a  |
| bumper-rear-universal.glb     | "Rear bumper of the electric car Dubina Evo"   | anton.dubina | CC-BY 4.0 | sketchfab.com/3d-models/80e335ec581243688dc27faceb5a01a6  |
| rear-kit-universal.glb        | "2014-15 Toyota Innova G/V Luxury 2.0 Rear Kit" | iwak.rebus  | CC-BY 4.0 | sketchfab.com/3d-models/db9ede68aaec4b2a90f065aa1acffd5f  |
| bumper-front-frear.glb        | "Front And Rear Bumper 3d" (mitad frontal)      | rice129     | CC-BY 4.0 | sketchfab.com/3d-models/a846c978fad34ab3944acbde93dadaec  |
| bumper-rear-frear.glb         | "Front And Rear Bumper 3d" (mitad trasera)      | rice129     | CC-BY 4.0 | sketchfab.com/3d-models/a846c978fad34ab3944acbde93dadaec  |

- Escalas: S14 x1.56 (1.69 m de ancho), Evo VI x0.20 (1.77 m), Dubina x0.83
  (1.75 m), Innova x0.04 (1.89 m), frear x0.1323 (1.70 m).
- El S14 venia a 50000 tris -> decimado 0.30 (15000 tris, presupuesto
  Celeron 847). Resto sin decimar (392-13755 tris).
- Ingesta: tools/cars/split_bumpers.py. Lamina: ia-read/laminas-tuning-2026-12-12/.

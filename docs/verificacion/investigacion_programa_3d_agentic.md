# Investigación: mejor programa para crear 3D con una IA agéntica

Orden del admin: buscar ANTES de instalar nada (Blender instalable vía
pip, pero en pausa). Fecha: 2026-12-05. Autor: BRAVO.

## Fuente principal de evidencia

[zhuyansen/awesome-3d-skills](https://github.com/zhuyansen/awesome-3d-skills)
(índice ya citado en docs/TECNICAS.md): 218 repos calificados, y lo
importante — **25 herramientas probadas de punta a punta el 2026-11-08
con el MISMO brief** (mostrador de panadería con letrero "Morning Loaf",
luz cálida, 1600x1200), cada una en sandbox Linux desechable con
Blender 3.4 + OpenSCAD + Chromium headless, conducidas por Claude Code.
Verificación objetiva: OCR del letrero, conteo de croissants en el
archivo de escena, juez visual.

## Resultados clave de la prueba

| puesto | herramienta | resultado | tiempo | deja |
|---|---|---|---|---|
| 1 | threejs-skills | 5/5 | 2.2 min | index.html |
| 2 | webgpu-claude-skill | 5/5 | 4.0 min | index.html |
| 4 | **mcp-for-blender** (37.2k★) | 5/5 | 6.1 min | scene.blend |
| 5 | OpenSCAD-MCP-Server | 5/5 | 6.3 min | STL |
| 10 | threejs-game-skills | 5/5 | 10.5 min | **scene.glb** |
| 12 | blender-kiln | 5/5 | 18.2 min | scene.blend + py |
| — | **SIN herramienta** (Blender Python a mano) | todo correcto | 12.3 min | scene.blend |

**Conclusión del propio índice**: no necesitas herramienta 3D para una
escena de este tamaño; las herramientas aceleran (17 de 20 terminaron
antes) pero no mejoran la corrección (20 de 20 acertaron). Se elige por
el ARCHIVO que deja: .blend editable, página web, STL o .glb.

Fracasos: meshgen (LLM dentro de Blender: minutos por paso en CPU, DNF),
anyscene (necesita clave fal.ai de pago), blender-plugin (créditos
Scenario de pago), text-to-3D tipo TRELLIS (GPU).

## Evaluación para NUESTRO caso (1th-finishline)

Necesidades concretas: GLB estáticos (formato del juego), CON texturas
(crítica del admin), detalles de techo kawara, sin GPU (sandbox sin GL,
renderer por software), sin depender de un cliente MCP externo (yo
soy el agente; escribo scripts directamente).

| opción | GLB+texturas | headless sin GPU | veredicto |
|---|---|---|---|
| **Blender headless / bpy (pip)** | SÍ: glTF export + bake de materiales procedurales a PNG | SÍ (modo `-b`; Cycles CPU para bake) | **RECOMENDADA** |
| threejs-game-skills | deja .glb | necesita Chromium+WebGL por software (frágil aquí) | 2ª opción |
| OpenSCAD / build123d / FreeCAD | STL/STEP, previews planos sin texturas | SÍ | descartada (CAD) |
| mcp-for-blender | sí | requiere cliente MCP + Blender vivo | no aplicable (yo ya soy el agente; bpy directo = menos capas) |
| Unity/Godot/Unreal MCP | irrelevante | requieren sus editores | descartada |
| text-to-3D (TRELLIS, meshgen) | — | GPU/LLM en CPU = DNF | descartada |

## Recomendación

**Blender, manejado por mí escribiendo scripts bpy, sin MCP.** Razones:

1. Es el único que resuelve las TRES críticas del prototipo a la vez:
   texturas (materiales procedurales + UV + bake Cycles CPU → PNG
   embebido en GLB), techos (modifiers: array de tejas, solidify para
   grosor real de kawara, bevel) y anti-genérico (subdiv/bevel/displace
   y variación por casa).
2. glTF/GLB es exportación de primera clase = formato exacto del juego.
3. Sin GPU: `blender -b` o `pip install bpy` (wheel oficial; el sandbox
   tiene Python 3.12, compatible). Cycles CPU basta para bake.
4. Ya tenemos skills vendorizadas del ecosistema (docs/ai-skills/
   blender-agent-skills: staged-scene-construction con checkpoints
   .blend + concept-target-visual-gate) y ALFA ya demostró el flujo
   (personaje v1: 32 mallas, 35k tris, export GLB verificado).
5. GPL (el juego es GPL; compatible).
6. El índice lista además bancos de skills de Blender maduros que se
   pueden vendorizar después si hace falta: arjun988/blender-skills
   (5.9k★, 94 skills: blockout→UV→PBR→bake→export a motor) y
   EL4CTEO/blender-skills (4.8k★, workflows 5.3 con UV/PBR/bake).

**Plan propuesto (si apruebas):** instalar bpy vía pip, driver las
minkas con scripts bpy por etapas con checkpoint .blend (metodología
de la skill vendorizada), UV + bake de texturas (kawara, yeso, madera),
export GLB, verificación por re-importación con propsnap, capturas al
repo SIN GLB (regla nueva) hasta tu aprobación.

## Nota de licensing

Blender = GPL; el GLB exportado por mí con scripts propios es contenido
nuestro (como las texturas procedurales). Sin assets de terceros en
esta ruta, LICENSES.md no cambia salvo que vendoricemos skills (MIT la
mayoría; atribuir como hicimos con blender-agent-skills).

> **HISTORICO (sesion 2026-12-06)**: propuestas de ALFA aun no ejecutadas;
> verificar vigencia antes de actuar. El tema del minimapa U13 ya esta
> normalizado en `docs/CONTRATO-UI.md` (secciones 3-4).

# NOTAS PARA BRAVO — hallazgos de ALFA que tocan archivos de BRAVO

Recopilatorio de la sesión 2026-12-06 (vibe/alfa). Nada de esto fue tocado por
ALFA por respeto al reparto; queda como propuesta/aviso.

1. **Minimapa de Japón sin escalar (U13)**: `JaponDebugMinimapDraw` (japon.c)
   dibuja el mapa a 220 px fijos y los marcadores de hud.c siguen esa
   geometría fija. A 640x360 ocupa 1/3 de la pantalla y a 2560x1440 queda
   minúsculo. Propuesta: escalar por `UIHudS()` dentro de japon.c y avisar a
   ALFA para ajustar los marcadores (hud.c ya usa `220` fijo en 3 sitios).

2. **Opción "Calidad de decorado" (U11) sin consumidor**: ALFA añadió
   `SaveGetOptionInt("decorq", 2)` (BAJA/MEDIA/ALTA, por defecto ALTA).
   Consumo previsto: reducir densidad/ distancia de decorado en BAJA/MEDIA
   (presupuesto Celeron 847, Q1). Parche propuesto en `docs/PROPUESTA-P2-TOON.md` §4.

3. **Toon/cel-shading (P2)**: la fase F2 (posterización de luz en decorado)
   requiere tocar decor.c/track_model.c; la F3 (contorno Sobel, solo builds
   GL) requiere RenderTexture en main.c (que sí es de ALFA). Mocks y métricas
   en `docs/PROPUESTA-P2-TOON.md` (contorno ≈ 10% de píxeles de pantalla).

4. **Ghost del récord (J1/C3) bloqueado**: los datos del récord ya se guardan
   (`SaveGetRecord`), pero reproducir el ghost necesita muestrear la ruta en
   car.c/model*.c. Sin eso, el modo CONTRARRELOJ compite solo contra el reloj.

5. **rival_snap**: verificación útil de duelo; si se toca el HUD de carrera,
   `tools/uisnap_hud.c` (ALFA) renderiza el stack completo y es la referencia
   de solapes.

6. **Luces emisivas del coche (C5) y efectos (C6)**: sin cambios; el HUD ya
   reserva zona inferior-derecha (speedo) e inferior-izquierda (nitro) — si
   añaden partículas abajo, respetar esas zonas.

7. **"Distancia de dibujo" (U11) solo afecta a Japon**: `ApplyDrawDistance()`
   llama a `JaponSetDrawDistance()`; en las pistas modelo y en el Mundo no
   tiene consumidor. Si BRAVO tiene culling/streaming en esas pistas (Q1),
   enchufarlo al mismo ajuste.

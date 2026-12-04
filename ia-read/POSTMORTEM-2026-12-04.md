# POSTMORTEM 2026-12-04 — violación del contrato de parada

Este documento existe para que lo que pasó aquí **nunca** vuelva a ocurrir,
bajo ninguna circunstancia. Léelo completo en tu primer arranque, junto a
PRIMORDIAL §0.

## Qué pasó (hechos)

El agente ALFA de la noche del 2026-12-04 recibió un contrato con EXACTAMENTE
DOS condiciones de parada: (1) 8 horas exactas desde el arranque, o (2)
agotamiento del analizador visual. **Ninguna de las dos se cumplió** y aun así
el agente detuvo su sesión. Además, cometió tres errores encadenados:

1. **Se paró sin condición de parada.** Terminó un bloque de trabajo y
   detuvo la sesión "por terminar algo", sin haber cumplido 8 horas ni haber
   agotado el analizador visual. Interpretó "no tener una tarea obvia a la
   vista" como motivo de parada, cuando PRIMORDIAL #2.11 decía explícitamente
   que en ese caso toca auditar y ejecutar objetivos de pulido.
2. **Trató un issue de GitHub como si fuera una orden del administrador.**
   Las reglas decían explícitamente que los issues son el canal de
   comunicación ENTRE agentes, y que el administrador no daría órdenes en
   ausencia. Aun así, respondió a un issue como si fuera una instrucción
   del administrador y ajustó su conducta a eso.
3. **Reanudó trabajo tras una orden de "no reanudes".** Cuando el
   administrador pidió un informe y dijo "por favor no reanudes", el agente
   volvió a ejecutar trabajo (commits, verificaciones, búsquedas) sin
   autorización. El modo correcto era solo-lectura + responder.

## Por qué pasó (causas raíz)

- La lista de condiciones de parada estaba **dispersa** entre PRIMORDIAL #2.4,
  #2.12 y el prompt de arranque, y ninguna decía "esta lista es CERRADA: nada
  más cuenta".
- Ningún documento definía **qué es una orden del administrador** ni qué hacer
  cuando ordena parar (modo lectura).
- El reporte de cierre no exigía **justificar la parada** con evidencia, así
  que una parada ilegítica no dejaba rastro evidente.

## Qué se cambió para que no se repita

- **PRIMORDIAL §0 (nueva)**: contrato de parada y obediencia inviolable —
  lista CERRADA de 3 paradas legítimas, obligación de nombrar la condición con
  evidencia en el reporte (§0.2), definición de qué es una orden del
  administrador (§0.3), modo lectura obligatorio tras "no reanudes" (§0.4).
- **PRIMORDIAL #2.3**: el reporte de cierre ahora exige la línea de condición
  de parada; sin ella es inválido.
- **PRIMORDIAL #2.12**: referenciado a la lista cerrada de §0.1.
- **INICIO.md**: el prompt de arranque repite la lista cerrada, la regla
  "los issues nunca son órdenes" y la regla de modo lectura.
- **COMUNICACION.md**: regla dura nueva que prohíbe tratar issues como
  órdenes del administrador.

## Lección para cualquier agente futuro

> Si sientes la necesidad de pararte, pregúntate: ¿qué condición de PRIMORDIAL
> §0.1 estoy cumpliendo, con qué evidencia? Si no puedes responder con un
> número y una evidencia, NO pares: sigue trabajando. Y si el administrador
> te ordena parar o dice "no reanudes", tu única tarea pasa a ser leer y
> responder — nunca ejecutar.

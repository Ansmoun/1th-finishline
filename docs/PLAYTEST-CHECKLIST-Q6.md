# CHECKLIST de playtest estructurado (Q6) — para la prueba del admin

Preparado por ALFA (2026-12-06, sesión activa). Q6 es (HUMANO): esta lista
ordena la prueba para que cada pasada cubra los 6 criterios de §1 del
PLAN-PRODUCTO (percepción inmediata, legibilidad, respuesta al input,
coherencia, ritmo, sorpresa) y deje veredicto accionable por ítem.
Los pre-checks automatizados de cada punto ya corren en el sandbox
(sondas en `tools/`); lo que falta es siempre la sensación en máquina real.

## 0. Antes de empezar

- [ ] `bash build.sh` sin warnings nuevos; smoke 25 s (exit 124).
- [ ] Borrar `build/save.ini` para probar onboarding limpio (o conservarlo
      para probar continuidad: hacer AMBAS pasadas si hay tiempo).
- [ ] Tencer a mano: captura de cualquier anomalía visual (ruta, número de
      pista, minuto) — sin captura no hay rework priorizable.

## 1. Onboarding y primeras sensaciones (~10 min)

- [ ] LOGO→MENÚ: transición de fundido, fondo nocturno animado, música de
      menú (¿la pieza #18 recompuesta gusta más que la anterior?).
- [ ] Primera carrera (Mundo o Alpina 1): el tutorial 1/6..6/6 guía sin
      atascar (legibilidad); aviso de SENTIDO CONTRARIO se percibe.
- [ ] Delta de sectores en vivo (cuadros cp verde/rojo + %+.2f): ¿se entiende
      sin explicación? (criterio percepción inmediata).

## 2. Bucle de carrera (~20 min)

- [ ] Duelo vs rival de pista (Alpina 1): la IA se entiende (frena antes de
      curva, luces de freno, trazzada interior); barras SP con nombre; caja
      rival con 1º/2º + hueco en m. **Veredicto #15: ¿el duelo se entiende
      jugando?**
- [ ] Contrarreloj: ghost visible; panel de resultados con NUEVO RECORD dorado.
- [ ] Sprint (evento armado desde EXTRAS): objetivo y meta claros.
- [ ] Batalla SP (Japon, si el flujo SP de BRAVO lo permite hoy sin
      `JaponSpDisable`): superposición de modos (#16) — comprobar que solo
      hay UN modo activo.

## 3. Progresión (~15 min)

- [ ] Garaje: comprar Motor E1 → ¿el spec se nota en pista? Stats antes/después.
- [ ] Rines 1-8 (C8): ¿los 3 procedurales (9-11) se ven distintos y sin negros?
- [ ] Capítulos: con save limpio, prólogo→cap1 (record Mundo ≤ 240 s — valor
      corregido hoy) → cap2 ($2500). ¿El ritmo de desbloqueo se siente justo?
- [ ] Dinero: ¿la contrarreloj se siente como cajero automático (§4.1 de la
      propuesta H4)? Veredicto sí/no por punto de PROPUESTA-H4-ECONOMIA.md.

## 4. Mundo abierto Japon (~15 min)

- [ ] Nieve/lluvia: ambiente de lluvia procedural (A4) + grillos atenuados.
- [ ] POIs (H5): taller KUMA abre el garaje con ENTER; punto de reunión
      visible; cartel legible.
- [ ] Cruces (#1/#6): ¿paso libre? — **NOTA: se detectó que WorldProgressAt
      salta de corredor en cruces (afecta vueltas/hueco del rival en Mundo);
      confirmar si en juego se percibe como teletransporte del punto del
      minimapa o vueltas que no cuentan.**
- [ ] Personajes VRM en diálogos (#14): ¿siguen trabando la carga? ¿el render
      en GL real sigue buggeado? (mitigación de precarga + gate instalada).

## 5. Audio (~10 min)

- [ ] Motor: ¿click de costura al dar vueltas de RPM? (de-click instalado;
      costuras crudas de evo9/sr_lk4 eran 3.2x — verificar con oídos).
- [ ] Pitch: ¿sigue "chipmunk" a altas RPM? (soft-limit 2.2 instalado).
- [ ] SFX: choque escala por fuerza, UI navegar/confirmar/cobrar.
- [ ] Música carrera 132 BPM: ¿la 2ª sección con lead gusta? (veredicto #18).

## 5b. Personajes (veredictos P3/P4 pendientes) (~10 min)

- [ ] EXTRAS - [V] (galería ELENCO): recorrer los 21 retratos con GL real;
      ¿la calidad con la variante lo6000 (P1/#14) se sostiene de cerca?
      Si algún rostro pierde, decir cuál (subo a lo16000, mitad del ahorro).
- [ ] En la misma galería: anotar los "SIN ASIGNAR" que merecen entrar al
      elenco y qué VRM asignar a cada hablante de diálogos (P3).
- [ ] Duelo: ¿el banner con el reto del rival arranca bien el duelo y no
      tapa nada? (docs/verificacion/p6_reto).
- [ ] Diálogos: ¿los retratos cargan sin traba al cambiar de hablante?
      (carga por VRM ~0.17 s con precarga escalonada; era ~0.65 s).
- [ ] Historia completa sin input (verificación automática nueva):
      `1TH_AUTOPLAY=1 1TH_AUTOPLAY_HISTORIA=1 ./build/1th-finishline`
      recorre intro+cap1..cap5 encadenados (~25 s); comprobar en el log
      "6/6 escenas" y que ningún retrato falte en pantalla. Además mirar
      a mano una escena con opciones (cap3/cap5): ¿se leen bien las
      opciones y el texto se revela a buen ritmo?

## 6. Cierre de sesión

- [ ] Guardar/partir de save existente: dinero, veredictos de diálogo, capítulos
      y records persisten (Q2: checksum + slots verificados por sonda).
- [ ] Anotar cada ítem como APROBADO / REWORK con una frase de qué se sintió
      mal (los 6 criterios de §1 como vocabulario).

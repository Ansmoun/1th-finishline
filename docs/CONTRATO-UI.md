# CONTRATO DE UI — norma obligatoria para toda interfaz del juego

Vigente para ALFA, BRAVO y cualquier agente que toque menús, HUD,
cluster, minimapa o cualquier capa visual de interfaz. Las coordinadoras
deben citar este contrato en toda orden que involucre UI. Fundamentado
en teoría de diseño gráfico y de interfaz (referencias al final), y en
los veredictos del admin (estética arcade 2000s, quejas 2026-12-08).

---

## 0. Principio rector

> La UI es el canal de comunicación entre el juego y el jugador: comunica
> el estado, guía la atención y responde a cada acción. Todo píxel en
> pantalla debe ganarse su lugar. Si un elemento no informa, no guía ni
> responde, no existe.

## 1. Fundamentos de jerarquía visual (aplican a TODA pantalla)

1. **Jerarquía con tres palancas**: tamaño/escala (lo grande se lee
   primero), contraste/color (un acento brillante sobre fondo apagado
   domina), espacio/negativo (lo aislado pesa más que lo amontonado).
   Cada pantalla debe tener UN elemento dominante. Si todo pesa igual,
   el ojo no aterriza en nada.
2. **Regla de la mayoría silenciosa**: la jerarquía solo funciona si
   la mayoría de los elementos es discreta. Un aviso en rojo no significa
   nada si el minimapa, el contador y tres notificaciones también
   parpadean. Prohibido el "todo llama la atención".
3. **Consistencia = memoria muscular**: mismas formas, colores, fuente y
   posiciones para las mismas acciones en todas las pantallas. El jugador
   construye reflejos ("posición = arriba izquierda", "velocidad = abajo
   derecha"); cambiarlos lo tira todo.
4. **Feedback inmediato**: toda entrada produce una respuesta visible en
   el mismo frame o el siguiente (hover, selección, confirmación, error).
   Un menú que no responde se siente roto aunque funcione.
5. **Jerarquía tipográfica estricta en 4 niveles**:
   título de pantalla > encabezado de sección > nombre de ítem >
   descripción. Sin decorativas para información crítica: la fuente
   decorativa solo en títulos y acentos.
6. **Progresión gradual (progressive disclosure)**: mostrar opciones
   avanzadas solo cuando se necesitan; la pantalla de entrada nunca
   amontona lo que se puede revelar en profundidad.

## 2. Espectro diegético (qué va dentro y qué fuera del mundo)

Taxonomía de Fagerholt & Lorentzon (Chalmers, 2009), estándar de la
industria:

| Tipo | Qué es | Ejemplo |
|---|---|---|
| **Diegético** | Existe dentro del mundo y la ficción | La aguja del tablero del coche |
| **No diegético** | Capa sobre la pantalla, solo el jugador la ve | Marcador de posición |
| **Espacial** | Anclado al mundo pero no visible "de fábrica" | Flecha sobre el rival |
| **Meta** | Efectos de pantalla del jugador | Golpe de cámara, viñeta de daño |

**Regla para este juego (híbrido deliberado)**:
- El **cluster** (velocímetro/tacómetro/marcha) es DIEGÉTICO: debe
  parecer el tablero del coche (el LFA es la referencia del admin).
- Minimapa, posición, tiempos: NO DIEGÉTICOS, discretos, anclados.
- Alertas (choque, derrape extremo, dirección contraria): META o
  espacial, nunca texto flotante permanente.
- Prohibido lo diegético a toda costa (Dead Space lo logró porque TODO
  el juego se diseñó alrededor; aquí no): usar híbrido y decidir por
  elemento.

## 3. Reglas de HUD en gameplay (pantalla de carrera)

1. **Glanceability**: cada elemento debe leerse en < 200 ms de mirada
   (un vistazo). Números grandes, sin jerga, sin leer frases. Si hay que
   "estudiar" el HUD, está mal.
2. **Anclaje estable**: los elementos NO saltan de posición jamás.
   Posiciones fijas por memoria muscular (ver §4).
3. **Contexto > maximalismo**: persistente solo lo que el jugador debe
   vigilar SIEMPRE (velocidad, marcha, posición). Lo demás contextual:
   aparece en su momento y se desvanece al resolverse (indicador de
   drift SOLO al derrapar; countdown de salida; aviso de lluvia).
4. **Agrupación**: readouts relacionados van juntos (tiempo+vueltas en
   un bloque; rival+gap en otro). Prohibido regar datos sueltos.
5. **Jerarquía por urgencia, no por ocultamiento**: en frenada o duelo
   cerrado, los elementos secundarios BAJAN su énfasis (atenuar ~35%)
   sin moverse ni desaparecer; los críticos (velocidad, marcha, delta)
   quedan a plena luz. En recta, todo vuelve.
6. **Sobrevivir al fondo**: el mundo nocturno es alto contraste. Todo
   elemento HUD lleva tratamiento permanente (borde fino, sombra o
   panel semitransparente) para leerse sobre asfalto claro, nieve,
   faros y lluvia.
7. **Carreras: lo innegociable** — velocidad y posición SIEMPRE
   visibles; el tacómetro con zona roja real del coche (escala por
   redline del coche, no genérica); marchas grandes junto a velocidad.
8. **Minimapa**: esquina fija, trazada completa visible con tramo
   próximo resaltado, simplificado (arcade: NO dibujar cada coche
   rival como detalle; posición de rivales relevantes sí). Si tapa
   información útil o no muestra la ruta, viola el contrato.
9. **Safe areas y resolución**: nada crítico en el 5% exterior
   (overscan de TV); toda la UI escala con resolución y se verifica a
   1080p como mínimo.

## 4. Layout fijo del HUD de carrera (posiciones canónicas)

```
+------------------------------------------------------------+
| [posición + gap rival]            [tiempo + vuelta/sector] |
|                                                            |
|                    (mundo — prohibido tapar)               |
|                                                            |
| [minimapa + trazada]                      [cluster:        |
|                                            tacómetro,      |
| [aviso contextual: drift,                   velocidad,      |
|  salida, clima — aparece y se va]           marcha]         |
+------------------------------------------------------------+
```

- Arriba-izquierda: posición y duelo. Arriba-derecha: tiempos.
- Abajo-izquierda: minimapa (pequeño; el admin lo rechazó grande y sin
  datos).
- Abajo-derecha: cluster (referencia LFA: tacómetro central circular,
  velocidad grande, marcha con shift-light).
- Abajo-centro: zona de avisos contextuales (drift, cuenta regresiva,
  lluvia). Nada persistente ahí.
- El jugador a veces quiere mirar abajo-centro: los avisos ahí son
  breves, grandes y de un color de acento.

## 5. Reglas de menús

1. Un solo camino de entrada claro (acción principal dominante:
   "Continuar"/"Correr" pesa más que opciones secundarias).
2. Navegación consistente: mismo patrón en todos los menús (lista
   vertical con preview a un lado, o grid); teclado y mando con el
   mismo flujo direccional.
3. Cada pantalla responde: selección marcada, transición corta
   (150-250 ms), sonido de navegación coherente con el audio_sys.
4. Terminología uniforme en todo el juego (si es "Trazada" en un menú,
   no es "Circuito" en otro).
5. El menú es parte de la presentación del juego (arcade 2000s): el
   coche del menú, el logo y la tipografía son la "carátula viva".
   Presentación simple pero cuidada: el admin pidió "que se vea bien",
   no complejo.
6. Prohibido: paredes de texto, más de 7 opciones por pantalla,
   scroll sin indicador, opciones sin estado visible (¿activada?
   ¿seleccionada?).

## 6. Color y contraste

- Paleta base oscura (noche/touge) + máximo 2 acentos (ver style-guide
  arcade 2000s cuando exista; hasta entonces: rojo/naranja agresivo
  como acento único).
- Contraste mínimo texto/fondo 4.5:1 para lectura; números críticos
  del HUD por encima de 7:1.
- Color nunca como único canal: siempre + forma o + texto (daltonismo).
- Rojo reservado a peligro/zona roja/urgencia; no usarlo decorativamente.

## 7. Verificación (cómo se comprueba el cumplimiento)

Toda pieza de UI entregada debe validar:
1. **Captura A/B antes/después** analizándose con el límite de imagen
   del agente (máx 20/respuesta), resto numérico.
2. **Chequeo de superposición**: bounding boxes de los elementos
   canónicos (§4) sin solaparse (test numérico o medición en captura).
3. **Contraste**: medición numérica de los pares texto/fondo críticos.
4. **Smoke 25 s** tras integrar (la UI no puede colgar el juego).
5. Legibilidad declarada: qué elemento domina cada pantalla (si no se
   sabe responder, no hay jerarquía).

## 8. Referencias (patrones tomados de productos terminados)

- **Initial D Arcade Stage / Wangan Midnight / Tokyo Xtreme Racer**:
  estética arcade 2000s elegida por el admin; presentación, itálicas,
  acentos.
- **Lexus LFA (cluster real)**: referencia declarada del admin para el
  cluster: tacómetro circular central, velocidad grande, shift-light.
- **Need for Speed (2015)**: agrupación en esquinas, speedómetro
  sencillo y blocky, minimapa discreto.
- **F-Zero (SNES) y análisis de HUDs de carreras**: agrupar datos
  conectados por esquinas, balance visual de la pantalla.
- **Forza Horizon / Gran Turismo**: minimapa simplificado, cluster por
  coche (redline real), jerarquía de urgencia.
- **Fagerholt & Lorentzon (2009), Chalmers**: taxonomía diegético/
  espacial/meta/no-diegético (artículo base del HUD moderno).
- Teoría aplicada: jerarquía visual (tamaño/contraste/espacio),
  carga cognitiva (Cognitive Load Theory), ley de la mayoría silenciosa,
  progressive disclosure, memoria muscular y anclaje estable.

Cualquier desviación de este contrato necesita aprobación explícita
del admin documentada en la ENTREGA correspondiente.

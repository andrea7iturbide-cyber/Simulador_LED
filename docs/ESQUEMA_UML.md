# Esquema para dibujar los diagramas UML - A1T4

Lista de elementos y relaciones de cada diagrama, para pasarlos a una herramienta UML
(StarUML, draw.io, Visual Paradigm, Lucidchart). Corresponde a los diagramas de
[UML.md](UML.md).

Atajo: el código de cada diagrama está en `docs/uml/*.puml`. Si se pega en
[plantuml.com/plantuml](https://www.plantuml.com/plantuml) o en draw.io
(*Organizar → Insertar → Avanzado → PlantUML*), el diagrama se genera solo.

## Notación usada en las tablas

| Relación | Cómo se dibuja |
|---|---|
| Asociación dirigida | Línea continua con flecha abierta `──>` |
| Composición | Línea continua con rombo **relleno** del lado del todo `◆──` |
| Agregación | Línea continua con rombo **vacío** del lado del todo `◇──` |
| Dependencia | Línea **punteada** con flecha abierta `- - ->` y estereotipo (`«use»`, `«create»`) |
| Ruta de comunicación (despliegue) | Línea continua sin flecha |
| Mensaje síncrono (secuencia) | Línea continua con punta **rellena** `──▶` |
| Retorno (secuencia) | Línea punteada con flecha abierta `- - ->` |

---

## 1. Diagrama de despliegue

**Nodos**

| # | Nombre | Tipo | Contiene |
|---|---|---|---|
| N1 | PC de desarrollo | Nodo `«device»` | N2 |
| N2 | VS Code + PlatformIO | Nodo `«executionEnvironment»` | Artefacto `main.cpp` |
| N3 | Programador ST-Link V2 | Nodo `«device»` | — |
| N4 | Adaptador USB-serie (CP2102 / CH340, 3.3 V) | Nodo `«device»` | — |
| N5 | Blue Pill STM32F103C8 (Cortex-M3, 72 MHz, 20 KB SRAM) | Nodo `«device»` | N6 |
| N6 | FreeRTOS 10.3.3 (STM32duino) | Nodo `«executionEnvironment»` | Artefacto `firmware.bin` |
| N7 | Anillo WS2812B (16 LEDs) | Nodo `«device»` | — |
| N8 | Fuente externa 5 V | Nodo `«device»` | — |

**Conexiones**

| Desde | Hacia | Tipo | Etiqueta |
|---|---|---|---|
| N1 PC | N3 ST-Link | Ruta de comunicación | `«USB»` |
| N3 ST-Link | N5 Blue Pill | Ruta de comunicación | `«SWD»` SWDIO / SWCLK |
| N1 PC | N4 USB-serie | Ruta de comunicación | `«USB»` |
| N4 USB-serie | N5 Blue Pill | Ruta de comunicación | `«UART 115200»` PA9 TX / PA10 RX |
| N5 Blue Pill | N7 Anillo | Ruta de comunicación | `«GPIO PA0»` DIN, 800 kHz (resistencia 330 Ω) |
| N8 Fuente | N7 Anillo | Ruta de comunicación | `«5 V»` (capacitor 1000 µF) |
| N8 Fuente | N5 Blue Pill | Ruta de comunicación | `«GND común»` |
| `main.cpp` | `firmware.bin` | Dependencia (punteada) | `«build»` pio run |

---

## 2. Diagrama de componentes

**Componentes y paquetes**

| # | Componente | Paquete |
|---|---|---|
| C1 | Aplicación A1T4 (src/main.cpp) | — |
| C2 | STM32duino FreeRTOS 10.3.3 | Librerías (lib_deps) |
| C3 | FastLED 3.9.20 | Librerías (lib_deps) |
| C4 | Núcleo Arduino STM32duino (HAL / LL STM32F1) | Framework |

**Interfaces provistas** (círculo unido al componente con línea continua)

| Interfaz | La provee | Operaciones (poner en nota) |
|---|---|---|
| IRtos | C2 FreeRTOS | xTaskCreate, vTaskStartScheduler, xQueueCreate, xQueueOverwrite, xQueueReceive, vTaskDelay, vTaskDelayUntil |
| ILeds | C3 FastLED | addLeds, setBrightness, setMaxPowerInVoltsAndMilliamps, show, clear, fill_rainbow, fill_solid, fadeToBlackBy, CHSV |
| IArduino | C4 Núcleo | Serial, pinMode, digitalWrite, millis |

**Dependencias** (línea punteada con flecha)

| Desde | Hacia | Estereotipo / etiqueta |
|---|---|---|
| C1 Aplicación | IRtos | `«use»` |
| C1 Aplicación | ILeds | `«use»` |
| C1 Aplicación | IArduino | `«use»` |
| C2 FreeRTOS | C4 Núcleo | `«use»` SysTick (tick 1 ms) |
| C3 FastLED | C4 Núcleo | `«use»` GPIO, contador DWT |

---

## 3. Diagrama de clases

Visibilidad: `+` público, `-` privado.

**main.cpp** — estereotipo `«utility»`

| Atributos | Operaciones |
|---|---|
| + leds : CRGB[16] | + setup() : void |
| + effectQueue : QueueHandle_t | + loop() : void |
| + effectNames : const char*[3] | |

**Anim** — clase activa, estereotipos `«active»` `«FreeRTOS task»`

| Atributos | Operaciones |
|---|---|
| - fx : uint8_t | + taskAnim(pv : void*) : void |
| - hue : uint8_t | |
| - step : uint8_t | |
| - pos : int8_t | |
| - dir : int8_t | |
| - last : TickType_t | |

Nota: prioridad = 2, stack = 256 palabras, periodo = 20 ms (vTaskDelayUntil).

**Selector** — clase activa, estereotipos `«active»` `«FreeRTOS task»`

| Atributos | Operaciones |
|---|---|
| - fx : uint8_t | + taskSelector(pv : void*) : void |

Nota: prioridad = 1, stack = 256 palabras, periodo = 10 s (vTaskDelay).

**Blink** — clase activa, estereotipos `«active»` `«FreeRTOS task»`

| Atributos | Operaciones |
|---|---|
| (ninguno) | + taskBlink(pv : void*) : void |

Nota: prioridad = 1, stack = 128 palabras, PC13: 250 ms on / 750 ms off.

**EffectQueue** — estereotipo `«FreeRTOS queue»`

| Atributos | Operaciones |
|---|---|
| capacidad = 1 | + xQueueOverwrite(item : const void*) : BaseType_t |
| elemento : uint8_t | + xQueueReceive(item : void*, espera : TickType_t) : BaseType_t |

**Effect** — `«enumeration»`

| Literales |
|---|
| RAINBOW |
| COMET |
| BREATHE |
| NUM_EFFECTS |

**CRGB** — estereotipo `«FastLED»`

| Atributos |
|---|
| + r : uint8_t |
| + g : uint8_t |
| + b : uint8_t |

**CFastLED** — estereotipo `«FastLED»`

| Operaciones |
|---|
| + addLeds<WS2812B, PA0, GRB>(leds : CRGB*, n : int) : CLEDController& |
| + setBrightness(scale : uint8_t) : void |
| + setMaxPowerInVoltsAndMilliamps(volts : uint8_t, mA : uint32_t) : void |
| + clear(writeData : bool) : void |
| + show() : void |

**Relaciones**

| Desde | Hacia | Tipo | Multiplicidad (lado destino) | Etiqueta |
|---|---|---|---|---|
| main.cpp | CRGB | Composición (◆ en main.cpp) | 16 | leds |
| main.cpp | EffectQueue | Composición (◆ en main.cpp) | 1 | effectQueue |
| main.cpp | Anim | Dependencia | — | `«create»` |
| main.cpp | Selector | Dependencia | — | `«create»` |
| main.cpp | Blink | Dependencia | — | `«create»` |
| main.cpp | CFastLED | Dependencia | — | `«use»` |
| Selector | EffectQueue | Asociación dirigida | 1 | escribe |
| Anim | EffectQueue | Asociación dirigida | 1 | lee |
| Anim | CFastLED | Dependencia | — | `«use»` |
| Anim | CRGB | Dependencia | — | `«use»` |
| Anim | Effect | Dependencia | — | `«use»` |
| Selector | Effect | Dependencia | — | `«use»` |
| CFastLED | CRGB | Agregación (◇ en CFastLED) | 0..* | controla |

No hay relación directa entre Selector y Anim: se comunican solo a través de EffectQueue.

---

## 4. Diagrama de secuencia

**Líneas de vida** (de izquierda a derecha)

| # | Participante |
|---|---|
| L1 | setup() |
| L2 | FastLED |
| L3 | Kernel FreeRTOS |
| L4 | effectQueue (se crea durante la secuencia) |
| L5 | Anim (prio 2) (se crea durante la secuencia) |
| L6 | Selector (prio 1) (se crea durante la secuencia) |
| L7 | Blink (prio 1) (se crea durante la secuencia) |

**Bloque "Inicialización"** (L1 activa durante todo el bloque)

| # | Desde | Hacia | Mensaje | Tipo |
|---|---|---|---|---|
| 1 | setup() | FastLED | addLeds<WS2812B, PA0, GRB>(leds, 16) | Síncrono |
| 2 | setup() | FastLED | setBrightness(150) | Síncrono |
| 3 | setup() | FastLED | setMaxPowerInVoltsAndMilliamps(5, 500) | Síncrono |
| 4 | setup() | FastLED | clear(true) | Síncrono |
| 5 | setup() | Kernel | xQueueCreate(1, sizeof(uint8_t)) | Síncrono |
| 6 | Kernel | effectQueue | `«create»` | Creación |
| 7 | Kernel | setup() | effectQueue | Retorno |
| 8 | setup() | Kernel | xTaskCreate(taskAnim, "Anim", 256, NULL, 2) | Síncrono |
| 9 | Kernel | Anim | `«create»` | Creación |
| 10 | setup() | Kernel | xTaskCreate(taskSelector, "Selector", 256, NULL, 1) | Síncrono |
| 11 | Kernel | Selector | `«create»` | Creación |
| 12 | setup() | Kernel | xTaskCreate(taskBlink, "Blink", 128, NULL, 1) | Síncrono |
| 13 | Kernel | Blink | `«create»` | Creación |
| 14 | setup() | Kernel | vTaskStartScheduler() | Síncrono |

Nota junto a setup(): "no regresa: desde aquí el kernel reparte la CPU".

**Bloque "Ejecución concurrente"**: un fragmento **par** con tres operandos.

Operando 1 `[Anim]` → fragmento **loop** `[cada 20 ms]`:

| # | Desde | Hacia | Mensaje |
|---|---|---|---|
| 1 | Anim | effectQueue | xQueueReceive(&fx, 0) |
| 2 | effectQueue | Anim | pdTRUE / pdFALSE (retorno) |
| 3 | Anim | FastLED | clear() — dentro de un fragmento **opt** `[llegó un efecto nuevo]` |
| 4 | Anim | Anim | dibujar cuadro según fx (automensaje) |
| 5 | Anim | FastLED | show() — nota: "interrupciones apagadas ~0.5 ms (< 1 tick)" |
| 6 | Anim | Kernel | vTaskDelayUntil(&last, 20 ms) |

Operando 2 `[Selector]` → fragmento **loop** `[cada 10 s]`:

| # | Desde | Hacia | Mensaje |
|---|---|---|---|
| 1 | Selector | Kernel | vTaskDelay(10000 ms) |
| 2 | Selector | effectQueue | xQueueOverwrite(&fx) |
| 3 | Selector | Selector | Serial.printf("efecto: ...") (automensaje) |

Operando 3 `[Blink]` → fragmento **loop** `[cada 1 s]`:

| # | Desde | Hacia | Mensaje |
|---|---|---|---|
| 1 | Blink | Blink | digitalWrite(PC13, LOW) (automensaje) |
| 2 | Blink | Kernel | vTaskDelay(250 ms) |
| 3 | Blink | Blink | digitalWrite(PC13, HIGH) (automensaje) |
| 4 | Blink | Kernel | vTaskDelay(750 ms) |

---

## 5. Diagrama de estados

**Estados**

| Estado | Actividad interna `do /` (cada 20 ms) |
|---|---|
| (inicial ●) | — |
| Arcoíris | fill_rainbow(leds, 16, hue, 16); hue += 2 |
| Cometa | fadeToBlackBy(leds, 16, 50); leds[pos] = CHSV(hue, 255, 255); pos += dir; rebota en 0 y 15; hue += 5 |
| Respiración | fill_solid(leds, 16, CHSV(hue, 255, quadwave8(step))); step += 3; [step == 0] hue += 40 |

**Transiciones** (formato `evento / acción`)

| Desde | Hacia | Etiqueta |
|---|---|---|
| ● inicial | Arcoíris | (sin etiqueta) |
| Arcoíris | Cometa | recibe COMET de effectQueue / FastLED.clear() |
| Cometa | Respiración | recibe BREATHE de effectQueue / FastLED.clear() |
| Respiración | Arcoíris | recibe RAINBOW de effectQueue / FastLED.clear() |

Nota: "La tarea Selector envía el siguiente efecto cada 10 s: (fx + 1) % 3. Cada estado dura
10 s." Sin estado final: el sistema corre indefinidamente.

---

## 6. Diagrama de actividades (tarea Anim)

Orden de los nodos, de arriba hacia abajo:

1. **Nodo inicial** ●
2. Acción: `fx = RAINBOW`
3. Acción: `last = xTaskGetTickCount()`
4. **Nodo de fusión** (inicio del ciclo; aquí regresa la flecha del paso 12)
5. **Decisión** ◇: "¿xQueueReceive(effectQueue, &fx, 0) devolvió un efecto nuevo?"
   - [sí] → Acción `FastLED.clear()` → fusión
   - [no] → fusión
6. **Decisión** ◇ según `fx`, con tres ramas:
   - **[RAINBOW]** → `fill_rainbow(leds, 16, hue, 16)` → `hue += 2`
   - **[COMET]** → `fadeToBlackBy(leds, 16, 50)` → `leds[pos] = CHSV(hue, 255, 255)` →
     `pos += dir` → decisión "¿pos == 0 o pos == 15?" ([sí] `dir = -dir`, [no] sigue) →
     `hue += 5`
   - **[BREATHE]** → `fill_solid(leds, 16, CHSV(hue, 255, quadwave8(step)))` → `step += 3` →
     decisión "¿step == 0?" ([sí] `hue += 40`, [no] sigue)
7. **Nodo de fusión** de las tres ramas
8. Acción: `FastLED.show()` — nota: "envía 16 × 24 bits a 800 kHz (~0.5 ms)"
9. Acción: `vTaskDelayUntil(&last, 20 ms)` — nota: "la tarea se bloquea y la CPU pasa a
   Selector o Blink"
10. **Decisión** "¿siempre?" → [sí] flecha de regreso al paso 4

Sin nodo final: el ciclo es infinito, como el `for (;;)` del código.

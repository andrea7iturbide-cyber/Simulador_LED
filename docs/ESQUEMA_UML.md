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

## 0. Diagrama de casos de uso

**Actores**

| Actor | Descripción |
|---|---|
| Usuario | Observa el anillo y el LED de la placa |
| Desarrollador | Además lee el monitor serie |

Generalización: `Desarrollador ─▷ Usuario` (flecha con punta triangular vacía hacia Usuario).

**Casos de uso** (dentro del rectángulo "Sistema A1T4 (Blue Pill + FreeRTOS + anillo WS2812B)")

| # | Caso de uso | Nota |
|---|---|---|
| UC1 | Ver animación en el anillo | — |
| UC2 | Cambiar de efecto automáticamente | Cada 10 s: arcoíris → cometa → respiración → arcoíris |
| UC3 | Verificar que el sistema está activo | El LED PC13 parpadea 250 ms / 750 ms |
| UC4 | Consultar el efecto activo por el monitor serie | — |

**Relaciones**

| Desde | Hacia | Tipo |
|---|---|---|
| Usuario | UC1 | Asociación (línea continua) |
| Usuario | UC3 | Asociación |
| Desarrollador | UC4 | Asociación |
| UC1 | UC2 | Dependencia `«include»` (punteada) |

---

## 1. Diagrama de despliegue

**Nodos**

| # | Nombre | Tipo | Contiene |
|---|---|---|---|
| N1 | PC de desarrollo | Nodo `«device»` | N2 |
| N2 | PlatformIO | Nodo `«executionEnvironment»` | Artefacto `main.cpp «source»` |
| N3 | Programador ST-Link V2 | Nodo `«device»` | — |
| N4 | Adaptador USB-serie (CP2102 / CH340, 3.3 V) | Nodo `«device»` | — |
| N5 | Blue Pill STM32F103C8 (Cortex-M3, 72 MHz, 20 KB SRAM) | Nodo `«device»` | Artefacto `firmware.bin «executable»` |
| N6 | Anillo WS2812B (16 LEDs) | Nodo `«device»` | — |
| N7 | Fuente externa 5 V | Nodo `«device»` | — |

Nota en `firmware.bin`: "Imagen enlazada estáticamente: aplicación + FreeRTOS 10.3.3 +
FastLED 3.9.20 + núcleo STM32duino".

**Conexiones**

| Desde | Hacia | Tipo | Etiqueta |
|---|---|---|---|
| N1 PC | N3 ST-Link | Ruta de comunicación | `«USB»` |
| N3 ST-Link | N5 Blue Pill | Ruta de comunicación | `«SWD»` SWDIO / SWCLK |
| N1 PC | N4 USB-serie | Ruta de comunicación | `«USB»` |
| N4 USB-serie | N5 Blue Pill | Ruta de comunicación | `«UART 115200»` PA9 TX / PA10 RX |
| N5 Blue Pill | N6 Anillo | Ruta de comunicación | `«GPIO»` PA0 → DIN, 800 kHz (resistencia 330 Ω) |
| N7 Fuente | N6 Anillo | Ruta de comunicación | `«5 V»` (capacitor 1000 µF) |
| N7 Fuente | N5 Blue Pill | Ruta de comunicación | `«GND común»` |
| `firmware.bin` | `main.cpp` | Dependencia (punteada) | `«derive»` pio run |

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
| - fx : uint8_t = RAINBOW | + taskAnim(pv : void*) : void |
| - hue : uint8_t = 0 | |
| - step : uint8_t = 0 | |
| - pos : int8_t = 0 | |
| - dir : int8_t = 1 | |
| - last : TickType_t | |

Nota: {prioridad = 2, stack = 256 palabras, periodo = 20 ms con vTaskDelayUntil}.

**Selector** — clase activa, estereotipos `«active»` `«FreeRTOS task»`

| Atributos | Operaciones |
|---|---|
| - fx : uint8_t = RAINBOW | + taskSelector(pv : void*) : void |

Nota: {prioridad = 1, stack = 256 palabras, periodo = 10 s con vTaskDelay}.

**Blink** — clase activa, estereotipos `«active»` `«FreeRTOS task»`

| Atributos | Operaciones |
|---|---|
| (ninguno) | + taskBlink(pv : void*) : void |

Nota: {prioridad = 1, stack = 128 palabras}, PC13: 250 ms encendido / 750 ms apagado.

**Queue** — estereotipo `«FreeRTOS»`

| Atributos | Operaciones |
|---|---|
| - uxLength : UBaseType_t = 1 | + xQueueOverwrite(item : const void*) : BaseType_t |
| - uxItemSize : UBaseType_t = 1 | + xQueueReceive(buffer : void*, espera : TickType_t) : BaseType_t |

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
| + clear(writeData : bool = false) : void |
| + show() : void |

**Relaciones**

| Desde | Hacia | Tipo | Multiplicidad (lado destino) | Etiqueta |
|---|---|---|---|---|
| main.cpp | CRGB | Composición (◆ en main.cpp) | 16 | leds |
| main.cpp | Queue | Composición (◆ en main.cpp) | 1 | effectQueue |
| main.cpp | Anim | Dependencia | — | `«create»` |
| main.cpp | Selector | Dependencia | — | `«create»` |
| main.cpp | Blink | Dependencia | — | `«create»` |
| main.cpp | CFastLED | Dependencia | — | `«use»` |
| Selector | Queue | Asociación dirigida | 1 | escribe |
| Anim | Queue | Asociación dirigida | 1 | lee |
| Anim | CFastLED | Dependencia | — | `«use»` |
| Anim | CRGB | Dependencia | — | `«use»` |
| Anim | Effect | Dependencia | — | `«use»` |
| Selector | Effect | Dependencia | — | `«use»` |
| CFastLED | CRGB | Agregación (◇ en CFastLED) | 0..* | controla |

No hay relación directa entre Selector y Anim: se comunican solo a través de Queue.

---

## 4. Diagrama de secuencia

**Líneas de vida** (de izquierda a derecha, formato `nombre : Tipo`)

| # | Participante |
|---|---|
| L1 | :main.cpp |
| L2 | FastLED : CFastLED |
| L3 | : Kernel FreeRTOS |
| L4 | effectQueue : Queue (se crea durante la secuencia) |
| L5 | anim : Anim (se crea durante la secuencia) |
| L6 | selector : Selector (se crea durante la secuencia) |
| L7 | blink : Blink (se crea durante la secuencia) |
| L8 | Serial : HardwareSerial |
| L9 | PC13 : GPIO |

**Fragmento de referencia "Inicialización: setup()"** (L1 activa durante todo el bloque)

| # | Desde | Hacia | Mensaje | Tipo |
|---|---|---|---|---|
| 1 | :main.cpp | FastLED | addLeds<WS2812B, PA0, GRB>(leds, 16) | Síncrono |
| 2 | :main.cpp | FastLED | setBrightness(150) | Síncrono |
| 3 | :main.cpp | FastLED | setMaxPowerInVoltsAndMilliamps(5, 500) | Síncrono |
| 4 | :main.cpp | FastLED | clear(true) | Síncrono |
| 5 | :main.cpp | Kernel | xQueueCreate(1, sizeof(uint8_t)) | Síncrono (Kernel se activa) |
| 6 | Kernel | effectQueue | `«create»` | Creación |
| 7 | Kernel | :main.cpp | effectQueue | Retorno |
| 8 | :main.cpp | Kernel | xTaskCreate(taskAnim, "Anim", 256, NULL, 2) | Síncrono |
| 9 | Kernel | anim | `«create»` | Creación |
| 10 | :main.cpp | Kernel | xTaskCreate(taskSelector, "Selector", 256, NULL, 1) | Síncrono |
| 11 | Kernel | selector | `«create»` | Creación |
| 12 | :main.cpp | Kernel | xTaskCreate(taskBlink, "Blink", 128, NULL, 1) | Síncrono |
| 13 | Kernel | blink | `«create»` | Creación |
| 14 | :main.cpp | Kernel | vTaskStartScheduler() | Síncrono |

Nota junto a :main.cpp: "no regresa: desde aquí el kernel reparte la CPU".

**Bloque "Ejecución concurrente"**: un fragmento **par** con tres operandos separados por
línea punteada.

Operando 1 → fragmento **loop** `[cada 20 ms]` (anim activa):

| # | Desde | Hacia | Mensaje |
|---|---|---|---|
| 1 | anim | effectQueue | xQueueReceive(&fx, 0) |
| 2 | effectQueue | anim | pdTRUE \| pdFALSE (retorno) |
| 3 | anim | FastLED | clear() — dentro de un fragmento **opt** `[pdTRUE: llegó un efecto nuevo]` |
| 4 | anim | anim | calcular cuadro según fx (automensaje) |
| 5 | anim | FastLED | show() — nota: "interrupciones apagadas ~0.5 ms (< 1 tick)" |
| 6 | anim | Kernel | vTaskDelayUntil(&last, 20 ms) |

Operando 2 → fragmento **loop** `[cada 10 s]` (selector activa):

| # | Desde | Hacia | Mensaje |
|---|---|---|---|
| 1 | selector | Kernel | vTaskDelay(10000 ms) |
| 2 | selector | effectQueue | xQueueOverwrite(&fx) |
| 3 | selector | Serial | printf("[t ms] efecto: ...") |

Operando 3 → fragmento **loop** `[cada 1 s]` (blink activa):

| # | Desde | Hacia | Mensaje |
|---|---|---|---|
| 1 | blink | PC13 | digitalWrite(PC13, LOW) |
| 2 | blink | Kernel | vTaskDelay(250 ms) |
| 3 | blink | PC13 | digitalWrite(PC13, HIGH) |
| 4 | blink | Kernel | vTaskDelay(750 ms) |

---

## 5. Diagrama de estados

**Estados**

| Estado | Actividad interna `do /` (cada 20 ms) |
|---|---|
| (inicial ●) | — |
| Arcoíris | fill_rainbow(leds, 16, hue, 16); hue += 2 |
| Cometa | fadeToBlackBy(leds, 16, 50); leds[pos] = CHSV(hue, 255, 255); pos += dir; rebota en 0 y 15; hue += 5 |
| Respiración | fill_solid(leds, 16, CHSV(hue, 255, quadwave8(step))); step += 3; si step == 0: hue += 40 |

**Transiciones** (formato UML `disparador [guarda] / efecto`)

| Desde | Hacia | Etiqueta |
|---|---|---|
| ● inicial | Arcoíris | (sin etiqueta) |
| Arcoíris | Cometa | efectoRecibido(fx) [fx == COMET] / FastLED.clear() |
| Cometa | Respiración | efectoRecibido(fx) [fx == BREATHE] / FastLED.clear() |
| Respiración | Arcoíris | efectoRecibido(fx) [fx == RAINBOW] / FastLED.clear() |

Nota: "efectoRecibido(fx): xQueueReceive(effectQueue, &fx, 0) devuelve pdTRUE. La tarea
Selector envía (fx + 1) % 3 cada 10 s, así que cada estado dura 10 s." Sin estado final: el
sistema corre indefinidamente.

---

## 6. Diagrama de actividades (tarea Anim)

Orden de los nodos, de arriba hacia abajo:

1. **Nodo inicial** ●
2. Acción: `fx = RAINBOW`
3. Acción: `last = xTaskGetTickCount()`
4. **Nodo de fusión** (inicio del ciclo; aquí regresa la flecha del paso 10)
5. **Decisión** ◇ `xQueueReceive(effectQueue, &fx, 0)`:
   - `[pdTRUE]` → Acción `FastLED.clear()` → fusión
   - `[pdFALSE]` → fusión
6. **Decisión** ◇ `fx`, con tres ramas:
   - `[RAINBOW]` → `fill_rainbow(leds, 16, hue, 16)` → `hue += 2`
   - `[COMET]` → `fadeToBlackBy(leds, 16, 50)` → `leds[pos] = CHSV(hue, 255, 255)` →
     `pos += dir` → decisión ◇ (`[pos == 0 o pos == 15]` → `dir = -dir`; `[en otro caso]` →
     sigue) → fusión → `hue += 5`
   - `[BREATHE]` → `fill_solid(leds, 16, CHSV(hue, 255, quadwave8(step)))` → `step += 3` →
     decisión ◇ (`[step == 0]` → `hue += 40`; `[en otro caso]` → sigue) → fusión
7. **Nodo de fusión** de las tres ramas
8. Acción: `FastLED.show()` — nota: "envía 16 × 24 bits a 800 kHz (~0.5 ms)"
9. Acción: `vTaskDelayUntil(&last, 20 ms)` — nota: "la tarea se bloquea y la CPU pasa a
   Selector o Blink"
10. **Decisión** ◇ `planificador activo`: `[sí]` → regreso al paso 4; `[no]` → nodo final ◉

Nota en el nodo final: "En este firmware el planificador nunca se detiene: el ciclo es
infinito, como el for (;;) del código."

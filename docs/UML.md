# Documentación UML - A1T4

Modelado del firmware de la práctica A1T4: animación en un anillo de 16 LEDs WS2812B con
FreeRTOS y FastLED sobre una Blue Pill (STM32F103C8).

Los diagramas están en PlantUML (`docs/uml/*.puml`) y cada uno tiene su imagen SVG generada.
Para regenerarlos: extensión *PlantUML* de VS Code (`Alt+D` para vista previa) o
`java -jar plantuml.jar docs/uml/*.puml`.

## 1. Análisis del sistema

| Elemento | Identificado en |
|---|---|
| Nodo de ejecución: Blue Pill con FreeRTOS | `platformio.ini` (`board = bluepill_f103c8`) |
| Dispositivo de salida: anillo WS2812B en PA0 | `LED_PIN`, `NUM_LEDS` en `main.cpp` |
| Tareas concurrentes: `Anim`, `Selector`, `Blink` | `xTaskCreate` en `setup()` |
| Comunicación entre tareas: cola de 1 elemento | `xQueueCreate(1, sizeof(uint8_t))` |
| Efectos: arcoíris, cometa, respiración | `enum { RAINBOW, COMET, BREATHE }` |
| Dependencias: FreeRTOS, FastLED, núcleo STM32duino | `lib_deps` y `#include` |

El sistema es un firmware embebido **sin interacción de usuario**: arranca, crea las tareas y
corre indefinidamente. No hay entradas (botones, sensores, comandos por serie); la única salida
de texto es informativa.

## 2. Diagramas seleccionados

| # | Diagrama | Qué responde |
|---|---|---|
| 1 | Despliegue | ¿En qué hardware corre y cómo se conecta? |
| 2 | Componentes | ¿De qué módulos de software depende el firmware? |
| 3 | Clases | ¿Qué elementos tiene el programa y cómo se relacionan? |
| 4 | Secuencia | ¿En qué orden arranca y cómo colaboran las tareas? |
| 5 | Estados | ¿Cómo cambia el efecto activo? |
| 6 | Actividades | ¿Qué hace la tarea `Anim` en cada ciclo? |

**No se incluye diagrama de casos de uso.** Un caso de uso describe un objetivo de un actor
externo, y este sistema no tiene actores que le pidan nada: no recibe entradas. Forzarlo
obligaría a inventar casos como "ver animación", sin sentido funcional.

## 3. Diagrama de despliegue

![Diagrama de despliegue](uml/01_despliegue.svg)

- **Nodos `«device»`:** hardware físico (PC, ST-Link, adaptador USB-serie, Blue Pill, anillo,
  fuente).
- **Nodos `«executionEnvironment»`:** software que hospeda a otros artefactos. FreeRTOS corre
  dentro de la Blue Pill y ejecuta `firmware.bin`.
- **Rutas de comunicación** con estereotipo del protocolo: `«SWD»` para programar, `«UART»`
  para el monitor serie, `«GPIO PA0»` para los datos del WS2812B.
- **`«build»`:** dependencia del artefacto `main.cpp` hacia `firmware.bin`, que PlatformIO
  genera con `pio run`.
- La resistencia de 330 Ω y el capacitor de 1000 µF van como notas en las rutas porque son
  componentes pasivos, no nodos.

## 4. Diagrama de componentes

![Diagrama de componentes](uml/02_componentes.svg)

- **Interfaces provistas** (círculo): cada librería ofrece una API. `IRtos`, `ILeds` e
  `IArduino` son nombres de modelado que agrupan las funciones listadas en las notas; no
  existen como tipos en el código.
- **Dependencias `«use»`** (línea punteada): la aplicación necesita las tres interfaces.
- FreeRTOS depende del núcleo para el **SysTick**, su reloj de 1 ms. FastLED depende de él para
  el **GPIO** y el **contador DWT** con el que mide el tiempo de cada bit.

## 5. Diagrama de clases

![Diagrama de clases](uml/03_clases.svg)

El código es procedural (C++ sin clases propias), así que se modela así:

- **`main.cpp` `«utility»`:** clase de utilidad, la forma UML de representar un módulo con
  variables globales y funciones libres.
- **`Anim`, `Selector`, `Blink` `«active»`:** clases activas, es decir, objetos con su propio
  hilo de control, que es lo que es una tarea de FreeRTOS. Sus atributos son las variables
  locales de cada función de tarea, que viven mientras la tarea exista. Prioridad, stack y
  periodo van en notas.
- **Relaciones:**
  - **Composición** `main.cpp ◆— 16 CRGB`: el arreglo `leds` pertenece al módulo y vive lo
    mismo que él.
  - **Composición** `main.cpp ◆— 1 EffectQueue`: `setup()` crea la cola y nunca se destruye.
  - **Agregación** `CFastLED ◇— 0..* CRGB`: `addLeds()` guarda un puntero a `leds` pero no es
    dueño del arreglo.
  - **Asociación dirigida** `Selector → EffectQueue` (escribe) y `Anim → EffectQueue` (lee): se
    comunican a través de la cola, no entre sí. Por eso no hay relación directa
    `Selector — Anim`.
  - **Dependencia `«create»`** de `main.cpp` hacia las tareas: `setup()` las crea con
    `xTaskCreate`.
  - **Dependencia `«use»`:** uso puntual sin guardar referencia (por ejemplo, `Anim` llama a
    `FastLED.show()`).

## 6. Diagrama de secuencia

![Diagrama de secuencia](uml/04_secuencia.svg)

- **Inicialización:** `setup()` configura FastLED, crea la cola y las tres tareas (mensajes
  `«create»`) y llama a `vTaskStartScheduler()`, que no regresa.
- **Ejecución concurrente:** fragmento **`par`** con tres operandos, uno por tarea, porque
  corren en paralelo bajo el planificador.
- **`loop`** indica el periodo de cada tarea. **`opt`** marca que `clear()` solo ocurre si llegó
  un efecto nuevo.
- `xQueueReceive(&fx, 0)` usa espera 0: `Anim` nunca se bloquea en la cola, solo en
  `vTaskDelayUntil`.

## 7. Diagrama de estados

![Diagrama de estados](uml/05_estados.svg)

- Modela el **efecto activo** dentro de `Anim`: tres estados que se recorren en ciclo.
- **Actividad `do /`:** lo que se calcula cada 20 ms mientras se está en ese estado.
- **Transiciones** `evento / acción`: el evento es recibir el siguiente efecto por la cola y la
  acción es `FastLED.clear()`.
- No hay estado final porque el firmware corre indefinidamente.

## 8. Diagrama de actividades

![Diagrama de actividades](uml/06_actividades.svg)

- Detalla un ciclo de `Anim`: revisar la cola, calcular el cuadro según `fx` (nodo
  **switch**), enviar a los LEDs y bloquearse 20 ms.
- El ciclo `repeat ... while (siempre)` es infinito, igual que el `for (;;)` del código.

## 9. Observaciones técnicas

- **Concurrencia:** `Anim` tiene prioridad 2 para que el refresco del anillo no se retrase si
  coincide en el mismo tick con otra tarea. `Selector` y `Blink` comparten prioridad 1.
- **Interrupciones:** `FastLED.show()` deshabilita interrupciones unos 0.5 ms. Al ser menos de
  un tick (1 ms), el SysTick se atiende tarde pero no se pierde (nota en el diagrama de
  secuencia).
- **Acceso a `Serial`:** solo `Selector` imprime, por eso no hace falta un mutex.

## 10. Supuestos y limitaciones del modelado

- `IRtos`, `ILeds` e `IArduino` son interfaces de modelado; en el código son funciones sueltas
  de cada librería.
- PlantUML no dibuja la notación de clase activa (barras dobles a los lados); se usa el
  estereotipo `«active»` en su lugar.
- En `CFastLED` solo se muestran las operaciones que usa este programa, no la API completa de
  FastLED.

## 11. Posibles mejoras

- **Diagrama de tiempos:** mostraría cómo el planificador reparte la CPU entre las tres tareas
  en una ventana de pocos milisegundos (por ejemplo, `Anim` corriendo 0.5 ms cada 20 ms).
- **Mutex para `Serial`:** si otra tarea empezara a imprimir, haría falta un
  `SemaphoreHandle_t` y el diagrama de clases tendría que incluirlo.

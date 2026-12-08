# Documentación UML - A1T4

Modelado del firmware de la práctica A1T4: animación en un anillo de 16 LEDs WS2812B con
FreeRTOS y FastLED sobre una Blue Pill (STM32F103C8).

Los diagramas están en PlantUML (`docs/uml/*.puml`) y cada uno tiene su imagen SVG generada.
Para regenerarlos: extensión *PlantUML* de VS Code (`Alt+D` para vista previa) o
`java -jar plantuml.jar docs/uml/*.puml`.

## 1. Análisis del sistema

| Elemento | Identificado en |
|---|---|
| Nodo de ejecución: Blue Pill | `platformio.ini` (`board = bluepill_f103c8`) |
| Dispositivo de salida: anillo WS2812B en PA0 | `LED_PIN`, `NUM_LEDS` en `main.cpp` |
| Tareas concurrentes: `Anim`, `Selector`, `Blink` | `xTaskCreate` en `setup()` |
| Comunicación entre tareas: cola de 1 elemento | `xQueueCreate(1, sizeof(uint8_t))` |
| Efectos: arcoíris, cometa, respiración | `enum { RAINBOW, COMET, BREATHE }` |
| Dependencias: FreeRTOS, FastLED, núcleo STM32duino | `lib_deps` y `#include` |

El firmware no recibe entradas: arranca, crea las tareas y corre indefinidamente. Sus salidas
son la animación del anillo, el LED PC13 de la placa y los mensajes del monitor serie.

## 2. Diagramas

| # | Diagrama | Qué responde |
|---|---|---|
| 0 | Casos de uso | ¿Qué obtiene cada actor del sistema? |
| 1 | Despliegue | ¿En qué hardware corre y cómo se conecta? |
| 2 | Componentes | ¿De qué módulos de software depende el firmware? |
| 3 | Clases | ¿Qué elementos tiene el programa y cómo se relacionan? |
| 4 | Secuencia | ¿En qué orden arranca y cómo colaboran las tareas? |
| 5 | Estados | ¿Cómo cambia el efecto activo? |
| 6 | Actividades | ¿Qué hace la tarea `Anim` en cada ciclo? |

## 3. Diagrama de casos de uso

![Diagrama de casos de uso](uml/00_casos_de_uso.svg)

- **Actores:** `Usuario` observa el anillo y el LED de la placa; `Desarrollador` además lee
  el monitor serie. La **generalización** `Desarrollador ─▷ Usuario` indica que el
  desarrollador puede hacer todo lo que hace el usuario.
- **Límite del sistema:** el rectángulo agrupa los casos que resuelve el firmware.
- **`«include»`:** ver la animación incluye siempre el cambio automático de efecto, que no
  tiene actor propio porque lo dispara la tarea `Selector` cada 10 s.
- Los casos son de observación porque el sistema no recibe órdenes; cada uno corresponde a
  una salida real del firmware (anillo, PC13, `Serial`).

## 4. Diagrama de despliegue

![Diagrama de despliegue](uml/01_despliegue.svg)

- **Nodos `«device»`:** hardware físico (PC, ST-Link, adaptador USB-serie, Blue Pill, anillo,
  fuente).
- **Nodo `«executionEnvironment»`:** PlatformIO dentro de la PC, donde está el artefacto
  `main.cpp «source»`.
- **Artefacto `firmware.bin «executable»`** desplegado en la Blue Pill. FreeRTOS no se dibuja
  como entorno de ejecución porque se enlaza estáticamente dentro de la misma imagen (nota del
  artefacto).
- **`«derive»`:** `firmware.bin` se obtiene de `main.cpp` al compilar con `pio run`.
- **Rutas de comunicación** con estereotipo del protocolo: `«SWD»` para programar, `«UART»`
  para el monitor serie, `«GPIO»` para los datos del WS2812B, `«5 V»` y `«GND común»` para la
  alimentación.
- La resistencia de 330 Ω y el capacitor de 1000 µF van en las etiquetas de las rutas porque
  son componentes pasivos, no nodos.

## 5. Diagrama de componentes

![Diagrama de componentes](uml/02_componentes.svg)

- **Interfaces provistas** (círculo): cada librería ofrece una API. `IRtos`, `ILeds` e
  `IArduino` son nombres de modelado que agrupan las funciones listadas en las notas; no
  existen como tipos en el código.
- **Dependencias `«use»`** (línea punteada): la aplicación necesita las tres interfaces.
- FreeRTOS depende del núcleo para el **SysTick**, su reloj de 1 ms. FastLED depende de él para
  el **GPIO** y el **contador DWT** con el que mide el tiempo de cada bit.

## 6. Diagrama de clases

![Diagrama de clases](uml/03_clases.svg)

El código es procedural (C++ sin clases propias), así que se modela así:

- **`main.cpp` `«utility»`:** la forma UML de representar un módulo con variables globales y
  funciones libres.
- **`Anim`, `Selector`, `Blink` `«active»`:** clases activas, objetos con su propio hilo de
  control, que es lo que es una tarea de FreeRTOS. Sus atributos son las variables locales de
  cada función de tarea, con su valor inicial. Prioridad, stack y periodo van en notas como
  restricciones `{...}`.
- **`Queue` `«FreeRTOS»`:** la cola del kernel, con `uxLength = 1` y `uxItemSize = 1` (un
  `uint8_t`).
- **Relaciones:**
  - **Composición** `main.cpp ◆— 16 CRGB` (`leds`) y `main.cpp ◆— 1 Queue` (`effectQueue`):
    se crean al arrancar y viven mientras el programa exista.
  - **Agregación** `CFastLED ◇— 0..* CRGB`: `addLeds()` guarda un puntero a `leds` pero no es
    dueño del arreglo.
  - **Asociación dirigida** `Selector → Queue` (escribe) y `Anim → Queue` (lee): se comunican
    solo a través de la cola, por eso no hay relación directa `Selector — Anim`.
  - **Dependencia `«create»`** de `main.cpp` hacia las tareas (`xTaskCreate` en `setup()`).
  - **Dependencia `«use»`:** uso puntual sin guardar referencia (por ejemplo, `Anim` llama a
    `FastLED.show()`).

## 7. Diagrama de secuencia

![Diagrama de secuencia](uml/04_secuencia.svg)

- Las líneas de vida siguen la forma `nombre : Tipo` (`anim : Anim`, `effectQueue : Queue`,
  `Serial : HardwareSerial`, `PC13 : GPIO`).
- **Inicialización:** `setup()` configura FastLED, crea la cola y las tres tareas (mensajes
  `«create»`) y llama a `vTaskStartScheduler()`, que no regresa.
- **Ejecución concurrente:** fragmento **`par`** con tres operandos, uno por tarea.
- **`loop`** indica el periodo de cada tarea. **`opt`** marca que `clear()` solo ocurre si
  `xQueueReceive` devolvió `pdTRUE`.
- `Selector` imprime en `Serial` y `Blink` escribe en `PC13`: las salidas del sistema aparecen
  como líneas de vida propias.
- `xQueueReceive(&fx, 0)` usa espera 0: `Anim` nunca se bloquea en la cola, solo en
  `vTaskDelayUntil`.

## 8. Diagrama de estados

![Diagrama de estados](uml/05_estados.svg)

- Modela el **efecto activo** dentro de `Anim`: tres estados que se recorren en ciclo.
- **Actividad `do /`:** lo que se calcula cada 20 ms mientras se está en ese estado.
- **Transiciones** con la forma UML `disparador [guarda] / efecto`:
  `efectoRecibido(fx) [fx == COMET] / FastLED.clear()`. El disparador ocurre cuando
  `xQueueReceive` devuelve `pdTRUE`.
- No hay estado final porque el firmware corre indefinidamente.

## 9. Diagrama de actividades

![Diagrama de actividades](uml/06_actividades.svg)

- Detalla un ciclo de `Anim`: revisar la cola, calcular el cuadro según `fx`, enviar a los
  LEDs y bloquearse 20 ms.
- Todas las salidas de los nodos de decisión llevan **guarda** entre corchetes
  (`[pdTRUE]`/`[pdFALSE]`, `[RAINBOW]`, `[pos == 0 o pos == 15]`/`[en otro caso]`).
- El ciclo se repite mientras `[planificador activo]`; el nodo final existe por completitud
  del diagrama, pero en este firmware nunca se alcanza (nota), igual que el `for (;;)` del
  código.

## 10. Observaciones técnicas

- **Concurrencia:** `Anim` tiene prioridad 2 para que el refresco del anillo no se retrase si
  coincide en el mismo tick con otra tarea. `Selector` y `Blink` comparten prioridad 1.
- **Interrupciones:** `FastLED.show()` deshabilita interrupciones unos 0.5 ms. Al ser menos de
  un tick (1 ms), el SysTick se atiende tarde pero no se pierde (nota en el diagrama de
  secuencia).
- **Acceso a `Serial`:** solo `Selector` imprime, por eso no hace falta un mutex.

## 11. Supuestos y limitaciones del modelado

- `IRtos`, `ILeds` e `IArduino` son interfaces de modelado; en el código son funciones sueltas
  de cada librería.
- PlantUML no dibuja la notación de clase activa (barras dobles a los lados); se usa el
  estereotipo `«active»` en su lugar.
- En `CFastLED` y `Queue` solo se muestran las operaciones que usa este programa.

## 12. Posibles mejoras

- **Diagrama de tiempos:** mostraría cómo el planificador reparte la CPU entre las tres tareas
  en una ventana de pocos milisegundos (por ejemplo, `Anim` corriendo 0.5 ms cada 20 ms).
- **Mutex para `Serial`:** si otra tarea empezara a imprimir, haría falta un
  `SemaphoreHandle_t` y el diagrama de clases tendría que incluirlo.

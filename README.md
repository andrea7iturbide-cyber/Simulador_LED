# A1T4: Ambientes de programación usando un RTOS

Animación en un anillo de 16 LEDs WS2812B con FreeRTOS sobre una Blue Pill (STM32F103C8),
programada en C++ con PlatformIO y el framework Arduino (STM32duino).

## Funcionamiento

| Tarea | Prioridad | Periodo | Función |
|---|---|---|---|
| `Anim` | 2 | 20 ms (`vTaskDelayUntil`) | Dibuja el efecto activo y llama a `FastLED.show()` |
| `Selector` | 1 | 10 s (`vTaskDelay`) | Pasa al siguiente efecto y lo manda por la cola; imprime el cambio por Serial |
| `Blink` | 1 | 250 ms on / 750 ms off (`vTaskDelay`) | Parpadea el LED de la tarjeta (PC13) |

Efectos, en este orden: **arcoíris** en movimiento, **cometa** con estela y **respiración**.

**Cambio de efecto con una cola.** `Selector` escribe el número de efecto en una cola de un
elemento con `xQueueOverwrite`; `Anim` la lee con `xQueueReceive(..., 0)`, sin bloquearse, en
cada cuadro. Se eligió una cola en lugar de una variable global porque FreeRTOS hace la
transferencia de forma segura entre tareas, sin necesidad de deshabilitar interrupciones ni
usar un mutex.

**Brillo y corriente.** Cada LED a blanco pleno consume ~60 mA (16 LEDs ≈ 960 mA). El brillo
global es 150/255 y además `FastLED.setMaxPowerInVoltsAndMilliamps(5, 500)` reduce el brillo
de cada cuadro para no pedir más de 500 mA. Ajustar `MAX_MA` a la capacidad real de la fuente.

### FreeRTOS y FastLED

- **Interrupciones.** Para generar la señal del WS2812B (bits de 1.25 µs) FastLED deshabilita
  las interrupciones durante `show()`: unos 0.5 ms con 16 LEDs. Es menos que un tick de
  FreeRTOS (1 ms), así que el SysTick queda pendiente y se atiende al terminar; no se pierden
  ticks. Con tiras de más de ~30 LEDs el bloqueo supera 1 ms y el reloj del RTOS se atrasa.
- **Una sola tarea toca los LEDs.** FastLED no es seguro entre hilos; por eso solo `Anim` llama
  a `show()` y las demás tareas se comunican con ella por la cola.
- **Versión de FastLED.** La versión más reciente (3.10.10) no compila con STM32duino FreeRTOS:
  incluye su propio código de mutex para otra versión de la API CMSIS-RTOS
  (`'osMutexDef_t' has no member named 'mutex'`) y además marca PA0 como pin inválido. Por eso
  `platformio.ini` fija FastLED 3.9.20, la última versión que compila con esta combinación.

## Materiales

- Blue Pill STM32F103C8T6
- Anillo o tira WS2812B de 16 LEDs
- Programador ST-Link V2
- Fuente de 5 V externa (≥ 1 A) para los LEDs
- Resistencia de 330 Ω y capacitor electrolítico de 1000 µF / 6.3 V o más
- Adaptador USB-serie de 3.3 V (CP2102, CH340) para ver el monitor serie

## Conexiones

```
 Fuente 5 V externa                       Anillo WS2812B (16 LEDs)
   +5V ───────┬──────────────────────────── VCC
              │ +
             === 1000 µF
              │ -
   GND ───────┴──────┬───────────────────── GND
                     │
 Blue Pill           │  (tierra común)
   GND ──────────────┘
   PA0 ───── [330 Ω] ────────────────────── DIN
   PC13      LED de la tarjeta (activo en bajo)

 Adaptador USB-serie        Blue Pill
   RX  ──────────────────── PA9  (TX1)
   TX  ──────────────────── PA10 (RX1)
   GND ──────────────────── GND

 ST-Link V2                 Blue Pill (cabecera SWD)
   3.3V  ────────────────── 3.3
   SWDIO ────────────────── DIO
   SWCLK ────────────────── DCLK
   GND   ────────────────── GND
```

Precauciones:

- **Tierra común.** La GND de la fuente de 5 V y la de la Blue Pill deben estar unidas; sin
  ella la señal de datos no tiene referencia.
- **Resistencia de 330 Ω** en DIN, lo más cerca posible del primer LED: amortigua reflexiones
  y protege la entrada.
- **Capacitor de 1000 µF** entre VCC y GND del anillo: absorbe el pico de corriente al encender.
- **Niveles lógicos.** La Blue Pill da 3.3 V y el WS2812B a 5 V pide ≥ 3.5 V para un "1". Suele
  funcionar, pero si hay parpadeos raros usar un convertidor de nivel (74AHCT125).
- **No alimentar los LEDs desde la Blue Pill.** Su regulador y el USB no soportan esa corriente.

## Instalación del entorno

1. Instalar [Visual Studio Code](https://code.visualstudio.com/).
2. En VS Code, panel de extensiones (`Ctrl+Shift+X`), buscar **PlatformIO IDE** e instalarla.
   Reiniciar VS Code cuando lo pida.
3. Para crear un proyecto desde cero: icono de PlatformIO → *Create New Project* → Board:
   **BluePill F103C8 (Generic)**, Framework: **Arduino**. Las librerías se instalan solas al
   compilar porque están en `lib_deps` de `platformio.ini`.

## Compilar, subir y monitor serie

En la barra inferior de PlatformIO, o desde la terminal de PlatformIO:

| Acción | Botón | Comando |
|---|---|---|
| Compilar | ✓ (Build) | `pio run` |
| Subir con ST-Link | → (Upload) | `pio run -t upload` |
| Monitor serie (115200) | enchufe (Serial Monitor) | `pio device monitor` |

Para subir, el jumper BOOT0 de la Blue Pill debe estar en 0. Salida esperada en el monitor:

```
A1T4 iniciando. Efecto: arcoiris
[10001 ms] efecto: cometa | heap libre: ... bytes
[20001 ms] efecto: respiracion | heap libre: ... bytes
```

## Simulación en Wokwi

El circuito está en `diagram.json` y `wokwi.toml` apunta al firmware compilado. Con la
extensión *Wokwi Simulator* para VS Code: compilar y luego `F1` → `Wokwi: Start Simulator`.

> **Limitación del simulador:** en la Blue Pill de Wokwi (Wokwi Simulation API
> 1.0.0-20261126) FreeRTOS no logra arrancar la primera tarea, así que el anillo se queda
> apagado. Solo aparece el mensaje inicial de `setup()`.
>
> Se diagnosticó con mensajes escritos directo al USART1 justo después de
> `vTaskStartScheduler()`:
>
> - La tabla de vectores del firmware es correcta: SVC, PendSV y SysTick apuntan a los
>   manejadores de FreeRTOS y la pila inicial es `0x20005000`.
> - El arranque de la primera tarea es el código estándar del port ARM_CM3 de FreeRTOS:
>   `SVC_Handler` carga la pila de la tarea en PSP y hace el retorno de excepción.
> - En Wokwi, después de ese salto el procesador queda en modo hilo usando MSP (`CONTROL = 0`),
>   con `PSP = 0xfffffffc`, y ejecuta desde la dirección `0xa5a5a5a5`. Ese valor es el patrón
>   con el que FreeRTOS llena la pila de una tarea nueva, así que el simulador tomó la
>   dirección de retorno de un lugar equivocado.
>
> Pasa igual con FastLED y con Adafruit NeoPixel, así que no depende de la librería de LEDs.
> El mismo firmware corre en una Blue Pill física.

## Documentación UML

Diagramas de casos de uso, despliegue, componentes, clases, secuencia, estados y actividades en
[docs/UML.md](docs/UML.md). Para dibujarlos a mano en una herramienta UML, la lista de
elementos y relaciones de cada uno está en [docs/ESQUEMA_UML.md](docs/ESQUEMA_UML.md).

## Estructura del proyecto

```
Proyecto_RTOS_LED/
├── src/
│   └── main.cpp        Programa: tareas, cola y efectos
├── docs/
│   ├── UML.md          Documentación UML
│   ├── ESQUEMA_UML.md  Elementos y relaciones para dibujar los diagramas
│   └── uml/            Diagramas PlantUML (.puml) e imágenes (.svg)
├── include/            Cabeceras propias (vacío)
├── lib/                Librerías propias (vacío)
├── test/               Pruebas (vacío)
├── platformio.ini      Tarjeta, framework, librerías y opciones de subida
├── diagram.json        Circuito para Wokwi
├── wokwi.toml          Configuración de Wokwi
├── .gitignore
└── README.md
```

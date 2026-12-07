# A1T4: Ambientes de programación usando un RTOS

Dos tareas concurrentes con FreeRTOS en una Blue Pill (STM32F103C8):

| Tarea | Prioridad | Periodo | Función |
|---|---|---|---|
| `LedAnim` | 2 | 50 ms (`vTaskDelayUntil`) | Animación tipo cometa en anillo de 16 LEDs WS2812B |
| `Heartbeat` | 1 | 250 ms encendido / 750 ms apagado | Parpadeo del LED integrado (PC13) |

## Por qué Blue Pill y no Nucleo C031C6

La práctica planteaba la Nucleo C031C6 con FastLED. FastLED no reconoce la familia STM32C0
(probado con 3.9.20, 3.10.3 y 3.10.10: `This platform isn't recognized by FastLED`), así que se
cambió a la STM32F103C8, que FastLED soporta y Wokwi simula.

## Requisitos

- VS Code con PlatformIO IDE y la extensión Wokwi Simulator (licencia gratuita activada).
- Librerías (las instala PlatformIO): `stm32duino/STM32duino FreeRTOS @ 10.3.3`, `fastled/FastLED @ 3.9.20`.

## Compilar y simular

1. `pio run` (o el botón Build de PlatformIO).
2. `F1` → `Wokwi: Start Simulator`. Wokwi carga `.pio/build/bluepill_f103c8/firmware.bin`.

## Conexiones

| Blue Pill | Anillo WS2812B | Nota |
|---|---|---|
| PA0 | DIN | Con resistencia serie de 330–470 Ω en hardware real |
| 5V | VCC | En hardware real, fuente externa de 5 V para el anillo |
| GND | GND | Tierra común obligatoria |
| PC13 | — | LED integrado, activo en bajo |
| PA9 / PA10 | — | Serial (USART1) a 115200 baudios |

## Precauciones eléctricas (montaje físico)

- **Niveles lógicos:** el STM32 entrega 3.3 V y el WS2812B alimentado a 5 V espera un nivel alto
  ≥ 0.7·VDD = 3.5 V. Suele funcionar, pero no está garantizado. Usar un convertidor de nivel
  (74AHCT125 o 74HCT245) o alimentar el primer LED a ~4.3 V con un diodo en serie.
- **Resistencia en DIN:** 330–470 Ω lo más cerca posible del primer LED, para amortiguar
  reflexiones y proteger la entrada.
- **Capacitor de desacoplo:** 1000 µF / 6.3 V o más entre VCC y GND del anillo, para absorber el
  pico de corriente al encender.
- **Tierra común:** la GND de la fuente del anillo y la de la Blue Pill deben unirse; sin ella la
  señal de datos no tiene referencia.
- **Consumo:** cada LED consume hasta ~60 mA a blanco pleno (16 LEDs ≈ 960 mA). El regulador ni
  el USB de la Blue Pill lo soportan; el brillo está limitado a 150/255 en el código.

/*
 * A1T4 - Ambientes de programacion usando un RTOS
 * Teoria y Practica del IoT de Sistemas Embebidos
 *
 * Blue Pill (STM32F103C8) + FreeRTOS + FastLED sobre un anillo de 16 LEDs WS2812B.
 *
 * Tareas:
 *   Anim     (prioridad 2): dibuja el efecto activo cada 20 ms.
 *   Selector (prioridad 1): cada 10 s elige el siguiente efecto y lo manda por una cola.
 *   Blink    (prioridad 1): parpadea el LED de la tarjeta (PC13) como senal de vida.
 *
 * Comunicacion entre tareas: una cola de 1 elemento (effectQueue). El Selector escribe
 * con xQueueOverwrite y la tarea Anim lee sin bloquearse. Se eligio cola y no una
 * variable global porque FreeRTOS garantiza que la lectura/escritura es atomica y no
 * hace falta proteger nada a mano.
 *
 * Con el entorno "wokwi" (SIM_NEOPIXEL) FastLED solo calcula los colores y Adafruit
 * NeoPixel los transmite; ver README, seccion "Simulacion en Wokwi".
 */

#include <Arduino.h>
// STM32FreeRTOS va antes que cualquier libreria que use el planificador.
#include <STM32FreeRTOS.h>
#include <FastLED.h>
#ifdef SIM_NEOPIXEL
#include <Adafruit_NeoPixel.h>
#endif

#define LED_PIN     PA0
#define NUM_LEDS    16
#define BRIGHTNESS  150     // 0-255
#define MAX_MA      500     // corriente maxima que se le permite pedir a la fuente de la tira
#define EFFECT_MS   10000   // tiempo que dura cada efecto

enum : uint8_t { RAINBOW, COMET, BREATHE, NUM_EFFECTS };
const char *const effectNames[] = {"arcoiris", "cometa", "respiracion"};

CRGB leds[NUM_LEDS];
QueueHandle_t effectQueue;

#ifdef SIM_NEOPIXEL
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
#endif

// FastLED apaga las interrupciones mientras transmite (~0.5 ms para 16 LEDs) porque el
// WS2812B exige tiempos de 0.4/0.8 us. Es menos que un tick de FreeRTOS (1 ms), asi
// que la interrupcion del SysTick solo se atiende tarde, no se pierde.
void showLeds() {
#ifdef SIM_NEOPIXEL
  for (int i = 0; i < NUM_LEDS; i++)
    strip.setPixelColor(i, leds[i].r, leds[i].g, leds[i].b);
  strip.show();
#else
  FastLED.show();
#endif
}

void taskAnim(void *) {
  uint8_t fx = RAINBOW;
  uint8_t hue = 0;
  uint8_t step = 0;
  int8_t pos = 0;
  int8_t dir = 1;
  TickType_t last = xTaskGetTickCount();

  for (;;) {
    // Timeout 0: si no llego un efecto nuevo, se sigue con el actual sin esperar.
    if (xQueueReceive(effectQueue, &fx, 0) == pdTRUE)
      fill_solid(leds, NUM_LEDS, CRGB::Black);

    switch (fx) {
      case RAINBOW:
        fill_rainbow(leds, NUM_LEDS, hue, 256 / NUM_LEDS);
        hue += 2;
        break;

      case COMET:
        fadeToBlackBy(leds, NUM_LEDS, 50);   // la estela se apaga poco a poco
        leds[pos] = CHSV(hue, 255, 255);
        pos += dir;
        if (pos == 0 || pos == NUM_LEDS - 1)
          dir = -dir;
        hue += 5;
        break;

      case BREATHE:
        // quadwave8 convierte la rampa 0-255 en una curva suave de subida y bajada.
        fill_solid(leds, NUM_LEDS, CHSV(hue, 255, quadwave8(step)));
        step += 3;
        if (step == 0)   // cambia de color al terminar cada respiracion
          hue += 40;
        break;
    }

    showLeds();

    // vTaskDelayUntil mantiene el periodo exacto de 20 ms aunque show() tarde.
    vTaskDelayUntil(&last, pdMS_TO_TICKS(20));
  }
}

void taskSelector(void *) {
  uint8_t fx = RAINBOW;

  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(EFFECT_MS));
    fx = (fx + 1) % NUM_EFFECTS;
    xQueueOverwrite(effectQueue, &fx);
    // Solo esta tarea usa Serial, por eso no necesita mutex.
    Serial.printf("[%lu ms] efecto: %s | heap libre: %u bytes\n",
                  millis(), effectNames[fx], xPortGetFreeHeapSize());
  }
}

// El LED de PC13 en la Blue Pill es activo en bajo: LOW lo enciende.
void taskBlink(void *) {
  for (;;) {
    digitalWrite(LED_BUILTIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(250));
    digitalWrite(LED_BUILTIN, HIGH);
    vTaskDelay(pdMS_TO_TICKS(750));
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);

#ifdef SIM_NEOPIXEL
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.show();
#else
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  // Ademas del brillo fijo, FastLED baja el brillo en cada show() si el color pedido
  // superaria MAX_MA a 5 V (cada LED a blanco pleno consume ~60 mA).
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MA);
  FastLED.clear(true);
#endif

  effectQueue = xQueueCreate(1, sizeof(uint8_t));

  // Stack en palabras de 32 bits.
  xTaskCreate(taskAnim, "Anim", 256, NULL, 2, NULL);
  xTaskCreate(taskSelector, "Selector", 256, NULL, 1, NULL);
  xTaskCreate(taskBlink, "Blink", 128, NULL, 1, NULL);

  Serial.printf("A1T4 iniciando. Efecto: %s\n", effectNames[RAINBOW]);
  vTaskStartScheduler();
}

// No se ejecuta: vTaskStartScheduler() no regresa.
void loop() {}

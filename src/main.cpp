#include <Arduino.h>
#include <STM32FreeRTOS.h>
#include <FastLED.h>

#define LED_STRIP_PIN PA0
#define NUM_LEDS      16
#define BRIGHTNESS    150

CRGB leds[NUM_LEDS];

void taskLedAnim(void *pvParameters) {
  (void)pvParameters;
  uint8_t hue = 0;
  int8_t dir = 1;
  int8_t pos = 0;
  TickType_t last = xTaskGetTickCount();

  for (;;) {
    fadeToBlackBy(leds, NUM_LEDS, 50);
    leds[pos] = CHSV(hue, 255, 255);

    // Sección crítica: evita que el SysTick de FreeRTOS interrumpa
    // la señal de 800 kHz del protocolo WS2812B
    taskENTER_CRITICAL();
    FastLED.show();
    taskEXIT_CRITICAL();

    pos += dir;
    if (pos >= NUM_LEDS - 1) { pos = NUM_LEDS - 1; dir = -1; }
    else if (pos <= 0)       { pos = 0;            dir = 1;  }
    hue += 5;

    vTaskDelayUntil(&last, pdMS_TO_TICKS(50));
  }
}

void taskHeartbeat(void *pvParameters) {
  (void)pvParameters;
  TickType_t last = xTaskGetTickCount();

  for (;;) {
    digitalWrite(PC13, LOW);
    vTaskDelayUntil(&last, pdMS_TO_TICKS(250));
    digitalWrite(PC13, HIGH);
    vTaskDelayUntil(&last, pdMS_TO_TICKS(750));

    Serial.print("Tick RTOS: ");
    Serial.print(xTaskGetTickCount());
    Serial.print(" ms | Stack libre: ");
    Serial.println(uxTaskGetStackHighWaterMark(NULL));
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PC13, OUTPUT);

  // Habilita y verifica el contador de ciclos DWT del Cortex-M3 usado por FastLED
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  uint32_t c0 = DWT->CYCCNT;
  delayMicroseconds(100);
  uint32_t c1 = DWT->CYCCNT;
  DWT->CYCCNT = 4;
  uint32_t c2 = DWT->CYCCNT;
  Serial.printf("DWT: 100us = %lu ciclos (esperado ~7200) | tras escribir 4 = %lu | SystemCoreClock = %lu\n",
                c1 - c0, c2, SystemCoreClock);

  FastLED.addLeds<WS2812B, LED_STRIP_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.clear(true);

  xTaskCreate(taskLedAnim,   "LedAnim",   384, NULL, 2, NULL);
  xTaskCreate(taskHeartbeat, "Heartbeat", 192, NULL, 1, NULL);

  Serial.println("A1T4: iniciando planificador FreeRTOS");
  vTaskStartScheduler();
}

void loop() {}

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <queue.h>

#define RGB_PIN 48
#define BOOT_BUTTON_PIN 0
#define SDA_PIN 9
#define SCL_PIN 8
#define QUEUE_SIZE 10 // how many items it can hold

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

struct QueueItem {
    int value;
};

QueueHandle_t messageQueue;

SemaphoreHandle_t displayMutex;

volatile bool buttonPressed = false;
volatile unsigned int counter = 0;

void IRAM_ATTR onBootButtonPress() {
    buttonPressed = true;
    QueueItem item = {.value = counter++};
    xQueueSendFromISR(messageQueue, &item, 0);
}

void normalDisplay(int step) {
    u8g2.clearBuffer();
    if (step == 0) {
        u8g2.setFont(u8g2_font_ncenB08_tr);
        u8g2.drawStr(0, 15, "Hello from PlatformIO!");
    } else {
        u8g2.drawFrame(10, 30, 40, 20);
        u8g2.drawDisc(90, 40, 10);
    }
    u8g2.sendBuffer();
}

void buttonInterruptDisplay(int value) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(0, 25, "Button!");
    u8g2.setFont(u8g2_font_ncenB08_tr);
    u8g2.setCursor(0, 45);
    u8g2.print("BOOT pressed ");
    u8g2.print(value);
    u8g2.print(" times.");
    u8g2.sendBuffer();
}

void screenTask(void* parameter) {
    const int CYCLE_TIME = 1000;
    int step = 0;
    for (;;) {
        if (xSemaphoreTake(displayMutex, portMAX_DELAY) == pdTRUE) {
            normalDisplay(step);
            xSemaphoreGive(displayMutex);
        }
        step ^= 1;
        vTaskDelay(pdMS_TO_TICKS(CYCLE_TIME));
    }
}

void buttonTask(void* parameter) {
    const int DISPLAY_LENGTH = 2000;
    for (;;) {
        QueueItem item = {};
        if (xQueueReceive(messageQueue, &item, portMAX_DELAY) == pdTRUE) {
            if (xSemaphoreTake(displayMutex, portMAX_DELAY) == pdTRUE) {
                buttonInterruptDisplay(item.value);
                vTaskDelay(pdMS_TO_TICKS(DISPLAY_LENGTH));
                xSemaphoreGive(displayMutex);
                buttonPressed = false;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void ledTask(void* parameter) {
    const int LED_STRENGTH = 1;
    const int CYCLE_TIME = 100;
    for (;;) {
        rgbLedWrite(RGB_PIN, LED_STRENGTH, 0, 0);
        vTaskDelay(pdMS_TO_TICKS(CYCLE_TIME));
        rgbLedWrite(RGB_PIN, 0, LED_STRENGTH, 0);
        vTaskDelay(pdMS_TO_TICKS(CYCLE_TIME));
        rgbLedWrite(RGB_PIN, 0, 0, LED_STRENGTH);
        vTaskDelay(pdMS_TO_TICKS(CYCLE_TIME));
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);

    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(BOOT_BUTTON_PIN), onBootButtonPress, FALLING);

    Wire.begin(SDA_PIN, SCL_PIN);
    u8g2.begin();

    displayMutex = xSemaphoreCreateMutex();
    if (displayMutex == NULL) {
        Serial.println("Failed to create mutex!");
        for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
    }

    messageQueue = xQueueCreate(
        QUEUE_SIZE,
        sizeof(QueueItem)
    );

    xTaskCreatePinnedToCore(screenTask, "ScreenTask", 4096, NULL, 1, NULL, tskNO_AFFINITY);
    xTaskCreatePinnedToCore(ledTask, "LedTask", 4096, NULL, 1, NULL, tskNO_AFFINITY);
    xTaskCreatePinnedToCore(buttonTask, "ButtonTask", 4096, NULL, 1, NULL, tskNO_AFFINITY);

    Serial.println("Tasks started.");
}

void loop() { 

}

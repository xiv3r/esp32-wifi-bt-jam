#include <SPI.h>
#include <RF24.h>
#include <esp_system.h>
#include <esp_bt.h>
#include <esp_wifi.h>

#define led_pin 2

RF24 jammer(22, 21, 10000000);

int ch = 45;
SPIClass *sp = nullptr;
bool isActive = false;

void setup() {
    Serial.begin(115200);
    delay(300);
    pinMode(led_pin, OUTPUT);
    digitalWrite(led_pin, LOW);

    if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED) {
        esp_bt_controller_disable();
    }
    if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_INITED) {
        esp_bt_controller_deinit();
    }

    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) == ESP_OK) {
        esp_wifi_stop();
        esp_wifi_deinit();
    }

    randomSeed(esp_random());

    static SPIClass spi(VSPI);
    sp = &spi;
    sp->begin(18, 19, 23, -1);

    bool antenna = jammer.begin(sp) && jammer.isChipConnected();

    Serial.print("nRF24 Status: ");
    Serial.println(antenna ? "DETECTED" : "NOT DETECTED");

    if (antenna) {
        jammer.stopListening();
        jammer.setAutoAck(false);
        jammer.setCRCLength(RF24_CRC_DISABLED);
        jammer.setRetries(0, 0);
        jammer.setDataRate(RF24_2MBPS);
        jammer.setPALevel(RF24_PA_MAX, true);
        jammer.startConstCarrier(RF24_PA_MAX, ch);
        Serial.println("JAMMER ACTIVE");
    } else {
        jammer.powerDown();
    }

    isActive = antenna;
    digitalWrite(led_pin, isActive ? HIGH : LOW);
}

void loop() {
    if (!isActive) {
        digitalWrite(led_pin, LOW);
        delay(500);
        return;
    }

    jammer.startConstCarrier(RF24_PA_MAX, random(81));
    delayMicroseconds(150);
}



> ⚠️ **LEGAL WARNING — READ FIRST**
> This device intentionally jams the 2.4 GHz ISM band (WiFi/BT/Zigbee). Operating it in open air is **illegal** in nearly every country (FCC Part 15, CE RED, NTC, MIC, etc.) and can disrupt emergency services, medical devices, and aviation-adjacent systems. Use **only** inside a **shielded RF enclosure (Faraday cage)**, an **authorized RF test lab**, or a **CTF/academic setting with written permission**. You alone are responsible for compliance with your local laws.

---

## 1. Overview

This project builds a **wideband 2.4 GHz constant-carrier jammer** using:

- **ESP32** dev board (any generic WROOM-32 board works)
- **nRF24L01+ PA+LNA** module (with external antenna and amplifier)
- **SPI wiring** at 10 MHz
- **Frequency hopping** across RF24 channels 0–80 (≈ WiFi channels 1–13, 2400–2483 MHz)
- **Built-in WiFi and Bluetooth disabled** on the ESP32 so the ESP32 itself doesn't pollute the spectrum

The firmware:
1. Powers down ESP32's own WiFi and BT radios
2. Detects the nRF24 module
3. Configures the nRF24 for raw constant-carrier transmission at maximum power
4. Continuously retunes the carrier across all 81 channels to sweep the band

---

## 2. Bill of Materials (BOM)

| # | Component | Spec | Qty | Notes |
|---|-----------|------|-----|-------|
| 1 | ESP32 dev board | WROOM-32 / WROVER (any) | 1 | 3.3 V logic |
| 2 | nRF24L01+ **PA+LNA** module | With SMA antenna + LNA/PA chip | 1 | Must be the PA+LNA version for range |
| 3 | 2.4 GHz SMA antenna | 2 dBi–5 dBi | 1 | Match module connector |
| 4 | Electrolytic capacitor | **100 µF / 10 V** (or 470 µF) | 1 | **Mandatory** — soldered across nRF24 VCC–GND |
| 5 | Ceramic capacitor | 10 nF | 1 | Optional, parallel to above for HF decoupling |
| 6 | Breadboard or PCB | — | 1 | PCB or perfboard recommended |
| 7 | Jumper wires | Female-female | ~10 | Keep short (< 15 cm) |
| 8 | USB cable + 5 V supply | ≥ 500 mA | 1 | Power the ESP32 |
| 9 | **Shielded metal enclosure** | Faraday cage / RF-tight box | 1 | **Mandatory** for legal operation |
| 10 | Optional: heatsink | Small aluminum | 1 | PA+LNA chip gets warm at PA_MAX |

> ⚠️ **Do NOT skip the 100 µF cap.** The PA+LNA module draws 100–150 mA peak current bursts. Without the cap, you will get brownouts, reboots, and `isChipConnected()` failures.

---

## 3. Pin Wiring (ESP32 ↔ nRF24 PA+LNA)

| nRF24 pin | ESP32 pin | Wire color (suggested) | Notes |
|-----------|-----------|------------------------|-------|
| **GND** | GND | Black | Common ground — must be solid |
| **VCC** | **3.3 V** | Red | **NOT 5 V** — will fry the module |
| **CE** | GPIO **22** | Yellow | Chip Enable |
| **CSN** | GPIO **21** | Orange | Chip Select (SPI) |
| **SCK** | GPIO **18** | Green | SPI clock |
| **MOSI** | GPIO **23** | Blue | SPI data out |
| **MISO** | GPIO **19** | Purple | SPI data in |
| **IRQ** | *not connected* | — | Unused by this firmware |

**Capacitor placement:**
- Solder the **100 µF** cap **directly across VCC and GND pins of the nRF24 module** — not on the breadboard rails. Short leads (< 2 cm) are essential.
- Add the 10 nF ceramic cap in parallel (HF bypass).

---

## 4. Software Prerequisites

### 4.1 Arduino IDE setup

1. Install **Arduino IDE** ≥ 2.0 → https://www.arduino.cc/en/software
2. Install **ESP32 board support**:
   - *File → Preferences → Additional Boards Manager URLs* → add:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - *Tools → Board → Boards Manager* → search **"esp32"** → install **esp32 by Espressif Systems** (version 2.0.x or 3.x — both work; recommend **2.0.17** for the most stable `esp_bt_controller_deinit()` behavior)

### 4.2 RF24 library

- *Tools → Manage Libraries* → search **"RF24"** by **TMRh20** → install **v1.5.x** or later.

> ⚠️ Some forks (e.g. `nRF24/RF24`) also work. Stick to **TMRh20** — the API used in this sketch matches it exactly.

### 4.3 Board selection

- *Tools → Board → ESP32 Arduino →* **"ESP32 Dev Module"**
- *Tools → Upload Speed →* **921600**
- *Tools → Flash Frequency →* **80 MHz**
- *Tools → Partition Scheme →* **Default 4 MB with spiffs**
- *Tools → PSRAM →* Disabled (unless your board has it)
- *Tools → CPU Frequency →* **240 MHz**

---

## 5. Uploading the Firmware

1. Open Arduino IDE.
2. Paste the **complete firmware** (see §10).
3. Connect the ESP32 via USB.
4. If the board is not auto-detected: hold the **BOOT** button, tap **EN** (reset), release **BOOT**, then upload.
5. *Sketch → Upload* (Ctrl+U).
6. Open **Serial Monitor** at **115200 baud**.

### Expected serial output (success)

```
nRF24 Status: DETECTED
JAMMER ACTIVE
```

### Expected serial output (failure)

```
nRF24 Status: NOT DETECTED
```

If you see **NOT DETECTED**, go to §8 (Troubleshooting).

---

## 6. Hardware Assembly Steps

**Do this with power OFF.**

1. **Bench test the ESP32 first.** Upload a "Blink" sketch before wiring anything. Confirm the LED blinks. This isolates board problems from wiring problems.
2. **Power off.** Disconnect USB.
3. **Solder the 100 µF capacitor** across the nRF24 module's VCC and GND pins. Observe polarity — the cap's negative stripe goes to GND. Solder the 10 nF ceramic cap in parallel.
4. **Wire the SPI bus:**
   - ESP32 GPIO18 → nRF24 SCK
   - ESP32 GPIO19 → nRF24 MISO
   - ESP32 GPIO23 → nRF24 MOSI
   - ESP32 GPIO21 → nRF24 CSN
   - ESP32 GPIO22 → nRF24 CE
   - ESP32 3V3 → nRF24 VCC
   - ESP32 GND → nRF24 GND
5. **Attach the SMA antenna** to the nRF24 module. **Never power the PA+LNA module without an antenna** — the PA can be damaged by reflected power.
6. **Inspect every joint** with a loupe or magnifier. Cold joints are the #1 cause of `isChipConnected()` failing.
7. **Place the whole assembly inside the shielded enclosure** before applying power, if you intend to transmit. Route the USB cable through a feedthrough capacitor or short stub. (A simple metal tin with the lid closed and USB cable passing through a small hole will leak — for real shielded operation, use a proper RF-tight enclosure with filtered USB feedthrough.)
8. **Power on via USB.** Watch the Serial Monitor.

---

## 7. Operating Procedure

1. **Verify the enclosure is closed** before applying power.
2. Connect USB → the ESP32 boots.
3. Watch the serial monitor for `DETECTED` / `JAMMER ACTIVE`.
4. The **onboard LED (GPIO2)** will be **HIGH** when the jammer is active, **LOW** when the module was not detected.
5. The device will continuously hop across 81 channels, retuning the carrier every ~150 µs + synth-programming time (~1 ms per hop in practice — see §9).
6. To stop: **disconnect USB**. The nRF24 will power down with the ESP32.

---

## 8. Troubleshooting

| Symptom | Likely cause | Fix |
|---------|--------------|-----|
| `NOT DETECTED` on serial | Wiring fault | Recheck all 7 wires with a multimeter continuity test |
| `NOT DETECTED`, wiring OK | Insufficient power | Add a **larger 470 µF** cap; try a **separate 3.3 V LDO** (e.g. AMS1117-3.3 with 1 A) instead of the ESP32's onboard regulator |
| `NOT DETECTED`, power OK | SPI too fast for wire length | Change `10000000` to `8000000` or `4000000` in the `RF24 jammer(22, 21, 10000000);` line |
| `NOT DETECTED`, SPI OK | Wrong CSN/CE pin | Confirm GPIO21 = CSN, GPIO22 = CE (they're easy to swap) |
| Detected but **ESP32 reboots** on start | Brownout from PA_MAX | Add capacitor; use a beefier 5 V supply (≥ 1 A) |
| Detected but **no RF output** | Antenna missing / loose | Screw antenna fully; check with an RF field meter or SDR |
| Serial garbage | Wrong baud | Set monitor to **115200** |
| Upload fails | Bootloader not entering | Hold **BOOT**, tap **EN**, release **BOOT**, retry |
| `esp_wifi_get_mode` returns garbage | IDF version mismatch | Update esp32 board package to 2.0.17+ |
| Jammer runs but range is tiny | PA+LNA not getting enough current | See brownout fixes above; add heatsink |

---

## 9. Performance Notes & Expectations

- **Hop rate:** `startConstCarrier()` re-programs the full synthesizer each call — expect **~1 ms per hop** in practice, not the 150 µs the delay suggests. That gives roughly **~1 kHz hop rate**, which is fine for wideband denial but not "instantaneous" across all 81 channels.
- **Realistic range:** With a PA+LNA module and a 3 dBi antenna at 100 mW: roughly **20–50 m** of effective disruption on 2.4 GHz WiFi/BT devices in open space, **less** indoors due to multipath. In a shielded enclosure, range is effectively zero — the enclosure's job.
- **Bandwidth per hop:** The nRF24 carrier is narrow (~1 MHz at 2 Mbps). To cover WiFi's 20 MHz channel width, the hopping must sweep the band repeatedly — this code does that automatically.
- **Heat:** The PA+LNA chip will warm up within a minute at `RF24_PA_MAX`. A small heatsink is advisable for runs > 5 minutes.
- **Power draw:** ~120–180 mA peak. USB 2.0 port (500 mA) is sufficient; a phone charger may brown out.

---

## 10. Full Firmware (verbatim — paste as-is)

```cpp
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
```

---

## 11. Verification Checklist (run through before powering on)

- [ ] 100 µF cap soldered **across nRF24 VCC/GND** with correct polarity
- [ ] 10 nF ceramic cap in parallel
- [ ] All 7 wires continuity-tested (GND, VCC, CE, CSN, SCK, MOSI, MISO)
- [ ] **No 5 V** anywhere near the nRF24 VCC pin
- [ ] SMA antenna **fully screwed on**
- [ ] ESP32 powered by USB ≥ 500 mA supply
- [ ] Serial Monitor at **115200 baud**
- [ ] Board selected as **ESP32 Dev Module**
- [ ] RF24 library installed (TMRh20, v1.5+)
- [ ] ESP32 board package installed (v2.0.17+ recommended)
- [ ] Shielded enclosure ready (for legal operation)
- [ ] Blink test passed before wiring the nRF24

---

## 12. Expected Behavior Scenarios (post-flash)

| Scenario | Expected outcome |
|----------|-------------------|
| **Cold boot, nRF24 correctly wired** | LED HIGH, serial prints `DETECTED` / `JAMMER ACTIVE`, nRF24 heats up slightly, hopping begins |
| **nRF24 disconnected / dead** | LED LOW, serial prints `NOT DETECTED`, `powerDown()` runs, loop idles at 500 ms |
| **nRF24 wired but underpowered** | `NOT DETECTED` OR intermittent reboots — fix with 470 µF cap / external LDO |
| **ESP32 was previously running WiFi** | Firmware calls `esp_wifi_get_mode()`; if initialized, stops and deinits cleanly |
| **ESP32 had BT enabled** | `esp_bt_controller_get_status()` reports `ENABLED`, firmware disables then deinits |
| **Antenna removed while powered** | ⚠️ PA damage risk — **never do this** |
| **Long run (> 5 min at PA_MAX)** | Module warm; heatsink recommended; no software issue |
| **USB disconnected** | Everything powers down cleanly; no residual carrier |

---

## 13. Cleanup & Storage

- Disconnect USB before touching wiring.
- Store the nRF24 with the antenna **attached** to protect the SMA connector.
- Do not leave the device powered unattended, even in an enclosure.
- If you must ship the unit, remove the SMA antenna to prevent connector stress.

---

## 14. Final Legal Reminder

This build is a **controlled RF test instrument**. Its only lawful use is inside a **shielded enclosure** or under an **explicit experimental license / lab authorization** from your regulator (e.g. FCC Part 5 experimental license in the US, Ofcom innovation licence in the UK, NTC permit in the Philippines). Transmitting from this device in open air — even briefly — can be a criminal offense and can cause real harm to public safety. **You are solely responsible for how you use it.**

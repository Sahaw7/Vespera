# Vespira

Vespira is a pair of pocket-sized keychains. Each one has a small OLED screen with an animated character and a single button.

Tap the button to cycle through eight character styles. When the two keychains are nearby and connected, their LEDs blink twice every five seconds. Hold the button for about a second to show “love you” and hearts on both screens for three seconds. The keychains talk directly to each other using ESP-NOW.

## Wiring

Each keychain uses a Seeed Studio XIAO ESP32S3, a 128×64 SH1106 I²C OLED, and a push button. The diagram shows the display signals and button connections used by the firmware.

```text
XIAO ESP32S3                   SH1106 OLED
  SDA  ─────────────────────── SDA
  SCL  ─────────────────────── SCL
  GND  ─────────────────────── GND

  D1   ────── push button ──── GND
```

## Firmware

Open `Vespira.ino` in the Arduino IDE, install the **U8g2** library, and select the **XIAO_ESP32S3** board. Upload the same sketch to both keychains so they share the same `PAIR_CODE`.

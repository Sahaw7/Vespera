# Vespera

Vespera is a pair of pocket-sized keychains. Each one has a small OLED screen with an animated character and a single button.

The keychains talk directly to each other using ESP-NOW. Each LED blinks once every five seconds while its keychain has a confirmed link. The LED stays off while searching and turns off when the link is lost.

| Button gesture | Action |
| --- | --- |
| Release before 1 second | Cycle through eight character styles. On the owner page, return to the current character. |
| Release after 1 second and before 2 seconds | Open the static **Vespera** owner page. |
| Release at 2 seconds and before 3 seconds | Keep the current screen. |
| Hold for 3 seconds | Send one heart to the connected keychain. Both screens show “love you” for five seconds. The sender then returns to its character. |

If the other keychain is out of range (E01) or delivery is unconfirmed (E02), the sender shows “Oops... Love finds you” and returns to the previous screen after a few seconds.

Hearts can still arrive while the owner page is open. The page returns when the incoming love message ends.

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

Keep the sketch in a folder named `vespera` and open `vespera.ino` in the Arduino IDE. Install the **U8g2** library and select the **XIAO_ESP32S3** board. Upload the same sketch to both keychains so they share the same `PAIR_CODE`.

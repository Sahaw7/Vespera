# Vespera

Vespera is a pair of pocket-sized keychains. Each one has a small OLED screen with an animated character and a single button.

The keychains connect directly over Bluetooth Low Energy. Each LED blinks once every five seconds while its keychain has a confirmed nearby link. The LED stays off while searching and turns off when the link is lost.

| Button gesture | Action |
| --- | --- |
| Release before 1 second | Close a love message or delivery notice, return from the owner page, or cycle through eight character styles on the character screen. |
| Release after holding for at least 1 second and less than 5 seconds | Open the static **Vespera** owner page. |
| Hold for 5 seconds or more | Send a heart at five seconds, then every four seconds while held. Each delivery shows “love you” on both screens for five seconds. |

If the other keychain is out of range (E01) or delivery is unconfirmed (E02), the sender shows “Oops... Love finds you” and returns to the previous screen after a few seconds.

Hearts can still arrive while the owner page is open. The page returns when the incoming love message ends.

The OLED dims after three minutes without a button press. The first short click
restores full brightness. The next short click cycles the character or closes the
owner page. Long holds work immediately after the display brightens.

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

Keep the sketch in a folder named `vespera` and open `vespera.ino` in the Arduino IDE. Install **U8g2** and **Arduino-ESP32 4.0.0** and select **XIAO_ESP32S3**. The board package provides the BLE library.

1. Flash the first keychain with `BLE_ROLE = ble_role::KEYCHAIN_A`. It scans for its partner.
2. Flash the second with `BLE_ROLE = ble_role::KEYCHAIN_B`. It advertises so its partner can find it.
3. Use the same `PAIR_CODE` on both keychains. Give each additional pair a different code.

Both roles can send and receive hearts. The keychains reconnect automatically, and Serial prints the configured role at startup.

## Source layout

- `vespera.ino` holds the firmware settings and starts the app.
- `src/app` brings together the button, display, animation, and peer link.
- `src/input` handles button gestures.
- `src/animation` controls character movement and expressions.
- `src/display` renders the OLED screens, with artwork in `src/display/assets`.
- `src/link` contains `ble_transport` for BLE connections and `peer_link` for proximity and heart delivery.

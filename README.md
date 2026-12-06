<h1 align="center">Vespera</h1>

<p align="center"><em>For two hearts that found each other</em></p>

<p align="center">
  <a href="README.ru.md"><img src="images/readme-ru.svg" width="156" height="36" alt="Читать на русском"></a>
</p>

<p align="center"><img src="images/paired-hearts.png" width="104" alt=""></p>

<p align="center">
  <img src="images/vespera.gif" width="100%" alt="Vespera startup animation. The star crossed the sky / The moon met it halfway">
</p>

<p align="center">
  <a href="#the-moonlit-scene">The artwork</a> &nbsp;·&nbsp;
  <a href="#eight-faces-to-carry">The characters</a> &nbsp;·&nbsp;
  <a href="#one-button">The button</a> &nbsp;·&nbsp;
  <a href="#how-i-wired-each-keychain">The build</a>
</p>

## Under one sky

I made Vespera as a pair of keychains for two people who love each other. Each one has a little animated face and a button. When you’re near each other, you can hold that button to send a heart over Bluetooth Low Energy.

Their screen says **love you**, with five little hearts around the words. When their keychain confirms it got the message, you see it on yours too.

*Vespera* is a feminine name with Latin roots. The word *vespera* means “evening,” and the related *vesper* can mean “evening star.” Both keychains open with a little star crossing the mountains beneath a crescent moon. [Lewis & Short on *vespera*](https://alatius.com/ls/index.php?l=vespera) · [*vesper*](https://alatius.com/ls/index.php?l=vesper)

I added those little glints to the startup animation to show what love can do. It lights up the dark, so two people can always find their way back to each other.

<p align="center"><img src="images/moon-divider.png" width="232" alt=""></p>

## The moonlit scene

| Hiroshige’s woodblock print · c. 1835 | Vespera’s owner screen · 128 × 64 pixels |
| :---: | :---: |
| <img src="images/hiroshige.jpg" width="300" alt="A pine-covered cliff overlooking Lake Biwa, with a pale moon above the distant shore."> | <img src="images/moonlight.png" width="300" alt="The Vespera owner screen. A girl sits under a tree as a shooting star passes above the mountains."> |

I based the owner screen on Utagawa Hiroshige’s *The Autumn Moon at Ishiyama on Lake Biwa*. There are pines all over the cliff in the print. On a 128 × 64 screen, one tree was enough. I put a girl under it, drew a crescent above the mountains and borrowed the shooting star from the startup screen. [Original print · The Metropolitan Museum of Art, JP635 · Public domain](https://www.metmuseum.org/art/collection/search/37086)

## Eight faces to carry

<p align="center">
  <img src="images/characters.gif" alt="The eight animated faces in button order, from Classic and Cat to Skull and Anime.">
</p>

## One button

| Gesture | What happens |
| --- | --- |
| **Tap** | Move to the next face, dismiss a message or go back from the owner screen. |
| **Hold and release** | Open the owner screen. Hearts can still come through while it’s open. |
| **Keep holding** | Send a heart, then another every four seconds. |

<p align="center">
  <img src="images/love-you.gif" width="720" alt="A pixel heart travels from one illustrated keychain to the other. The receiving screen shows love you first, followed by the sender’s screen.">
</p>

The message stays up for five seconds. While the pair is connected, the built-in LED blinks four times per second on the love screen and once every five seconds during normal use. Two keychains with the same BLE role leave their LEDs off. You’ll see `E01` when no partner is available or `E02` when delivery could not be confirmed.

If you leave it alone for three minutes, the screen dims. A tap brings it back to full brightness. You can also send a heart with a long press while the screen is dim.

<p align="center"><img src="images/moon-divider.png" width="232" alt=""></p>

## How I wired each keychain

| Part per keychain | What I used |
| --- | --- |
| **Microcontroller** | Seeed Studio XIAO ESP32S3 |
| **Display** | 128 × 64 SH1106 OLED over I²C |
| **Button** | Momentary push button |
| **Battery** | 400 mAh rechargeable battery |

![Wiring diagram. OLED VCC to 3V3, GND to GND, SDA to D4 and SCL to D5. The button connects D1 to GND.](images/wiring.png)

I powered the OLED from the XIAO’s `3V3` and `GND` pins. The other two wires are `SDA` to `D4` (GPIO5) and `SCL` to `D5` (GPIO6). The button goes between `D1` (GPIO2) and the same ground. I enabled the internal pull-up so the pin reads low when you press it.

The XIAO has two pads on the back for a rechargeable 3.7 V lithium cell. Seeed marks the positive and negative pads in its board diagram. [Seeed Studio pinout and battery connection](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)

## Flash the pair

1. **Open the sketch**

   Install **U8g2** and the **Arduino-ESP32 4.0.0** board package, which includes BLE. Select **XIAO_ESP32S3**, then open [`vespera.ino`](vespera.ino) from a folder named `vespera`.

2. **Set the names and pair code**

   Put the first owner’s name in `owner_lettering::make("YOUR NAME")` for `OWNER_BITMAP`. Use Latin letters. Keep `PAIR_SEARCH_ENABLED` set to `true`.

   Run the generator from the sketch folder once for each pair. In Windows Command Prompt, use

   ```bat
   generate_pair_code.bat
   ```

   In MSYS2 UCRT64, use

   ```bash
   ./generate_pair_code.bat
   ```

   Replace the `PAIR_CODE` declaration in `vespera.ino` with the line it prints. Use that same code for both keychains in the pair.

3. **Upload to each board**

   - **First keychain.** Set `BLE_ROLE` to `ble_role::KEYCHAIN_A` and upload. This one looks for its partner.
   - **Second keychain.** Change the name, set `BLE_ROLE` to `ble_role::KEYCHAIN_B`, and upload. This one advertises over BLE so the first can find it.

4. **Send the first heart**

   Turn both keychains on next to each other. Once the LEDs start blinking, hold either button for five seconds. If you take them out of range, they’ll reconnect when they’re close again.

<p align="center"><img src="images/moon-divider.png" width="232" alt=""></p>

<p align="center">
  <a href="vespera.ino">Sketch settings</a> &nbsp;·&nbsp;
  <a href="src/animation">Animation</a> &nbsp;·&nbsp;
  <a href="src/display/assets">OLED artwork</a> &nbsp;·&nbsp;
  <a href="src/link">Heart delivery</a>
</p>

# Ferris Sweep nRF52840 Pro Micro OLED dongle

Experimental alternative dongle firmware for the **Dongle-Screen** branch.

## Hardware
- nice!nano v2 or a **pin-compatible** nRF52840 Pro Micro/SuperMini board
- 0.96-inch 128x64 I2C SSD1306 OLED, default address 0x3C
- GND -> GND; VCC -> regulated 3V3; SDA -> D2/P0.17; SCL -> D3/P0.20
- Never connect the OLED power to the nRF52840's RAW/5V pin unless you have explicitly designed a level-shifting interface.

## Files
- `config/boards/shields/sweep_dongle/`: independent 34-position BLE central, mock matrix and OLED overlay
- `config/sweep_dongle.keymap`: eight layers (QWERTY, GalMod, Colemak, Gaming, Num, Fun, Nav, Media)
- `config/sweep_dongle.conf`: 128x64 SSD1306 and split BLE central settings
- `build.yaml`: adds `sweep_dongle` as **an additional build**, leaving the original `cradio_dongle dongle_display` variant available

The existing workflow in `.github/workflows/build.yml` is deliberately preserved because this branch builds with sky-bro/zmk@k4i-sweep-kbd. Its board target is `nice_nano_v2` rather than the upstream 4.0-era `nice_nano//zmk`.

### Important
The 128x64 and 128x32 targets have compiled successfully in CI; hardware operation remains to be verified. The old dongle and new dongle firmware are alternatives; do not flash both onto the same board. The existing Ferris halves must be built with `ZMK_SPLIT_ROLE_CENTRAL=n`. Back up existing working UF2 images and clear BLE bonds appropriately when transitioning to a dongle setup.

### 128x64 status screen

`sweep_dongle_nrf52840_oled.uf2` uses a dark background and illuminated text. It shows USB/BLE status and WPM along the top, separate left/right battery percentages in the middle, and the active layer at the bottom. Press any key after powering up to identify the halves. Until a reading is known or when a half is disconnected, it shows `--%`. A true 0% reading is indistinguishable from a disconnected half with this ZMK fork.

Display blanking and deep sleep are disabled for this USB-powered dongle. The OLED stays on while it has power; continuous static display may increase burn-in over time.

The new keymap's studio unlock action was changed to `&none` for compatibility with this fork; the rest of the eight-layer layout is preserved. To change OLED address from 0x3C to 0x3D, update the `ssd1306@3c` node name and `reg` in the overlay.

## Keyball-style 128x32 OLED alternative

The `sweep_dongle_small_oled` build is for a **128x32 four-pin I2C SSD1306** display (0x3C) on a nice!nano v2-compatible nRF52840 Pro Micro. It is separate from the two existing 128x64 builds, and uses the standard `cradio_dongle` keymap and peripheral firmware without changing any key bindings.

Example display:

```text
83%    QWERTY    76%
```

- The center shows only the highest active layer name (QWERTY, NUM, SYM, NAV, MEDIA). Layer names are read from ZMK and ASCII names are displayed in uppercase. The left and right percentages appear at the corresponding edges, all on one line.
- The tall 30-pixel custom monochrome fonts fill nearly the entire 32-pixel display height, including when both batteries are at 100%. The layer gets the remaining centered width; unusually long names fall back to the narrower or regular font. The font is derived from Open Sans Condensed Bold (Apache-2.0); see the generator and `FONT-LICENSE.txt` in `config/boards/shields/sweep_keyball_oled/`.
- Press any key on either half after powering up the dongle to identify the physical left/right source IDs. No specific pairing order is needed. Before that, and if a half has not reported a level or is disconnected, its battery is shown as `--%`. The current ZMK fork also reports zero for a disconnected source, so an actual 0% is indistinguishable from unavailable.
- OLED blanks when idle and wakes on keyboard activity to reduce burn-in.
- Wiring: SDA to D2/P0.17, SCL to D3/P0.20, VCC to regulated 3.3 V, GND to GND. This is **not** the five-pin SPI nice!view or the color Prospector LCD. Verify the panel controller, size and I2C address before flashing.
- From the Actions firmware ZIP, flash `sweep_dongle_small_oled.uf2` onto the USB dongle (double-tap reset to enter UF2 bootloader). Existing compatible cradio peripheral firmware and bonds can be retained; flash the left/right peripherals only if they are not already configured as split peripherals. Use settings-reset firmware only when re-pairing is necessary.

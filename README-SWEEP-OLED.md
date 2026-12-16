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
These files have **not been confirmed by a successful CI compilation or tested on hardware**. The old dongle and new dongle firmware are alternatives; do not flash both onto the same board. The existing Ferris halves must be built with `ZMK_SPLIT_ROLE_CENTRAL=n`. Back up existing working UF2 images and clear BLE bonds appropriately when transitioning to a dongle setup.

The new keymap's studio unlock action was changed to `&none` for compatibility with this fork; the rest of the eight-layer layout is preserved. To change OLED address from 0x3C to 0x3D, update the `ssd1306@3c` node name and `reg` in the overlay.

# Display 2.8 inch

- Board/panel: ESP32-2432S028R with ILI9341
- Landscape resolution: 320x240
- PlatformIO environment: `display_2_8`
- Build: `pio run -e display_2_8`
- Firmware: `.pio/build/display_2_8/vesc_display_2_8.bin`

Edit positions, rotation and backlight pin in `display_config.h`. Replace the
two PNG files in `assets/`, then regenerate the matching headers when changing
the startup image or dashboard background.

```powershell
python tools/png_to_header.py src/displays/2_8_inch/assets/startup.png 320 240 tmp/startup_2_8.png src/displays/2_8_inch/generated/startup_image.h startup_image
python tools/png_to_header.py src/displays/2_8_inch/assets/background.png 320 240 tmp/background_2_8.png src/displays/2_8_inch/generated/background_image.h background_image
```

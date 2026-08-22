# Display 3.5 inch

- Landscape resolution: 480x320
- PlatformIO environment: `display_3_5`
- Build: `pio run -e display_3_5`
- Firmware: `.pio/build/display_3_5/vesc_display_3_5.bin`

Edit positions, rotation and backlight pin in `display_config.h`. Replace the
two PNG files in `assets/`, then regenerate the matching headers when changing
the startup image or dashboard background.

```powershell
python tools/png_to_header.py src/displays/3_5_inch/assets/startup.png 480 320 tmp/startup_3_5.png src/displays/3_5_inch/generated/startup_image.h startup_image
python tools/png_to_header.py src/displays/3_5_inch/assets/background.png 480 320 tmp/background_3_5.png src/displays/3_5_inch/generated/background_image.h background_image
```

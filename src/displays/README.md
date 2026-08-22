# Display profiles

The firmware has one shared runtime in `src/main.cpp` and two independent
display profiles:

- `2_8_inch`: ESP32-2432S028R, landscape resolution 320x240.
- `3_5_inch`: 3.5-inch panel, landscape resolution 480x320.

Each profile owns its layout in `display_config.h`, its editable PNG files in
`assets/`, and its generated C headers in `generated/`. Select the matching
PlatformIO environment when building; do not copy files between profiles.

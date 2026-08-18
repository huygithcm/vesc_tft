# 🚀 Simple VESC Display for ESP32-2432S028R

> **Credits:** Based on the original project by [Gh0513d/SVD](https://github.com/Gh0513d/SVD) 🔗

This is a modified version of the VESC display project, optimized for the **ESP32-2432S028R** display. The goal is to enhance functionality and add new features while keeping it simple and efficient.

## 🎨 Demo

<img src="./imgs/demo.jpg" alt="Demo Image" width="400" height="400">

## ✨ Features

✅ Real-time speed, RPM, and power display  
✅ Optimized data calculations similar to VESC Tool  
✅ Trip and total distance tracking  
✅ EEPROM storage for trip data  
✅ Automatic brightness control using LDR sensor  
✅ High-speed UART communication with VESC  
✅ Overheating and battery warnings  
✅ PNG image support for custom UI background and startup logo  

## 📥 Installation

This branch is built with [PlatformIO](https://platformio.org/). Nothing has to be
installed by hand: `platformio.ini` pins the ESP32 platform, and the four libraries
are compiled straight out of `lib/`, so the `User_Setup.h` checked in with TFT_eSPI
is always the one used.

### 1️⃣ Install PlatformIO
- VS Code: install the **PlatformIO IDE** extension, then open this folder.
- CLI only: `pip install platformio`.

### 2️⃣ Build
```
pio run
```

### 3️⃣ Flash over USB
```
pio run --target upload
```
Add `--upload-port COM5` if the board is not detected. To watch the debug output:
`pio device monitor` (115200 baud).

### Flashing with Espressif's Flash Download Tool
Build first, then load these files from `.pio/build/esp32dev/`:

| File | Offset |
|---|---|
| `bootloader.bin` | `0x1000` |
| `partitions.bin` | `0x8000` |
| `boot_app0.bin` \* | `0xe000` |
| `firmware.bin` | `0x10000` |

\* `boot_app0.bin` is not produced by the build; copy it from
`~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin`.

Set the tool to **ESP32**, SPI SPEED `80MHz`, SPI MODE `DIO`, FLASH SIZE `32Mbit`.

## 📁 Project layout

```
src/            main.cpp and the generated image headers
lib/            ComEVesc, TFT_eSPI, PNGdec, FlickerFreePrint
libraries/      zipped copies kept for the Arduino IDE workflow
platformio.ini  board, flash settings and pinned platform version
```

## 🔧 Configuration

Before compiling, you may need to tweak some settings (if you install tft_espi byself):
- **`User_Setup.h`** in the `TFT_eSPI` library to match your display pinout.
- Adjust motor and wheel parameters in the `main.ino` file.

## 🚀 Coming Soon

🔹 More UI customization options (with new library instead as tft_espi :D) 🎨  
🔹 BLE and WiFi bridge 🌐  
🔹 Improved data logging & visualization 📊  
🔹 Add CANBUS support for better and reliable communication  

## 🤝 Contributing

Feel free to fork the project and submit pull requests. Suggestions and improvements are always welcome! 😊

## 📜 License

This project is open-source and licensed under the **MIT License**.

---

Happy coding! 🚀

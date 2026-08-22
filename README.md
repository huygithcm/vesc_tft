# Simple VESC Display

Firmware dashboard ESP32 đọc dữ liệu trực tiếp từ VESC qua UART. Repo cung cấp
một lõi xử lý dùng chung và hai profile độc lập cho màn hình 2.8 inch và 3.5
inch.

## Tính năng

- Hiển thị tốc độ, điện áp, công suất, dòng phase, dòng pin và quãng đường.
- Cảnh báo nhiệt độ VESC, nhiệt độ motor, tốc độ và điện áp pin.
- Lưu tổng quãng đường bằng EEPROM.
- Điều chỉnh độ sáng theo cảm biến LDR.
- Hiển thị ảnh startup và background PNG riêng cho từng kích thước màn hình.
- Build độc lập cho màn hình 2.8 inch và 3.5 inch bằng PlatformIO.

## Chọn đúng phiên bản

| Màn hình | PlatformIO environment | Độ phân giải | Firmware |
|---|---|---:|---|
| ESP32-2432S028R 2.8 inch | `display_2_8` | 320x240 | `vesc_display_2_8.bin` |
| Màn hình 3.5 inch | `display_3_5` | 480x320 | `vesc_display_3_5.bin` |

Không flash firmware 3.5 inch cho màn hình 2.8 inch hoặc ngược lại.

## 1. Chuẩn bị

Cần cài:

- [Git](https://git-scm.com/).
- Python 3.
- PlatformIO Core hoặc extension **PlatformIO IDE** trong VS Code.

Cài PlatformIO Core bằng terminal nếu chưa có:

```sh
python -m pip install --upgrade platformio
pio --version
```

Lần build đầu tiên cần Internet để PlatformIO tải ESP32 platform/toolchain đã
được khóa phiên bản trong `platformio.ini`.

## 2. Clone source

Phiên bản hỗ trợ đồng thời hai màn hình hiện nằm trên branch
`feat/display-2.8`:

```sh
git clone --branch feat/display-2.8 https://github.com/huygithcm/vesc_tft.git
cd vesc_tft
```

Tất cả lệnh còn lại trong README được chạy từ thư mục gốc `vesc_tft`.

## 3. Kết nối UART với VESC

| ESP32 display | VESC |
|---|---|
| GPIO35 (Display RX) | TX |
| GPIO22 (Display TX) | RX |
| GND | GND |

UART sử dụng baud rate `115200`. Kiểm tra đúng mức logic và nguồn của phần
cứng trước khi cấp điện; hai bo phải dùng chung GND.

## 4. Build firmware

Build màn hình 2.8 inch:

```sh
pio run -e display_2_8
```

Build màn hình 3.5 inch:

```sh
pio run -e display_3_5
```

Build cả hai:

```sh
pio run
```

Sau khi build thành công, mỗi thư mục môi trường có đủ các file cần thiết:

```text
.pio/build/display_2_8/
|-- bootloader.bin
|-- partitions.bin
|-- boot_app0.bin
`-- vesc_display_2_8.bin

.pio/build/display_3_5/
|-- bootloader.bin
|-- partitions.bin
|-- boot_app0.bin
`-- vesc_display_3_5.bin
```

Nếu terminal không nhận lệnh `pio`, có thể thay `pio` bằng
`python -m platformio` trong các lệnh trên.

## 5. Flash qua USB bằng PlatformIO

Màn hình 2.8 inch:

```sh
pio run -e display_2_8 --target upload
```

Màn hình 3.5 inch:

```sh
pio run -e display_3_5 --target upload
```

Chỉ định cổng khi PlatformIO không tự nhận:

```sh
pio run -e display_2_8 --target upload --upload-port YOUR_SERIAL_PORT
```

`YOUR_SERIAL_PORT` có thể là `COM5` trên Windows hoặc `/dev/ttyUSB0` trên
Linux. Đổi environment tương ứng khi flash bản 3.5 inch.

## 6. Flash bằng Espressif Flash Download Tool

Build đúng environment trước, sau đó chọn bốn file trong thư mục
`.pio/build/<environment>/`:

| File | Offset |
|---|---:|
| `bootloader.bin` | `0x1000` |
| `partitions.bin` | `0x8000` |
| `boot_app0.bin` | `0xe000` |
| `vesc_display_2_8.bin` hoặc `vesc_display_3_5.bin` | `0x10000` |

Thiết lập Flash Download Tool:

- Chip: **ESP32**.
- SPI SPEED: **80 MHz**.
- SPI MODE: **DIO**.
- FLASH SIZE: **32 Mbit**.

Đánh dấu chọn cả bốn dòng file, chọn đúng cổng COM, sau đó bấm **START**.

## 7. Thay ảnh startup và background

Chỉ cần Pillow khi muốn thay ảnh:

```sh
python -m pip install --upgrade Pillow
```

Ảnh nguồn của từng màn hình:

```text
src/displays/2_8_inch/assets/startup.png      320x240
src/displays/2_8_inch/assets/background.png   320x240
src/displays/3_5_inch/assets/startup.png      480x320
src/displays/3_5_inch/assets/background.png   480x320
```

Sau khi thay ảnh, sinh lại header của đúng profile.

Màn hình 2.8 inch:

```sh
python tools/png_to_header.py src/displays/2_8_inch/assets/startup.png 320 240 tmp/startup_2_8.png src/displays/2_8_inch/generated/startup_image.h startup_image
python tools/png_to_header.py src/displays/2_8_inch/assets/background.png 320 240 tmp/background_2_8.png src/displays/2_8_inch/generated/background_image.h background_image
```

Màn hình 3.5 inch:

```sh
python tools/png_to_header.py src/displays/3_5_inch/assets/startup.png 480 320 tmp/startup_3_5.png src/displays/3_5_inch/generated/startup_image.h startup_image
python tools/png_to_header.py src/displays/3_5_inch/assets/background.png 480 320 tmp/background_3_5.png src/displays/3_5_inch/generated/background_image.h background_image
```

Tool tự tạo thư mục output, resize ảnh khi cần và không ghi đường dẫn máy cá
nhân vào header. Build lại environment tương ứng sau khi sinh header.

## 8. Cấu hình firmware

- Cấu hình layout 2.8 inch:
  `src/displays/2_8_inch/display_config.h`.
- Cấu hình layout 3.5 inch:
  `src/displays/3_5_inch/display_config.h`.
- Driver, màu và chân SPI TFT: `lib/TFT_eSPI/User_Setup.h`.
- UART, ngưỡng cảnh báo, chế độ km/h hoặc ERPM: `src/main.cpp`.

Các tham số bánh xe, tỉ số truyền và số cực motor được VESC sử dụng để tính
tốc độ phải được cấu hình đúng trong VESC Tool.

## 9. Cấu trúc source

```text
src/
|-- main.cpp                         # Luồng VESC và UI dùng chung
|-- common/
|   `-- EEPROMAnything.h
`-- displays/
    |-- 2_8_inch/
    |   |-- display_config.h         # Layout và phần cứng riêng
    |   |-- assets/                  # PNG có thể chỉnh sửa
    |   `-- generated/               # Header C++ sinh từ PNG
    `-- 3_5_inch/
        |-- display_config.h
        |-- assets/
        `-- generated/

lib/                                 # Thư viện PlatformIO dùng trực tiếp
tools/                               # Công cụ ảnh và đóng gói file flash
platformio.ini                       # Hai build environment
```

## 10. Xử lý lỗi thường gặp

- Build sai giao diện/kích thước: kiểm tra đã chọn đúng environment.
- Không thấy `boot_app0.bin`: build lại sau khi cập nhật source; post-build
  script sẽ tự sao chép file này vào thư mục environment.
- Màn hình không sáng: kiểm tra chân backlight trong `display_config.h` của
  profile đang dùng.
- Màu bị đảo: kiểm tra `TFT_RGB_ORDER` và inversion trong
  `lib/TFT_eSPI/User_Setup.h`.
- Không có dữ liệu VESC: kiểm tra RX/TX mắc chéo, GND chung và baud `115200`.
- Muốn build sạch:

```sh
pio run --target clean
pio run -e display_2_8
```

## Credits

Dựa trên dự án gốc [Gh0513d/SVD](https://github.com/Gh0513d/SVD) và các thư
viện mã nguồn mở nằm trong `lib/`.

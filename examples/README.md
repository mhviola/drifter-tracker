# Example Code

## led_test.cpp
Working RGB LED test that cycles through Red → Green → Blue → Off.

**Confirmed working configuration:**
- RGB LED Pin: 38
- Serial: Hardware UART (ARDUINO_USB_CDC_ON_BOOT=0)
- LED Library: Adafruit NeoPixel with NEO_GRB + NEO_KHZ800

To use this code, copy it back to `src/main.cpp` and upload.

## SD Card Configuration (GNSS Data Logger)
Working SD card data logging with GPS coordinates and timestamps.

**Confirmed working configuration:**
- SD Card Interface: SD_MMC (1-bit mode, NOT SPI)
- CLK Pin: GPIO 5
- CMD Pin: GPIO 4
- D0 Pin: GPIO 6
- Card Detect: GPIO 46 (note: may read inverted on some boards)
- Card Format: FAT32
- Card Type: SDHC (tested with 4GB card)
- No DIP switch required (TF slot always active)

**Key findings:**
- Card Detect pin (GPIO 46) reads HIGH even when card is inserted on this board variant
- Code ignores Card Detect and attempts initialization anyway
- SD_MMC.setPins() must be called BEFORE SD_MMC.begin()
- SPI mode does NOT work on this board - must use SD_MMC mode

**Data logging:**
- Logs GPS data every 5 seconds to `/datalog.txt`
- Format: DateTime | Lat | Lon | Alt | Sats | Status
- Appends to file (doesn't overwrite on restart)


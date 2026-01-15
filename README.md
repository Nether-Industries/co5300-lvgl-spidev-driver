# co5300 LVGL spidev Driver

This driver uses the linux userspace `spidev` lib to communicate with the co5300 OLED controller.

The driver was written and tested on: 
- Raspberry Pi 4 - Debian Trixie 6.12.47
- Raspberry Pi 4 - Debian Trixie 6.12.62

For the example code to be built, you must clone lvgl into the source directory:

    git clone --depth=1 https://github.com/lvgl/lvgl.git

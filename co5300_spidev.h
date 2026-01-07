/** @file: co5300_spidev.h
 *
 * Linux userspace driver for AMOLED's with the CO5300 driver chip.
 *
*/

#ifndef _CO5300_H_
#define _CO5300_H_

#include "lvgl/lvgl.h"
#include <stdint.h>

// CO5300 Commands
#define CO5300_CMD_NOP          0x00    // NOP
#define CO5300_CMD_SLPOUT       0x11    // Sleep out
#define CO5300_CMD_ALLPOFF      0x22    // All pixel off
#define CO5300_CMD_ALLPON       0x23    // All pixel on
#define CO5300_CMD_DISPON       0x29    // Display ON
#define CO5300_CMD_CASET        0x2A    // Set column start address
#define CO5300_CMD_RASET        0x2B    // Set row start address
#define CO5300_CMD_RAMWR        0x2C    // Memory continuous write
#define CO5300_CMD_TEOFF        0x34    // Tearing effect line OFF
#define CO5300_CMD_MADCTL       0x36    // Memory Data Access control
#define CO5300_CMD_COLMOD       0x3A    // Interface pixel format
#define CO5300_CMD_WRDISBV      0x51    // Write display brightness
#define CO5300_CMD_WRCTRLD      0x53    // Write CTRL display
#define CO5300_CMD_WRIMGEHCCTR  0x58    // Set color enhance control
#define CO5300_CMD_WRHBMDISBV   0x63    // Write HBM display brightness
#define CO5300_CMD_SETSPI       0xC4    // Set SPI mode
#define CO5300_CMD_PSW          0xFE    // CMD page switch
#define CO5300_CMD_DELAY        0xFF    // Delay ms*10
#define CO5300_CMD_EOF          0xFF    // End of commands


// Driver struct
typedef struct {
    int fd;
    lv_display_t * disp;
    uint8_t pin_cs;
    uint8_t pin_rst;
} co5300_driver_t;


lv_display_t * co5300_display_create (uint8_t pin_cs, uint8_t pin_rst, uint32_t hor_res, uint32_t ver_res);


#endif
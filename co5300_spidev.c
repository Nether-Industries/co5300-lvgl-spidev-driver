#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/types.h>
#include <linux/spi/spidev.h>

#include "lvgl/lvgl.h"

#include "co5300_spidev.h"


// Static function prototypes
static void co5300_init (co5300_driver_t * drv);
static void co5300_flush_cb (lv_display_t * disp, const lv_area_t * area, uint8_t * px_map);
static void rounder_event_cb(lv_event_t *e);
// Static variables

// Init commands based on github:kodediy/esp_lcd_co5300
static uint8_t co5300_init_cmd_list[] = {
    // cmd, len, param..,
    CO5300_CMD_SETSPI, 1, 0x80,               // Set SPI mode / enable SRAM SPI write
    CO5300_CMD_COLMOD, 1, 0x55,               // Set color mode / pixel format
    CO5300_CMD_TEOFF, 1, 0,                   // Tearing effect line OFF
    CO5300_CMD_WRCTRLD, 1, 0x20,            // Enable dimming control
    CO5300_CMD_WRDISBV, 1, 0x80,           // Dim backlight 50%
    CO5300_CMD_WRHBMDISBV, 1, 0x80,        // Turn backlight on 50% HBM
    CO5300_CMD_WRIMGEHCCTR, 1, 0x00,       // Disable SRE (Sunlight Readable Enhancement)
    CO5300_CMD_SLPOUT, 0,                       // Wake display from sleep
    CO5300_CMD_DELAY, 12,                       // Delay 120ms (Must be at least 60)
    CO5300_CMD_DISPON, 0,                       // Turn display on
    CO5300_CMD_DELAY, CO5300_CMD_EOF
};


// spidev helpers //

int spiOpen(unsigned spiChan, unsigned spiFlags)
{
   int i,fd;
   char  spiMode;
   char  spiBits  = 8;
   char dev[32];
   unsigned spiBaud = 1000000;

   spiMode  = spiFlags & 3;
   spiBits  = 8;

   sprintf(dev, "/dev/spidev0.%d", spiChan);

   if ((fd = open(dev, O_RDWR)) < 0)
   {
      printf("fail: -1\n");
      return -1;
   }

   if (ioctl(fd, SPI_IOC_WR_MODE, &spiMode) < 0)
   {
    printf("fail: -2\n");
      close(fd);
      return -2;
   }

   if (ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, &spiBits) < 0)
   {
    printf("fail: -3\n");
      close(fd);
      return -3;
   }

   if (ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &spiBaud) < 0)
   {
    printf("fail: -4\n");
      close(fd);
      return -4;
   }

   return fd;
}

int spiClose(int fd)
{
   return close(fd);
}

int spiWrite(int fd, unsigned char *buf, unsigned count)
{
   int err;
   struct spi_ioc_transfer spi;

   memset(&spi, 0, sizeof(spi));

   spi.tx_buf        = (long long unsigned int) buf;
   spi.rx_buf        = (long long unsigned int) NULL;
   spi.len           = count;
   spi.speed_hz      = 40000000;
   spi.delay_usecs   = 0;
   spi.bits_per_word = 8;
   spi.cs_change     = 0;

   err = ioctl(fd, SPI_IOC_MESSAGE(1), &spi);

   return err;
}

//// end of spidev helpers ////


lv_display_t *
co5300_display_create (uint8_t pin_cs, uint8_t pin_rst, uint32_t hor_res, uint32_t ver_res)
{
    lv_display_t * disp = lv_display_create(hor_res, ver_res);
    if (NULL == disp)
    {
        return NULL;
    }

    co5300_driver_t * drv = (co5300_driver_t *)malloc(sizeof(co5300_driver_t));
    if (NULL == drv)
    {
        return NULL;
    }

    // Init driver struct
    drv->disp = disp;
    drv->pin_cs = pin_cs;
    drv->pin_rst = pin_rst;
    lv_display_set_driver_data(disp, (void *)drv);

    // Init co5300 controller
    printf("init controller\n");
    co5300_init(drv);

    // register resolution change callback (NOTE: this handles screen rotation as well)
    // lv_display_add_event_cb(disp, res_chg_event_cb, LV_EVENT_RESOLUTION_CHANGED, NULL);

    // register object deletion callback for freeing driver struct
    // lv_display_add_event_cb(disp, delete_cb, LV_EVENT_DELETE, NULL);

    // register rounder event callback
    lv_display_add_event_cb(disp, rounder_event_cb, LV_EVENT_INVALIDATE_AREA, NULL);

    // register flush callback
    lv_display_set_flush_cb(disp, co5300_flush_cb);

    // Set color format
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);

    // Setup buffers
    // uint32_t buf_size = 466 * 466 / 10 * lv_color_format_get_size(lv_display_get_color_format(disp));
    printf("setup buffers\n");
    uint32_t buf_size = 4096;
    uint8_t * buf1 = NULL;
    uint8_t * buf2 = NULL;
    buf1 = malloc(buf_size);
    if (buf1 == NULL)
    {
        return NULL;
    }
    buf2 = malloc(buf_size);
    if(buf2 == NULL) {
        free(buf1);
        return NULL;
    }
    lv_display_set_buffers(disp, buf1, buf2, buf_size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    printf("return from create_display\n");

    return disp;
}

void
co5300_send_cmd (co5300_driver_t * drv, uint8_t cmd, uint8_t * param, size_t param_size)
{
    // TODO: enable CS
    // gpio_put(drv->pin_cs, 0);
    // sleep_ms(10);

    unsigned char lcd_cmd[] = {
        0x02,
        0x00, cmd, 0x00,
    };

    unsigned char * cmd_buf = malloc(4+param_size);
    memcpy(cmd_buf, lcd_cmd, 4);
    memcpy(cmd_buf+4, param, param_size);

    // TODO: Send command
    spiWrite(drv->fd, cmd_buf, 4+param_size);

    free(cmd_buf);

    // if (param_size)
    // {
    //     spiWrite(drv->fd, param, param_size);
    // }

    // sleep_ms(10);
    // TODO: disable CS
    // gpio_put(drv->pin_cs, 1);
    // sleep_ms(10);
}

void 
co5300_send_color (co5300_driver_t * drv, uint8_t cmd, uint8_t * param, size_t param_size)
{
    // TODO: enable CS
    // gpio_put(drv->pin_cs, 0);
    // sleep_ms(10);

    uint8_t lcd_cmd[] = {
        0x02,
        0x00, cmd, 0x00,
    };

    unsigned char * cmd_buf = malloc(4+param_size);
    memcpy(cmd_buf, lcd_cmd, 4);
    memcpy(cmd_buf+4, param, param_size);

    spiWrite(drv->fd, cmd_buf, 4+param_size);

    free(cmd_buf);

    // spiWrite(drv->fd, param, param_size);

    // sleep_ms(10);
    // TODO: disable CS
    // gpio_put(drv->pin_cs, 1);
    // sleep_ms(10);

    lv_display_flush_ready(drv->disp);
}

void
co5300_send_cmd_list(co5300_driver_t * drv, uint8_t * cmd_list)
{
    while(1) {
        uint8_t cmd = *cmd_list++;
        uint8_t num = *cmd_list++;
        if(cmd == CO5300_CMD_DELAY) {
            if(num == CO5300_CMD_EOF)   /* end of list */
                break;
            else {                      /* delay in 10 ms units*/
                // sleep_ms((uint32_t)(num) * 10);
                // TODO: Sleep millis
                usleep(num*10);
            }
        }
        else {
            co5300_send_cmd(drv, cmd, cmd_list, num);
            cmd_list += num;
        }
    }
}


static void
co5300_init (co5300_driver_t * drv)
{
    int fd;
    // setup spi
    fd = spiOpen(0, 0);
    if (fd < 0) return;
    drv->fd = fd;
    printf("fd: %i drv->fd: %i %s\n", fd, drv->fd, fd == drv->fd ? "true" : "false");

    // enable RESET
    // Tied to +3.3v

    // Send init command list
    co5300_send_cmd_list(drv, co5300_init_cmd_list);
}

static void
co5300_flush_cb (lv_display_t * disp, const lv_area_t * area, uint8_t * px_map)
{
    co5300_driver_t * drv = (co5300_driver_t *)lv_display_get_driver_data(disp);

    int32_t x_start = area->x1;
    int32_t x_end = area->x2 + 1;
    int32_t y_start = area->y1;
    int32_t y_end = area->y2 + 1;

    LV_ASSERT((x_start < x_end) && (y_start < y_end) && "start position must be smaller than end position");

    x_start += 6;
    x_end += 6;
    // y_start += drv->y_gap;
    // y_end += drv->y_gap;

    lv_draw_sw_rgb565_swap(px_map, (area->x2 - area->x1 + 1) * (area->y2 - area->y1 + 1));

    /* define an area of frame memory where MCU can access */
    co5300_send_cmd(drv, CO5300_CMD_CASET, (uint8_t[]) {
        (x_start >> 8) & 0x03,
        x_start & 0xFF,
        ((x_end - 1) >> 8) & 0x03,
        (x_end - 1) & 0xFF,
    }, 4);
    co5300_send_cmd(drv, CO5300_CMD_RASET, (uint8_t[]) {
        (y_start >> 8) & 0x03,
        y_start & 0xFF,
        ((y_end - 1) >> 8) & 0x03,
        (y_end - 1) & 0xFF,
    }, 4);
    /* transfer frame buffer */
    size_t len = (x_end - x_start) * (y_end - y_start) * lv_color_format_get_size(lv_display_get_color_format(disp));
    co5300_send_color(drv, CO5300_CMD_RAMWR, px_map, len);
}

static void
rounder_event_cb (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_INVALIDATE_AREA) {
        lv_area_t *area = (lv_area_t *)lv_event_get_param(e);
        if (area) {
            // Round coordinates for CO5300 display optimization
            area->x1 = (area->x1) & ~1; // Round down to even
            area->x2 = (area->x2) | 1;  // Round up to odd
            area->y1 = (area->y1) & ~1; // Round down to even  
            area->y2 = (area->y2) | 1;  // Round up to odd
        }
    }
}

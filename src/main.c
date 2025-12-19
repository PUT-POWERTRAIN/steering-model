#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/sys/printk.h>

#define UART_COMM_NODE DT_NODELABEL(uart1)

static uint16_t crc16_ccitt_init0_noref(const uint8_t *data, size_t len)
{
    uint16_t crc = 0x0000;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int b = 0; b < 8; b++) {
            crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) : (crc << 1);
        }
    }
    return crc;
}

static void send_packet(const struct device *uart, uint8_t id, uint16_t raw)
{
    uint8_t p[5];
    p[0] = id;
    p[1] = (uint8_t)(raw >> 8);
    p[2] = (uint8_t)(raw & 0xFF);

    uint16_t crc = crc16_ccitt_init0_noref(p, 3);
    p[3] = (uint8_t)(crc >> 8);
    p[4] = (uint8_t)(crc & 0xFF);

    for (int i = 0; i < 5; i++) {
        uart_poll_out(uart, p[i]);
    }
}

int main(void)
{
    const struct device *uart_comm = DEVICE_DT_GET(UART_COMM_NODE);
    if (!device_is_ready(uart_comm)) {
        return 0;
    }

    /* Uruchom USB (konsola CDC ACM) */
    if (usb_enable(NULL) != 0) {
        return 0;
    }

    /* Opcjonalnie: poczekaj aż host otworzy port konsoli (DTR) */
    const struct device *usb_console = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    if (device_is_ready(usb_console)) {
        uint32_t dtr = 0;
        while (!dtr) {
            (void)uart_line_ctrl_get(usb_console, UART_LINE_CTRL_DTR, &dtr);
            k_msleep(50);
        }
    }

    printk("USB console up. UART1 comm on GPIO4/5.\n");

    uint16_t throttle = 0;
    int tdir = 1;
    uint16_t defl = 0;
    int ddef = 1;

    while (1) {
        throttle = (uint16_t)(throttle + (uint16_t)(tdir * 1024));
        if (throttle > 64511) { throttle = 65535; tdir = -1; }
        if (throttle < 1024)  { throttle = 0;     tdir = 1;  }

        defl = (uint16_t)(defl + (uint16_t)(ddef * 2048));
        if (defl > 63487) { defl = 65535; ddef = -1; }
        if (defl < 2048)  { defl = 0;     ddef = 1;  }
			
				printk("Sending packet\n");		

        send_packet(uart_comm, 1, throttle);
        send_packet(uart_comm, 2, defl);

        k_msleep(20);
    }
}

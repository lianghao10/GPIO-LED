#include <gpiod.h>
#include <stdio.h>
#include <unistd.h>

/* 请根据开发板实际 gpioinfo 输出确认 chip 名与 line 偏移 */
#define KEY0_CHIP   "gpiochip6"   /* PG3 所在控制器 */
#define KEY0_LINE   3             /* PG3 -> line 3 */

#define DS1_CHIP    "gpiochip5"   /* PF3 所在控制器 */
#define DS1_LINE    3             /* PF3 -> line 3 */

int main(void)
{
    struct gpiod_chip *key_chip = NULL, *led_chip = NULL;
    struct gpiod_line *key_line = NULL, *led_line = NULL;
    int key_val;

    key_chip = gpiod_chip_open_by_name(KEY0_CHIP);
    led_chip = gpiod_chip_open_by_name(DS1_CHIP);
    if (!key_chip || !led_chip) {
        perror("Failed to open gpiochip");
        return -1;
    }

    key_line = gpiod_chip_get_line(key_chip, KEY0_LINE);
    led_line = gpiod_chip_get_line(led_chip, DS1_LINE);
    if (!key_line || !led_line) {
        perror("Failed to get gpio line");
        goto err_close_chip;
    }

    /* 配置 KEY0 为输入 */
    if (gpiod_line_request_input(key_line, "key0_ctrl") < 0) {
        perror("Failed to request key input");
        goto err_close_chip;
    }

    /* 配置 DS1 为输出，初始值为 1（熄灭） */
    if (gpiod_line_request_output(led_line, "ds1_ctrl", 1) < 0) {
        perror("Failed to request led output");
        goto err_close_chip;
    }

    while (1) {
        key_val = gpiod_line_get_value(key_line);
        if (key_val < 0) {
            perror("Failed to read key value");
            break;
        }

        /* KEY0 按下为低电平(0) -> DS1 亮(0)；松开为高电平(1) -> DS1 灭(1) */
        if (key_val == 0) {
            usleep(10000); /* 简单消抖 10ms */
            if (gpiod_line_get_value(key_line) == 0) {
                gpiod_line_set_value(led_line, 0);
            }
        } else {
            gpiod_line_set_value(led_line, 1);
        }

        usleep(10000); /* 10ms 轮询间隔，降低 CPU 占用 */
    }

    gpiod_line_release(key_line);
    gpiod_line_release(led_line);
err_close_chip:
    if (key_chip) gpiod_chip_close(key_chip);
    if (led_chip) gpiod_chip_close(led_chip);
    return 0;
}

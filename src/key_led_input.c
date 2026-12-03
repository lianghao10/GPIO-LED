#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <unistd.h>

#define KEY_DEV   "/dev/input/event1"
#define LED_PATH  "/sys/class/leds/user-led/brightness"

static void set_led(int on)
{
    int fd = open(LED_PATH, O_WRONLY);
    if (fd >= 0) {
        write(fd, on ? "1" : "0", 1);
        close(fd);
    }
}

int main(void)
{
    struct input_event ev;
    int fd = open(KEY_DEV, O_RDONLY);
    if (fd < 0) {
        perror("打开按键设备失败");
        return -1;
    }

    /* 初始状态：DS1 熄灭 */
    set_led(0);
    printf("已启动：DS1 初始熄灭；按下 KEY0 点亮，松开熄灭（Ctrl+C 退出）\n");

    while (1) {
        if (read(fd, &ev, sizeof(ev)) == sizeof(ev) && ev.type == EV_KEY) {
            /* ev.value: 1=按下, 0=松开, 2=长按重复 */
            /* 如需仅响应 KEY0，可打印 ev.code 确认键值后增加 ev.code 判断 */
            if (ev.value == 1) {
                set_led(1); /* 按下点亮 */
            } else if (ev.value == 0) {
                set_led(0); /* 松开熄灭 */
            }
        }
    }

    close(fd);
    return 0;
}

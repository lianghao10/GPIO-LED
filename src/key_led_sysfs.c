#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* 正点原子 STM32MP157: GPIOF base=80 -> PF3=83; GPIOG base=96 -> PG3=99 */
#define LED_GPIO_NUM   "83"
#define KEY0_GPIO_NUM  "99"

static int gpio_export(const char *num)
{
    int fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd < 0) return -1;
    if (write(fd, num, strlen(num)) < 0) {
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

static int gpio_set_dir(const char *num, const char *dir)
{
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/direction", num);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    write(fd, dir, strlen(dir));
    close(fd);
    return 0;
}

static int gpio_write_val(const char *num, int val)
{
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/value", num);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    write(fd, val ? "1" : "0", 1);
    close(fd);
    return 0;
}

static int gpio_read_val(const char *num)
{
    char path[64], ch = '1';
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/value", num);
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    read(fd, &ch, 1);
    close(fd);
    return (ch == '0') ? 0 : 1;
}

int main(void)
{
    if (gpio_export(LED_GPIO_NUM) < 0) {
        perror("导出 LED GPIO 失败（可能编号不对或已被内核驱动占用）");
    }
    if (gpio_export(KEY0_GPIO_NUM) < 0) {
        perror("导出 KEY0 GPIO 失败（可能编号不对或已被内核驱动占用）");
    }
    usleep(100000);

    if (gpio_set_dir(LED_GPIO_NUM, "out") < 0 || gpio_set_dir(KEY0_GPIO_NUM, "in") < 0) {
        perror("设置 GPIO 方向失败");
        return -1;
    }

    /* 初始状态：DS1 熄灭（输出高电平 1） */
    gpio_write_val(LED_GPIO_NUM, 1);
    printf("运行中：初始 DS1 熄灭；按下 KEY0 点亮，松开熄灭\n");

    while (1) {
        if (gpio_read_val(KEY0_GPIO_NUM) == 0) {
            usleep(10000); /* 10ms 消抖 */
            if (gpio_read_val(KEY0_GPIO_NUM) == 0) {
                gpio_write_val(LED_GPIO_NUM, 0); /* KEY0 按下 -> DS1 亮 */
            }
        } else {
            gpio_write_val(LED_GPIO_NUM, 1);     /* KEY0 松开 -> DS1 灭 */
        }
        usleep(10000);
    }

    return 0;
}

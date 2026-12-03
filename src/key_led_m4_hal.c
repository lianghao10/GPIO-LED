#include "stm32mp1xx_hal.h"

#define KEY0_PIN        GPIO_PIN_3
#define KEY0_PORT       GPIOG

#define DS1_PIN         GPIO_PIN_3
#define DS1_PORT        GPIOF

static void GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();

    /* DS1 (PF3) 推挽输出，初始高电平（熄灭） */
    HAL_GPIO_WritePin(DS1_PORT, DS1_PIN, GPIO_PIN_SET);
    GPIO_InitStruct.Pin   = DS1_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DS1_PORT, &GPIO_InitStruct);

    /* KEY0 (PG3) 输入（硬件已有上拉，可设为上拉或无上下拉） */
    GPIO_InitStruct.Pin   = KEY0_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    HAL_GPIO_Init(KEY0_PORT, &GPIO_InitStruct);
}

int main(void)
{
    HAL_Init();
    GPIO_Init();

    while (1) {
        if (HAL_GPIO_ReadPin(KEY0_PORT, KEY0_PIN) == GPIO_PIN_RESET) {
            HAL_Delay(10); /* 消抖 */
            if (HAL_GPIO_ReadPin(KEY0_PORT, KEY0_PIN) == GPIO_PIN_RESET) {
                /* 按下：点亮 DS1（低电平） */
                HAL_GPIO_WritePin(DS1_PORT, DS1_PIN, GPIO_PIN_RESET);
            }
        } else {
            /* 松开：熄灭 DS1（高电平） */
            HAL_GPIO_WritePin(DS1_PORT, DS1_PIN, GPIO_PIN_SET);
        }
    }
}

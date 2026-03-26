#include "HX711.h"
#include "./SYSTEM/delay/delay.h" // 需要HAL库版本的延时函数

uint32_t HX711_Buffer;
uint32_t Weight_Maopi;
int32_t Weight_Shiwu;
uint8_t Flag_Error = 0;

// 校准值，根据实际硬件调整
#define GapValue 106.5f

/**
 * @brief  初始化HX711引脚
 * @param  无
 * @retval 无
 */
void HX711_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 使能GPIOB时钟
    __HAL_RCC_GPIOB_CLK_ENABLE();

    // 配置SCK引脚为推挽输出
    GPIO_InitStruct.Pin = HX711_SCK_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(HX711_SCK_PORT, &GPIO_InitStruct);

    // 配置DOUT引脚为上拉输入
    GPIO_InitStruct.Pin = HX711_DOUT_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(HX711_DOUT_PORT, &GPIO_InitStruct);

    // 初始状态设置SCK为低电平
    HX711_SCK_LOW;
}

/**
 * @brief  读取HX711数据
 * @param  无
 * @retval 读取到的24位数据
 */
uint32_t HX711_Read(void)
{
    uint32_t count = 0;
    uint8_t i;

    HX711_SCK_LOW;
    // 等待DOUT变为低电平，表示数据就绪（增加超时防止卡死）
    {
        uint32_t retry = 0;
        while (HX711_DOUT)
        {
            retry++;
            if(retry >= 200000) // ~200ms @ delay_us(1)
            {
                Flag_Error = 1;
                return HX711_Buffer; // 返回上次值，避免阻塞
            }
            delay_us(1);
        }
        Flag_Error = 0;
    }

    // 读取24位数据
    for (i = 0; i < 24; i++)
    {
        HX711_SCK_HIGH;
        count <<= 1;
        delay_us(1);
        HX711_SCK_LOW;
        if (HX711_DOUT)
        {
            count++;
        }
        delay_us(1);
    }

    // 第25个脉冲，选择增益和通道
    HX711_SCK_HIGH;
    count ^= 0x800000; // 转换为有符号数
    delay_us(1);
    HX711_SCK_LOW;

    return count;
}

/**
 * @brief  获取毛皮重量（校准零点）
 * @param  无
 * @retval 无
 */
void Get_Maopi(void)
{
    Weight_Maopi = HX711_Read();
}

/**
 * @brief  计算实物重量
 * @param  无
 * @retval 无
 */
void Get_Weight(void)
{
    HX711_Buffer = HX711_Read();

    if (HX711_Buffer > Weight_Maopi)
    {
        Weight_Shiwu = HX711_Buffer - Weight_Maopi;
        // 转换为实际重量（克）
        Weight_Shiwu = (int32_t)((float)Weight_Shiwu / GapValue);
    }
    else
    {
        Weight_Shiwu = 0;
    }
}

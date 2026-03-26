#ifndef __HX711_H
#define __HX711_H

#include "stm32f1xx_hal.h" // 根据实际芯片型号修改

// 定义HX711引脚所使用的GPIO端口和引脚号
#define HX711_SCK_PORT GPIOB
#define HX711_SCK_PIN GPIO_PIN_0
#define HX711_DOUT_PORT GPIOB
#define HX711_DOUT_PIN GPIO_PIN_1

// 宏定义：设置SCK引脚电平
#define HX711_SCK_HIGH HAL_GPIO_WritePin(HX711_SCK_PORT, HX711_SCK_PIN, GPIO_PIN_SET)
#define HX711_SCK_LOW HAL_GPIO_WritePin(HX711_SCK_PORT, HX711_SCK_PIN, GPIO_PIN_RESET)

// 宏定义：读取DOUT引脚电平
#define HX711_DOUT HAL_GPIO_ReadPin(HX711_DOUT_PORT, HX711_DOUT_PIN)

extern void HX711_Init(void);
extern uint32_t HX711_Read(void);
extern void Get_Maopi(void);
extern void Get_Weight(void);

extern uint32_t HX711_Buffer;
extern uint32_t Weight_Maopi;
extern int32_t Weight_Shiwu;
extern uint8_t Flag_Error;

#endif


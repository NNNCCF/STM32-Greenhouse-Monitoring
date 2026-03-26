/**
  ******************************************************************************
  * @file    bsp_mq135.c
  * @author  fire
  * @version V1.0
  * @date    2024-xx-xx
  * @brief   空气检测模块
  ******************************************************************************
  * @attention
  *
  * 实验平台:野火 F103 STM32 开发板 
  * 论坛    :http://www.firebbs.cn
  * 淘宝    :https://fire-stm32.taobao.com
  *
  ******************************************************************************
  */ 
#include "BSP/mq135/bsp_mq135.h"
#include "math.h"


__IO uint32_t ADC_ConvertedValue;
ADC_HandleTypeDef ADC_Handle;
ADC_ChannelConfTypeDef ADC_Config;

/**
  * @brief  空气检测模块的GPIO配置
  * @param  无
  * @retval 无
  */
static void MQ135_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    //使能 ADC 时钟
    MQ135_ADC_CLK_ENABLE(); 
    // 使能 GPIO 时钟
    MQ135_ADC_GPIO_CLK_ENABLE();
    DO_INPUT_GPIO_CLK_ENABLE();
       
    // 配置 AO IO ——模拟量接收
    GPIO_InitStructure.Pin  = MQ135_ADC_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_ANALOG;	    
    GPIO_InitStructure.Pull = GPIO_NOPULL ; 
    HAL_GPIO_Init(MQ135_ADC_GPIO_PORT, &GPIO_InitStructure);	

    // 配置 DO IO ——数字量接收
    GPIO_InitStructure.Pin  = DO_INPUT_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_INPUT;	    
    GPIO_InitStructure.Pull = GPIO_NOPULL ; 
    HAL_GPIO_Init(DO_INPUT_GPIO_PORT, &GPIO_InitStructure);	

}

/**
  * @brief  空气检测模块的ADC配置
  * @param  无
  * @retval 无
  */
static void MQ135_ADC_Mode_Config(void)
{
    RCC_PeriphCLKInitTypeDef ADC_CLKInit;
    // 开启ADC时钟
    ADC_CLKInit.PeriphClockSelection=RCC_PERIPHCLK_ADC;	       //ADC外设时钟
    ADC_CLKInit.AdcClockSelection=RCC_ADCPCLK2_DIV6;           //分频因子6时钟为72M/6=12MHz
    HAL_RCCEx_PeriphCLKConfig(&ADC_CLKInit);                   //设置ADC时钟
   
    ADC_Handle.Instance=MQ135_ADC;
    ADC_Handle.Init.DataAlign=ADC_DATAALIGN_RIGHT;             //右对齐
    ADC_Handle.Init.ScanConvMode=DISABLE;                      //非扫描模式
    ADC_Handle.Init.ContinuousConvMode=ENABLE;                 //连续转换
    ADC_Handle.Init.NbrOfConversion=1;                         //1个转换在规则序列中 也就是只转换规则序列1 
    ADC_Handle.Init.DiscontinuousConvMode=DISABLE;             //禁止不连续采样模式
    ADC_Handle.Init.NbrOfDiscConversion=0;                     //不连续采样通道数为0
    ADC_Handle.Init.ExternalTrigConv=ADC_SOFTWARE_START;       //软件触发
    HAL_ADC_Init(&ADC_Handle);                                 //初始化 
 
  /*---------------------------------------------------------------------------*/
    ADC_Config.Channel      = MQ135_ADC_CHANNEL;
    ADC_Config.Rank         = 1;
    // 采样时间间隔	
    ADC_Config.SamplingTime = ADC_SAMPLETIME_55CYCLES_5 ;
    // 配置 ADC 通道转换顺序为1，第一个转换，采样时间为3个时钟周期
    HAL_ADC_ConfigChannel(&ADC_Handle, &ADC_Config);
	/* 执行ADC 自校准 */
    HAL_ADCEx_Calibration_Start(&ADC_Handle);
		
    HAL_ADC_Start_IT(&ADC_Handle);
}

/**
  * @brief  ADC中断配置
  * @param  无
  * @retval 无
  */
static void MQ135_ADC_NVIC_Config(void)
{
    HAL_NVIC_SetPriority(MQ135_ADC_IRQ, 0, 0);
    HAL_NVIC_EnableIRQ(MQ135_ADC_IRQ);
}

/**
  * @brief  空气检测模块初始化
  * @param  无
  * @retval 无
  */
void MQ135_Init(void)
{
    MQ135_GPIO_Config();
    MQ135_ADC_Mode_Config();
    MQ135_ADC_NVIC_Config();
}

/**
  * @brief  转换完成中断回调函数（非阻塞模式）
  * @param  AdcHandle : ADC句柄
  * @retval 无
  */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* AdcHandle)
{
    /* 获取结果 */
    ADC_ConvertedValue = HAL_ADC_GetValue(AdcHandle);
}

float vrl = 0;
float Rs;
float ppm = 0;
/**
  * @brief  求ppm
  * @param  无
  * @retval ppm
  * @note
  * 根据手册提供的各污染气体灵敏度 拟合成幂函数
  * 需要根据Rs/R0推算ppm，所以拟合函数时，x轴为Rs/R0，y轴为ppm，推导出y=ax^b
  * 图表没有每个点对应具体数值只能大致估计，所以测量值存在误差，想要完全精确请根据环境做多次标定
  */
uint16_t MQ135_Get_PPM(void)
{
    vrl = ((float)ADC_ConvertedValue) * (VC / 4096.0f);
    Rs = (float)(VC - vrl) * (float)RL / vrl;
    {
        float ratio = (float)(Rs / R0);
        if(ratio <= 0.0f) ratio = 1e-6f;
        ppm = (float)A * expf(((float)B) * logf(ratio));
    }
    if(ppm < 0.0f) return 0;
    return (uint16_t)ppm;
}

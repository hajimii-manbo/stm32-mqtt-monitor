#include "adc.h"
extern void Error_Handler(void);
ADC_HandleTypeDef hadc3;

//ADC3初始化
void MX_ADC3_Init(void)
{
	hadc3.Instance = ADC3;
	hadc3.Init.ScanConvMode = ADC_SCAN_DISABLE; //禁止扫描模式
	hadc3.Init.DiscontinuousConvMode = DISABLE; //禁止非持续扫描
	hadc3.Init.ContinuousConvMode = DISABLE; //禁止持续扫描
	hadc3.Init.ExternalTrigConv = ADC_SOFTWARE_START; //软件开启
	hadc3.Init.DataAlign = ADC_DATAALIGN_RIGHT; //右对齐
	hadc3.Init.NbrOfConversion = 1; //转换数量为1
	if(HAL_ADC_Init(&hadc3) != HAL_OK)
	{
		Error_Handler();
	}
	
	//配置常规通道
	ADC_ChannelConfTypeDef sConfig = {0};
	sConfig.Channel = ADC_CHANNEL_4;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
	if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
		Error_Handler();
}


void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{
	if(adcHandle->Instance == ADC3)
	{
		__HAL_RCC_ADC3_CLK_DISABLE();
		
		HAL_GPIO_DeInit(GPIOF, GPIO_PIN_6|GPIO_PIN_8);
	}
}

//光敏电阻
uint32_t Get_ADC3_Light(void)
{
	ADC_ChannelConfTypeDef sConfig = {0};
	sConfig.Channel = ADC_CHANNEL_6;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
	HAL_ADC_ConfigChannel(&hadc3, &sConfig);
	
	uint32_t ADC_data = 0;
	//开始ADC转换
	HAL_ADC_Start(&hadc3);
	
	//等待转换完成
	if(HAL_ADC_PollForConversion(&hadc3, 100) == HAL_OK) //轮询，最多100ms
	{
		//如果转换成功，读取ADC值
		ADC_data = (HAL_ADC_GetValue(&hadc3) * 100) / 4095;
	}
	
	//停止ADC转换
	HAL_ADC_Stop(&hadc3);
	
	return ADC_data;
}

//热敏电阻
uint32_t Get_ADC3_Thermistor(void)
{
	ADC_ChannelConfTypeDef sConfig = {0};
	sConfig.Channel = ADC_CHANNEL_4;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
	HAL_ADC_ConfigChannel(&hadc3, &sConfig);
	
	uint32_t ADC_data = 0;
	//开始ADC转换
	HAL_ADC_Start(&hadc3);
	
	//等待转换完成
	if(HAL_ADC_PollForConversion(&hadc3, 100) == HAL_OK) //轮询，最多100ms
	{
		//如果转换成功，读取ADC值
		ADC_data = (HAL_ADC_GetValue(&hadc3) * 100) / 4095;
	}
	
	//停止ADC转换
	HAL_ADC_Stop(&hadc3);
	
	return ADC_data;
}

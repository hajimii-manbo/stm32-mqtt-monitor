#include "mq2.h"
ADC_HandleTypeDef adc1;

//PA6 ADC1的通道6
void MX_MQ2_Init(void)
{
	//ADC1初始化
	adc1.Instance = ADC1;
	adc1.Init.ScanConvMode = ADC_SCAN_DISABLE; //禁止扫描模式
	adc1.Init.ContinuousConvMode = DISABLE; //禁止连续扫描
	adc1.Init.DiscontinuousConvMode = DISABLE; //禁止非连续扫描
	adc1.Init.ExternalTrigConv = ADC_SOFTWARE_START; //通过软件开启
	adc1.Init.DataAlign = ADC_DATAALIGN_RIGHT; //右对齐
	adc1.Init.NbrOfConversion = 1;//转换数量为1
	HAL_ADC_Init(&adc1);
	
	//配置常规通道
	ADC_ChannelConfTypeDef sConfig = {0};
	sConfig.Channel = ADC_CHANNEL_6; 
	sConfig.Rank = ADC_REGULAR_RANK_1; //设置通道排名为1
	sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5; //设置采样时间
	HAL_ADC_ConfigChannel(&adc1, &sConfig);
}

void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{
	if(adcHandle->Instance == ADC1)
	{
		//使能时钟
		__HAL_RCC_ADC1_CLK_ENABLE();
		__HAL_RCC_GPIOA_CLK_ENABLE();
	
		//gpio配置
		GPIO_InitTypeDef gpio = {0};
		gpio.Pin = GPIO_PIN_6;
		gpio.Mode = GPIO_MODE_ANALOG; //模拟输入
		HAL_GPIO_Init(GPIOA, &gpio);
	}
	if(adcHandle->Instance == ADC3)
	{
		//使能时钟
		__HAL_RCC_ADC3_CLK_ENABLE();
		__HAL_RCC_GPIOF_CLK_ENABLE();
		
		//gpio配置
		GPIO_InitTypeDef GPIO_InitStruct = {0};
		GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_8;
		GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
		HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
	}
	
}

uint32_t Get_mq2_value(void)
{
	uint32_t ADC_data = 0;
	//开启ADC转换
	HAL_ADC_Start(&adc1);
	
	//等待ADC转换结果
	if(HAL_ADC_PollForConversion(&adc1, 100) == HAL_OK) //轮询，最多100ms
	{
		//如果转换成功，读取ADC值
		ADC_data = HAL_ADC_GetValue(&adc1);
	}
	
	//停止ADC转换
	HAL_ADC_Stop(&adc1);
	
	return ADC_data;
}
#include "dht11.h"
#include "delay.h"

#define DHT11_PORT GPIOA
#define DHT11_PIN GPIO_PIN_5
#define DHT11_SET_HIGH HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET)
#define DHT11_SET_LOW HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET)
#define DHT11_READ_PIN HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN)
#define my_delay_ms(ms) HAL_Delay(ms)
#define my_delay_us(us) delay_us(us)

//输出模式
void DHT11_OUT_MODE(void)
{
	//初始化时钟
	__HAL_RCC_GPIOA_CLK_ENABLE();
	
	//GPIO初始化
	GPIO_InitTypeDef GPIO_Init = {0};
	GPIO_Init.Pin = DHT11_PIN;
	GPIO_Init.Mode = GPIO_MODE_OUTPUT_PP; //推挽输出
	GPIO_Init.Pull = GPIO_NOPULL;
	GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(DHT11_PORT, &GPIO_Init);
}

//输入模式
void DHT11_IN_MODE(void)
{
	//初始化时钟
	__HAL_RCC_GPIOA_CLK_ENABLE();
	
	//GPIO初始化
	GPIO_InitTypeDef GPIO_Init = {0};
	GPIO_Init.Pin = DHT11_PIN;
	GPIO_Init.Mode = GPIO_MODE_INPUT; //输入
	GPIO_Init.Pull = GPIO_NOPULL;
	GPIO_Init.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(DHT11_PORT, &GPIO_Init);
}

//启动DHT11
void DHT11_start(void)
{
	//1.设置输出模式
	DHT11_OUT_MODE();
	//2.拉低数据总线
	DHT11_SET_LOW;
	//3.延时18ms以上
	my_delay_ms(20);
	//4.拉高数据总线
	DHT11_SET_HIGH;
	//5.延时20~40us
	my_delay_us(35);
}

//检查DHT11
int DHT11_check(void)
{
	int count = 0;
	//设置输入模式
	DHT11_IN_MODE();
	
	//等待DHT11拉低总线(循环判断是高电平 拉低就退出)
	while(DHT11_READ_PIN && count < 100)
	{
		count++;
		my_delay_us(1);
	}
	
	if(count > 100)
		return 0;//超时
	else
		count = 0;
	
	//等待DHT11拉低80us
	while(!DHT11_READ_PIN && count < 100)
	{
		count++;
		my_delay_us(1);
	}
	
	if(count < 100)
		return 1;
	return 0; //表示DHT11没有插好
}

//DHT11的初始化
uint8_t DHT11_init(void)
{
	//1.设置输出模式
	DHT11_OUT_MODE();
	//2.设置默认高电平
	DHT11_SET_HIGH;
	//3.发起起始信号
	DHT11_start();
	
	//4.检测DHT11是否准备好
	return DHT11_check();
}

//DHT11读取一位二进制位
uint8_t DHT11_read_bit(void)
{
	int count = 0;
	//1.准备接收数据
	while(DHT11_READ_PIN && count < 100)
	{
		count++;
		my_delay_us(1);
	}
	if(count > 100)
		return 2; //失败
	else
		count = 0;
	
	//2.DHT11开始传输数据(拉低总线80us，拉高总线表示传输完成)
	while(!DHT11_READ_PIN && count < 100)
	{
		count++;
		my_delay_us(1);
	}
	if(count > 100)
		return 2; //失败
	
	//3.等待数据稳定(延时40us)
	my_delay_us(40);
	
	//4.读取IO电平
	return DHT11_READ_PIN;
}

//读取一个字节(高位先进)
uint8_t DHT11_read_byte(void)
{
	int i = 0;
	uint8_t data = 0;
	for(i = 0; i < 8; i++)
	{
		data = data << 1; //先左移一位
		data |= DHT11_read_bit(); //和新读取位与
	}
	
	return data;
}

//读取完整的温湿度
uint8_t DHT11_read_data(uint8_t *hum, uint8_t *temp)
{
	uint8_t buf[5] = {0};
	//发送起始信号
	DHT11_start();
	
	//检查设备是否插好
	if (DHT11_check())
	{
		int i = 0;
		for(i = 0; i < 5; i++)
		{
			buf[i] = DHT11_read_byte();
		}
		
		//校验
		if((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4])
		{
			*hum = buf[0];//只读取湿度整数部分
			*temp = buf[2];//只读取温度整数部分
			return 1;
		}
	}
	
	return 0;
}

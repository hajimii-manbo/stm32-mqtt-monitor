#include "stm32f1xx.h"
#include <stdio.h>
#include "led.h"
#include "beep.h"
#include "key.h"
#include "uart.h"
#include "string.h"
#include "iwdg.h"
#include "wwdg.h"
#include "btimer.h"
#include "sg90.h"
#include "delay.h"
#include "dht11.h"
#include "oled.h"
#include "i2c.h"
#include "mq2.h"
#include "adc.h"
#include "uart_4G.h"
#include "hw.h"

void SystemClock_Config(void); // 实现沿用第04章，保持72 MHz系统时钟。
void Error_Handler(void);      // 实现沿用原工程。

// 错误处理：时钟配置失败时进入此函数，停止后续操作。
void Error_Handler(void) // 定义错误处理函数，无参数、无返回值。
{ // 错误处理函数开始。
    __disable_irq(); // 关闭可屏蔽中断，使程序停留在错误处理流程中。
    while (1) // 持续循环，等待调试人员检查错误原因。
    { // 错误等待循环开始。
    } // 错误等待循环结束，本程序会一直重复该空循环。
} // 错误处理函数结束。

// 系统时钟配置：使用开发板的8 MHz外部晶振，经PLL倍频后得到72 MHz系统时钟。
void SystemClock_Config(void) // 定义系统时钟配置函数，无参数、无返回值。
{ // 系统时钟配置函数开始。
    RCC_OscInitTypeDef RCC_OscInitStruct = {0}; // 创建振荡器与PLL配置结构体，所有成员初始化为0。
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0}; // 创建系统与总线时钟配置结构体，所有成员初始化为0。

    // 先配置外部高速晶振HSE和PLL，再切换系统时钟来源。
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE; // 选择本次需要配置的振荡器：HSE。
    RCC_OscInitStruct.HSEState = RCC_HSE_ON; // 启用HSE晶振模式，使用开发板上的外部晶振。
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1; // HSE不分频，向PLL提供8 MHz输入。
    RCC_OscInitStruct.HSIState = RCC_HSI_ON; // 填写HSI开启状态；本次未选择HSI，该字段不会生效。
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON; // 启用PLL锁相环倍频器。
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE; // 选择HSE作为PLL的时钟来源。
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9; // 设置PLL为9倍频：8 MHz × 9 = 72 MHz。
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) // 应用振荡器与PLL配置，并检查返回状态。
    { // 配置失败时进入此分支。
        Error_Handler(); // 调用错误处理函数，停止后续配置。
    } // 振荡器配置结果检查结束。

    // 配置系统时钟及AHB、APB总线的分频关系。
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK // 指定更新AHB时钟和系统时钟。
                  |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2; // 同时指定更新APB1和APB2总线时钟。
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK; // 使用72 MHz的PLL输出作为系统时钟。
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1; // AHB不分频，HCLK为72 MHz。
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2; // APB1二分频，PCLK1为36 MHz。
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1; // APB2不分频，PCLK2为72 MHz。

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) // 应用时钟配置，将Flash访问延迟设为2个等待周期，并检查结果。
    { // 时钟切换或分频配置失败时进入此分支。
        Error_Handler(); // 调用错误处理函数，停止后续运行。
    } // 系统与总线时钟配置结果检查结束。
} // 系统时钟配置函数结束。

int main(void)
{
    enum
    {
        MQTT_STARTUP_INTERVAL_MS = 500,
        ADC_INTERVAL_MS = 500,
        DHT_INTERVAL_MS = 2000,
        REPORT_INTERVAL_MS = 4000,
        AUTO_TEMP_THRESHOLD_C = 25,
        AUTO_HUM_THRESHOLD_PERCENT = 80,
        AUTO_MQ2_THRESHOLD_ADC = 1000,
        SG90_FORWARD_PULSE = 50  // 每计数 10 us，50 对应 0.5 ms，连续旋转舵机正转。
    };
    static const char *const mqtt_startup[] = {
        "AT+MDISCONNECT\r\n",                      // 关闭旧会话及 TCP 连接。
        "AT+MQTTCLIENT=\"Jimi\"\r\n",               // 设置 MQTT 客户端编号。
        "AT+MIPSTART=\"47.108.215.227\",1883,3\r\n", // 建立 TCP 连接。
        "AT+MCONNECT=1,60\r\n",                     // 建立 MQTT 会话，保活 60 秒。
        "AT+MSUB=\"DOWN\",0\r\n",                    // 订阅网页下发的控制主题。
        "AT+MPUB=\"UP\",0,0,\"hello web\"\r\n"       // 发布启动测试消息。
    };
    // 每项是横坐标、起始页、字形编号。末尾的状态字在主循环里更新。
    static const uint8_t oled_labels[][3] = {
        {20, 0, 12}, {40, 0, 13},                                       // 连接
        {10, 3, 18}, {30, 3, 19}, {50, 3, 22}, {70, 3, 23}, {87, 3, 26}, // 自动模式：
        {10, 6, 20}, {30, 6, 21}, {50, 6, 22}, {70, 6, 23}, {87, 6, 26}  // 上传模式：
    };
    const size_t startup_count = sizeof(mqtt_startup) / sizeof(mqtt_startup[0]);
    volatile uint8_t *const rx_ready = &uart2_recv_flag;
    size_t startup_step = 0;
    uint32_t startup_tick = 0;
    uint8_t starting = 1U;
    uint8_t mqtt_connected = 0U;
    uint32_t last_adc_tick = 0;
    uint32_t last_dht_tick = 0;
    uint32_t last_report_tick = 0;
    uint32_t mq2_data = 0;
    uint32_t light_data = 0;
    uint32_t therm_data = 0;
    uint8_t hum = 0;
    uint8_t temp = 0;
    uint8_t report_enabled = 0;
    uint8_t auto_mode = 0;
    uint8_t oled_enabled = 1U;
    uint8_t oled_drawn_status[4] = {0};
    size_t label_index;

    // 先建立系统时基，再初始化 DHT11 使用的微秒计时器和各外设。
    HAL_Init();
    SystemClock_Config();
    delay_init();
    led0_init();
    led1_init();
    beep_init();
    MX_MQ2_Init();
    MX_ADC3_Init();
    sg90_init();
    hw_init();
    uart1_init(115200); // 调试日志通过 printf 输出到串口1。
    uart2_init(115200); // 串口2负责向 4G 模块发送 AT 命令并接收回包。

    // OLED_Init() 会开启显示并清屏，固定文字只画一次。
    MX_I2C1_Init();
    OLED_Init();
    for (label_index = 0; label_index < sizeof(oled_labels) / sizeof(oled_labels[0]); label_index++)
    {
        uint8_t x = oled_labels[label_index][0];
        uint8_t page = oled_labels[label_index][1];
        uint8_t glyph = oled_labels[label_index][2];
        OLED_ShowCN(x, page, glyph);
    }

    while (1)
    {
        char rx_text[RX_BUF_LEN + 1] = {0};
        char tx_buf[160];
        int tx_len = 0;
        uint32_t now = HAL_GetTick();
        uint8_t detected;

        if (starting && startup_step == startup_count &&
            now - startup_tick >= MQTT_STARTUP_INTERVAL_MS)
            starting = 0U;

        // USART2 中断写入 RxBuff2 后置位。关中断期间取走快照并清标志，
        // 避免复制和清标志之间被新回包打断。打印、解析和发送均在恢复中断后执行。
        if (*rx_ready != 0U)
        {
            uint32_t primask = __get_PRIMASK();
            __disable_irq();
            memcpy(rx_text, RxBuff2, RX_BUF_LEN);
            *rx_ready = 0U;
            __set_PRIMASK(primask);
            printf(starting ? "4G AT RX: %s\r\n" : "4G RX: %s\r\n", rx_text);
            if (strstr(rx_text, "+MCONNECT: SUCCESS") != NULL)
                mqtt_connected = 1U;
        }

        if (oled_enabled)
        {
            // 连接过程中只显示“连接”。启动流程结束还未收到成功回包时显示“失败”，
            // 较晚到达的 +MCONNECT: SUCCESS 仍可将它更新为“成功”。
            uint8_t connection_glyph = mqtt_connected ? 14U : (starting ? 0U : 16U);
            const uint8_t status[][3] = {
                {60, 0, connection_glyph},                                    // 成 / 失
                {80, 0, connection_glyph ? connection_glyph + 1U : 0U},        // 功 / 败
                {100, 3, auto_mode ? 24U : 25U},                              // 开 / 关
                {100, 6, report_enabled ? 24U : 25U}                          // 开 / 关
            };
            size_t status_index;

            // 只绘制变化的字。休眠时保留上次显示记录，唤醒后补绘期间发生的变化。
            for (status_index = 0; status_index < sizeof(status) / sizeof(status[0]); status_index++)
            {
                uint8_t glyph = status[status_index][2];
                if (glyph != 0U && glyph != oled_drawn_status[status_index])
                {
                    uint8_t x = status[status_index][0];
                    uint8_t page = status[status_index][1];
                    OLED_ShowCN(x, page, glyph);
                    oled_drawn_status[status_index] = glyph;
                }
            }
        }

        now = HAL_GetTick();
        if (starting)
        {
            // 第一条立即发送，每条发送完成后统一等待 500 ms，期间继续读取回包。
            // 最后一条的等待结束后进入正常工作循环。
            if (startup_step < startup_count &&
                (startup_step == 0U || now - startup_tick >= MQTT_STARTUP_INTERVAL_MS))
            {
                const char *command = mqtt_startup[startup_step];
                printf("4G AT TX step %lu\r\n", (unsigned long)startup_step);
                HAL_UART_Transmit(&huart2, (uint8_t *)command,
                                  (uint16_t)strlen(command), HAL_MAX_DELAY);
                startup_tick = HAL_GetTick();
                startup_step++;
            }
            HAL_Delay(10U);
            continue;
        }

        // HAL_GetTick() 是无符号毫秒计数。用时间差判断周期可跨越计数回绕。
        // ADC 和 DHT11 分别采样。DHT11 读取失败时驱动会保留上次读数。
        detected = hw_human_detected();
        if (now - last_adc_tick >= ADC_INTERVAL_MS)
        {
            last_adc_tick = now;
            mq2_data = Get_mq2_value();
            light_data = Get_ADC3_Light();
            therm_data = Get_ADC3_Thermistor();
        }
        if (now - last_dht_tick >= DHT_INTERVAL_MS)
        {
            last_dht_tick = now;
            DHT11_read_data(&hum, &temp);
        }

        if (rx_text[0] != '\0')
        {
            // 模块回包示例：+MSUB: "DOWN",9 bytes,"getdata:1"
            // 在回包文本里找指令前缀。getedata 是旧拼法，继续兼容。
            char *command = strstr(rx_text, "getdata:");
            unsigned int value;

            if (command == NULL)
                command = strstr(rx_text, "getedata:");
            if (command != NULL && sscanf(strchr(command, ':') + 1, "%u", &value) == 1 && value <= 1U)
            {
                report_enabled = (uint8_t)value;
                last_report_tick = now; // 重新计时，开启后第一个报告在 4 秒后发送。
                printf("Auto report: %s\r\n", report_enabled ? "ON" : "OFF");
            }

            command = strstr(rx_text, "auto:");
            if (command != NULL && sscanf(command, "auto:%u", &value) == 1 && value <= 1U)
                auto_mode = (uint8_t)value;

            command = strstr(rx_text, "set:");
            if (command != NULL)
            {
                char device[16];
                unsigned int device_id;

                // set:设备:编号:开关。LED0、蜂鸣器、SG90 和 OLED 的编号都是 1。
                if (sscanf(command, "set:%15[^:]:%u:%u", device, &device_id, &value) == 3)
                {
                    unsigned int ack_status = 0;
                    if (device_id == 1U && value <= 1U)
                    {
                        ack_status = 1;
                        if (strcmp(device, "led") == 0)
                            (value ? led0_on : led0_off)();
                        else if (strcmp(device, "beep") == 0)
                            (value ? beep_on : beep_off)();
                        else if (strcmp(device, "sg90") == 0)
                        {
                            if (value)
                                sg90_start(SG90_FORWARD_PULSE);
                            else
                                sg90_stop();
                        }
                        else if (strcmp(device, "oled") == 0)
                        {
                            // 0 让整屏休眠，1 唤醒。休眠时仍然处理 MQTT 和设备控制。
                            if (value)
                                OLED_ON();
                            else
                                OLED_OFF();
                            oled_enabled = (uint8_t)value;
                        }
                        else
                            ack_status = 0;
                    }

                    // ack:设备:编号:结果。最后一项 1 表示命令已执行，0 表示失败。
                    // 开灯和关灯成功都会返回 ack:led:1:1，灯的状态在 Data 中上报。
                    tx_len = snprintf(tx_buf, sizeof(tx_buf),
                                      "AT+MPUB=\"UP\",0,0,\"ack:%s:%u:%u\"\r\n",
                                      device, device_id, ack_status);
                }
            }
        }

        if (auto_mode)
        {
            // 阈值使用最近一次采样的数据。超过阈值开启，等于或低于阈值关闭。
            uint8_t sg90_should_run = temp > AUTO_TEMP_THRESHOLD_C;
            uint8_t led1_should_on = hum > AUTO_HUM_THRESHOLD_PERCENT;
            uint8_t beep_should_on = mq2_data > AUTO_MQ2_THRESHOLD_ADC;

            // 只在目标状态改变时调用驱动，避免反复启停 PWM 或写入 GPIO。
            if (isSG90 != sg90_should_run)
            {
                if (sg90_should_run)
                    sg90_start(SG90_FORWARD_PULSE);
                else
                    sg90_stop();
            }
            if (isLED_1 != led1_should_on)
                (led1_should_on ? led1_on : led1_off)();
            if (isBEEP != beep_should_on)
                (beep_should_on ? beep_on : beep_off)();

            // LED0 继续跟随人体检测。开启自动模式时，以联动结果为准。
            if (isLED_0 != detected)
                (detected ? led0_on : led0_off)();
        }

        // Data 依次包含温度、湿度、人体检测、MQ2、光敏、热敏、LED0、SG90、蜂鸣器。
        // 如果本轮有 ACK，先发 ACK，到期的 Data 在下一轮继续处理。
        if (tx_len == 0 && report_enabled && now - last_report_tick >= REPORT_INTERVAL_MS)
        {
            last_report_tick = now;
            tx_len = snprintf(tx_buf, sizeof(tx_buf),
                              "AT+MPUB=\"UP\",0,0,\"Data:%u:%u:%u:%lu:%lu:%lu:%lu:%lu:%lu\"\r\n",
                              (unsigned int)temp, (unsigned int)hum, (unsigned int)detected,
                              (unsigned long)mq2_data, (unsigned long)light_data,
                              (unsigned long)therm_data, (unsigned long)isLED_0,
                              (unsigned long)isSG90, (unsigned long)isBEEP);
        }

        // snprintf 返回完整文本的长度。缓冲区足够时，发送实际字符且不发送末尾的 NUL。
        if (tx_len > 0 && tx_len < (int)sizeof(tx_buf))
            HAL_UART_Transmit(&huart2, (uint8_t *)tx_buf, (uint16_t)tx_len, HAL_MAX_DELAY);

        HAL_Delay(20U); // 短延时让主循环能持续处理下行，4 秒上报周期由时基单独计算。
    }
}

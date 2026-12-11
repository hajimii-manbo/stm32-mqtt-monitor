# STM32 MQTT 设备监控系统

基于 STM32F103 的智能传感器节点，配套浏览器端 MQTT 监控页面。设备通过 4G 模组以 MQTT 协议上报环境数据，网页端实时展示并远程反控板载外设。

## 系统架构

```
┌────────────────────┐   MQTT (UP/DOWN)   ┌──────────────┐   WebSocket   ┌──────────────┐
│  STM32F103 固件     │ ────────────────►  │  MQTT Broker │ ────────────► │  浏览器监控页  │
│  4G 模组 AT 指令     │ ◄────────────────  │  :9001 /mqtt │ ◄──────────── │  web/        │
└────────────────────┘      控制指令        └──────────────┘               └──────────────┘
```

- `firmware/` — STM32 固件（Keil MDK 工程，HAL 库）
- `web/` — 浏览器监控与反控页面（原生 HTML/JS + MQTT.js）

## 功能

### 数据采集与上报

固件周期性采集以下数据，并按 4 秒一次的频率通过 `UP` 主题上报：

| 数据项 | 来源 | 采集周期 |
|---|---|---|
| 温度、湿度 | DHT11 | 2 s |
| MQ2 可燃气体 | ADC | 0.5 s |
| 光敏强度 | ADC | 0.5 s |
| 热敏电阻 | ADC | 0.5 s |
| 人体检测 | GPIO | 实时 |
| LED0 / LED1 / SG90 / 蜂鸣器状态 | 软件变量 | 随上报输出 |

上报报文格式：

```
Data:温度:湿度:人体检测:MQ2:光敏:热敏:LED0:SG90:蜂鸣器
```

### 本地 OLED 显示

SSD1306 OLED（I2C）实时显示温湿度、气体浓度与设备状态，支持通过远程指令休眠/唤醒整屏。

### 自动联动模式

开启后按阈值自动驱动执行器（阈值定义在 `User/main.c`）：

| 条件 | 动作 | 默认阈值 |
|---|---|---|
| 温度 > 阈值 | SG90 舵机转动散热 | 25 ℃ |
| 湿度 > 阈值 | LED1 点亮 | 80 %RH |
| MQ2 > 阈值 | 蜂鸣器报警 | ADC 1000 |
| 检测到人体 | LED0 点亮 | 实时 |

### 远程反控

网页端向 `DOWN` 主题下发指令，固件解析后执行并回 `ack:` 应答：

| 指令 | 说明 |
|---|---|
| `set:led:1:1` | 开 LED0（`beep` / `sg90` / `oled` 同理，末位 0 为关闭） |
| `auto:1` | 开启自动联动模式（`auto:0` 关闭） |
| `getdata:1` | 开启周期上报（`getdata:0` 关闭） |

设备执行结果以 `ack:设备:编号:结果` 返回，`1` 为成功。

### 硬件看门狗

工程启用 IWDG 独立看门狗与 WWDG 窗口看门狗，异常时复位系统。

## 目录结构

```
.
├── firmware/                      # STM32 固件（Keil 工程）
│   ├── Project/
│   │   └── 00_code.uvprojx        # Keil MDK 工程文件
│   ├── User/                      # 应用层与驱动
│   │   ├── main.c                 # 主循环：采集、上报、指令解析、自动联动
│   │   ├── uart_4G.c/.h           # 4G 模组 AT 指令与 MQTT 收发
│   │   ├── hw.c/.h                # 人体检测等业务逻辑
│   │   ├── dht11.c / mq2.c / adc.c / oled.c / sg90.c
│   │   ├── led.c / beep.c / key.c / i2c.c
│   │   ├── btimer.c / tim3_pwm.c / iwdg.c / wwdg.c
│   │   └── uart.c / delay.c
│   └── Core/
│       ├── CMSIS/                 # 启动文件与 CMSIS 头文件
│       └── STM32F1xx_HAL_Driver/  # ST HAL 库
└── web/                           # 浏览器监控端
    ├── index.html                 # 设备监控主页面
    ├── v2.html                    # 监控页面 v2
    ├── mqtt-v2.js                 # MQTT 连接、订阅 UP、下发 DOWN
    ├── mqtt-test.js               # 连通性测试脚本
    └── mqtt-5.10.4.min.js         # MQTT.js 第三方库
```

## 环境要求

- **固件**：Keil MDK-ARM 5（Arm Compiler）、STM32F103xx 器件支持包
- **网页端**：现代浏览器；本机需可达 MQTT Broker 的 WebSocket 端口 `9001`
- **硬件**：STM32F103 开发板、4G 模组（AT 指令 + MQTT）、DHT11、MQ2、SG90 舵机、SSD1306 OLED、LED、蜂鸣器

## 使用说明

### 固件

1. 用 Keil MDK 打开 `firmware/Project/00_code.uvprojx`；
2. 确认 4G 模组要连接的 Broker 地址与端口（硬编码在 `User/main.c` 的 `mqtt_startup[]` 初始化指令中）；
3. 编译并下载到开发板；
4. 上电后设备会依次执行 AT 初始化、订阅 `DOWN` 主题，并发布 `hello web` 作为上线标记。

### 网页端

1. 启动一个支持 WebSocket 的 MQTT Broker（如 EMQX / Mosquitto 开启 ws 监听 `9001`，路径 `/mqtt`）；
2. 浏览器打开 `web/index.html`（或 `web/v2.html`）；
3. 页面通过 `ws://<broker主机>:9001/mqtt` 连接，订阅 `UP` 接收设备数据，向 `DOWN` 下发控制指令；
4. 本地直接双击打开 HTML 时，页面会回退到内置的备用 Broker 地址，可在 JS 中按需修改。

## 说明

- `firmware/Project/Objects`、`Listings` 为 Keil 编译输出（`.o`/`.axf`/`.hex`/`.map` 等），已通过 `.gitignore` 排除，不入库；克隆后用 Keil 打开工程重新编译即可生成可烧录的 `.hex`；
- MQTT 主题固定为 `UP`（设备 → 页面）与 `DOWN`（页面 → 设备），设备侧 AT 指令以 QoS 0 收发，网页端 MQTT.js 可按需提高；
- 传感器数值为原始 ADC 读数或 DHT11 整型值，未做单位换算标定；
- 本仓库为课程实践项目，代码含中文注释，硬件引脚配置以实际开发板接线为准。

## 许可

课程作业代码，仅供学习交流使用。

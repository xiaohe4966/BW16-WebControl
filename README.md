# BW16-WebControl

RTL8720DN (BW16-Kit) WiFi 网页控制台 — Arduino 实现

## 功能特性

- **WiFi AP 模式**：板子自己发射热点，手机 / 电脑直连控制
- **中文 Web UI**：零外部依赖，HTML 内嵌在代码里，无需 SD 卡
- **HTTP 轮询**：稳定可靠，无需 WebSocket 库
- **GPIO 控制**：板载 LED + 3 路 GPIO 扩展输出
- **计数器演示**：+1 / -1 / 归零
- **模拟扫描**：WiFi 扫描交互演示
- **实时状态**：在线状态 / 延迟 / 运行时间

---

## 快速开始

### 硬件

- BW16-Kit 开发板（RTL8720DN 芯片）
- MicroUSB 数据线连接电脑

### 软件

**1. 安装板子支持包**

打开 Arduino IDE → 文件 → 设置 → 附加开发板管理器网址，添加：

```
https://raw.githubusercontent.com/Ai-Thinker-Open/Ai-Thinker-Open.github.io/master/package_ai-thinker_index.json
```

然后：工具 → 开发板 → 开发板管理器 → 搜索 `Ai-Thinker BW16` → 安装

**2. 安装库**

草图 → 包含库 → 库管理器，搜索并安装：
- `ArduinoJson`（v6.x 或 v7.x）

**3. 配置板子参数**

| 参数 | 设置值 |
|------|--------|
| 工具 → 开发板 | `Ai-Thinker BW16` |
| 上传速度 | `921600` |
| CPU 频率 | `200 MHz` |
| Flash 大小 | `4MB (32Mb)` |

**4. 上传代码**

用 Arduino IDE 打开 `BW16-WebControl.ino`，点击上传按钮。

**5. 连接控制**

上传完成后，串口监视器（115200 波特率）会看到类似输出：

```
[OK] AP started
[OK] AP IP: 192.168.43.1
[OK] HTTP server started on port 80
========== BW16 Web Control Ready ==========
Connect to WiFi: BW16-CTRL
Visit: http://192.168.43.1
==========================================
```

然后：
1. 手机或电脑连接 WiFi：**`BW16-CTRL`**（密码：**`12345678`**）
2. 打开浏览器，访问：**`http://192.168.43.1`**

---

## 工作原理

```
浏览器 (HTML+JS)
    ↓ HTTP GET /status （每 2 秒轮询状态）
    ↓ HTTP GET /api?action=xxx （点击按钮时）
BW16 TCP 服务器 → 解析请求 → 控制 GPIO → 返回 JSON
```

整个 Web 界面全部内嵌在代码中，不依赖任何外部文件。

## HTTP 接口

| 接口 | 说明 |
|------|------|
| `GET /` | 返回中文 Web 控制台页面 |
| `GET /status` | 返回 JSON 格式完整状态 |
| `GET /api?action=xxx` | 执行命令，返回 JSON |

支持的 action 参数：

| action | 功能 |
|--------|------|
| `led_toggle` | 切换板载 LED |
| `gp1_toggle` | 切换 GPIO 输出 1（D4） |
| `gp2_toggle` | 切换 GPIO 输出 2（D5） |
| `gp3_toggle` | 切换 GPIO 输出 3（D6） |
| `scan` | 触发模拟扫描 |
| `counter_inc` | 计数器 +1 |
| `counter_dec` | 计数器 -1 |
| `counter_reset` | 计数器归零 |
| `reboot` | 重启设备 |

## 修改 WiFi 配置

在 sketch 顶部修改：

```cpp
char AP_SSID[] = "BW16-CTRL";   // WiFi 名称
char AP_PASS[] = "12345678";    // WiFi 密码
char AP_CHANNEL[] = "6";        // WiFi 信道
```

## 引脚对应表

| 功能 | 引脚 | 说明 |
|------|------|------|
| 板载绿色 LED | D10（PA14） | 逻辑反：HIGH = 亮 |
| 扩展输出 1 | D4（PB1） | 可驱动继电器 / LED |
| 扩展输出 2 | D5（PB2） | 可驱动继电器 / LED |
| 扩展输出 3 | D6（PB3） | 可驱动继电器 / LED |
| UART TX | D0（PA7） | 串口通信 |
| UART RX | D1（PA8） | 串口通信 |

## 注意事项

- USB 供电建议 ≥ 500mA，WiFi 发射功率较大
- WiFi AP 覆盖范围约 10-15 米
- 如果上传失败，尝试按住 **BOOT 按钮** 再点击上传按钮
- 轮询间隔可在 JS 代码中修改（默认 2 秒）

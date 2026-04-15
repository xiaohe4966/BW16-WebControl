# BW16-WebControl

> RTL8720DN (BW16-Kit) WiFi AP 网页控制台 — Arduino 实现

一个开箱即用的 WiFi 网页控制方案，让 BW16-Kit 开发板发射热点，手机/电脑直连即可控制 GPIO、LED、计数器等，无需安装任何 App。

---

## ✨ 功能特性

| 功能 | 说明 |
|------|------|
| 📡 **WiFi AP 模式** | 板子自己发射热点，无需路由器 |
| 🌐 **中文 Web UI** | 零外部依赖，HTML 内嵌，无需 SD 卡 |
| 🔄 **HTTP 轮询** | 稳定可靠，兼容性好 |
| 💡 **GPIO 控制** | 板载 LED + 3 路扩展输出 |
| 🔢 **计数器** | +1 / -1 / 归零演示 |
| 📶 **WiFi 扫描** | 模拟扫描交互演示 |
| 📊 **实时状态** | 在线状态 / 延迟 / 运行时间 |
| 📜 **实时日志** | 终端风格日志窗口 |

---

## 🚀 快速开始

### 1️⃣ 硬件准备

- BW16-Kit 开发板（RTL8720DN 芯片）
- MicroUSB 数据线（建议支持数据传输）
- USB 电源 ≥ 500mA（WiFi 发射功率较大）

### 2️⃣ 安装 Arduino 开发板支持

打开 Arduino IDE → **文件** → **首选项** → **附加开发板管理器网址**，添加：

```
https://raw.githubusercontent.com/Ai-Thinker-Open/Ai-Thinker-Open.github.io/master/package_ai-thinker_index.json
```

然后：**工具** → **开发板** → **开发板管理器** → 搜索 `Ai-Thinker BW16` → 安装

### 3️⃣ 配置开发板

| 参数 | 设置值 |
|------|--------|
| 开发板 | `Ai-Thinker BW16` |
| 上传速度 | `921600` |
| CPU 频率 | `200 MHz` |
| Flash 大小 | `4MB (32Mb)` |

### 4️⃣ 上传代码

1. 用 Arduino IDE 打开 `BW16-WebControl.ino`
2. 连接 BW16-Kit 到电脑
3. 点击 **上传** 按钮
4. 如果上传失败，按住 **BOOT 按钮** 再点击上传

### 5️⃣ 连接控制

上传完成后，打开串口监视器（115200 波特率），看到：

```
========================================
✅ BW16 Web Control is READY!
📡 WiFi SSID: BW16-CTRL
🔑 Password: 12345678
🌐 Web Interface: http://192.168.43.1

💡 Connect your phone/computer to the WiFi
   then open the IP address in browser
========================================
```

然后：
1. 手机/电脑连接 WiFi：**`BW16-CTRL`**（密码：**`12345678`**）
2. 打开浏览器，访问：**`http://192.168.43.1`**

---

## 🔧 工作原理

```
┌─────────────────┐
│  浏览器 (HTML+JS) │
└────────┬────────┘
         │ HTTP GET /status     (每 2 秒轮询状态)
         │ HTTP GET /api?action=xxx  (点击按钮)
         ▼
┌─────────────────┐
│  BW16 TCP Server │ → 解析请求 → 控制 GPIO → 返回 JSON
└─────────────────┘
```

整个 Web 界面内嵌在代码中，不依赖任何外部文件。

---

## 📡 HTTP API

| 接口 | 说明 |
|------|------|
| `GET /` | 返回中文 Web 控制台页面 |
| `GET /status` | 返回 JSON 格式完整状态 |
| `GET /api?action=xxx` | 执行命令，返回 JSON |

### 支持的 action 参数

| action | 功能 | 返回示例 |
|--------|------|----------|
| `led_toggle` | 切换板载 LED | `{"type":"led","state":true}` |
| `gp1_toggle` | 切换 GPIO D4 | `{"type":"gpio","pin":1,"state":true}` |
| `gp2_toggle` | 切换 GPIO D5 | `{"type":"gpio","pin":2,"state":true}` |
| `gp3_toggle` | 切换 GPIO D6 | `{"type":"gpio","pin":3,"state":true}` |
| `counter_inc` | 计数器 +1 | `{"type":"counter","value":5}` |
| `counter_dec` | 计数器 -1 | `{"type":"counter","value":4}` |
| `counter_reset` | 计数器归零 | `{"type":"counter","value":0}` |
| `scan` | 触发模拟扫描 | `{"type":"scan_result","count":8}` |
| `reboot` | 重启设备 | `{"type":"reboot","msg":"Rebooting..."}` |

---

## ⚙️ 配置修改

### WiFi AP 配置

在 sketch 顶部修改：

```cpp
char AP_SSID[] = "BW16-CTRL";   // WiFi 名称
char AP_PASS[] = "12345678";    // WiFi 密码（至少 8 位）
char AP_CHANNEL[] = "6";        // WiFi 信道 (1-13)
uint8_t AP_HIDDEN = 0;          // 0 = 广播 SSID, 1 = 隐藏
```

### 引脚对应表

| 功能 | 引脚 | 说明 |
|------|------|------|
| 板载绿色 LED | D10 (PA14) | 逻辑反：LOW = 亮 |
| 扩展输出 1 | D4 (PB1) | 可驱动继电器 / LED |
| 扩展输出 2 | D5 (PB2) | 可驱动继电器 / LED |
| 扩展输出 3 | D6 (PB3) | 可驱动继电器 / LED |
| UART TX | D0 (PA7) | 串口通信 |
| UART RX | D1 (PA8) | 串口通信 |

---

## 🐛 故障排除

| 问题 | 解决方案 |
|------|----------|
| 上传失败 | 按住 **BOOT 按钮** 再点击上传 |
| AP 无法启动 | 检查 USB 供电 ≥ 500mA，尝试更换信道 |
| 手机搜不到 WiFi | 确认串口输出显示 `[OK] WiFi AP started` |
| 网页打不开 | 确认手机已连接 BW16-CTRL，检查 IP 是否正确 |
| 延迟很高 | WiFi 信号弱，靠近板子或更换信道 |

---

## 📁 项目结构

```
BW16-WebControl/
├── BW16-WebControl.ino   # 主程序（含 HTML/CSS/JS）
├── README.md             # 本文档
└── .gitignore            # Git 忽略规则
```

---

## 📝 版本历史

- **v2.0** - 修复 AmebaD 平台 AP 启动问题
  - 修正 `apbegin()` 参数类型（channel 必须是 `char*`）
  - 添加第 4 个参数 `hidden_ssid`
  - 返回值 0 表示成功（非 WL_CONNECTED）
- **v1.0** - 初始版本

---

## 📄 License

MIT License - 自由使用、修改、分发

---

## 🙏 致谢

- [Ai-Thinker BW16 SDK](https://github.com/Ai-Thinker-Open/Ai-Thinker-Open)
- Arduino Community

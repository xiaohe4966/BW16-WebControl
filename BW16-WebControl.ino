#include <Arduino.h>
#include <WiFi.h>

// ============================================================
//  BW16-Kit RTL8720DN  Web Control Center (修复版)
//  平台: AmebaD / RTL8720DN
// ============================================================

// -------------------- WiFi AP 配置 --------------------
char AP_SSID[] = "BW16-CTRL";
char AP_PASS[] = "12345678";
int AP_CHANNEL = 6;

// -------------------- 全局状态 --------------------
WiFiServer server(80);

bool ledState    = false;
bool gp1State    = false;
bool gp2State    = false;
bool gp3State    = false;
int  counter     = 0;
int  scanCount   = 0;
unsigned long bootTime;
bool deviceReady = false;

// -------------------- IP 转字符串 --------------------
String IPAddress2Str(const IPAddress& ip) {
    String s;
    for (int i = 0; i < 4; i++) {
        s += ip[i];
        if (i < 3) s += '.';
    }
    return s;
}

// -------------------- MAC 地址转字符串 --------------------
String macAddressToString(uint8_t* mac) {
    char buf[18];
    sprintf(buf, "%02X:%02X:%02X:%02X:%02X:%02X", 
            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return String(buf);
}

// -------------------- HTTP 响应 --------------------
void sendResponse(WiFiClient& client, const char* body,
                  const char* contentType = "text/plain", int code = 200) {
    client.print("HTTP/1.1 ");
    client.print(code);
    client.println(" OK");
    client.print("Content-Type: ");
    client.println(contentType);
    client.print("Content-Length: ");
    client.println(strlen(body));
    client.println("Connection: close");
    client.println();
    client.print(body);
}

void sendJSON(WiFiClient& client, const String& json) {
    client.print("HTTP/1.1 200 OK\r\n");
    client.print("Content-Type: application/json\r\n");
    client.print("Content-Length: ");
    client.println(json.length());
    client.println("Connection: close\r\n");
    client.println();
    client.print(json);
}

void sendHTML(WiFiClient& client, const String& html) {
    client.print("HTTP/1.1 200 OK\r\n");
    client.print("Content-Type: text/html; charset=utf-8\r\n");
    client.print("Content-Length: ");
    client.println(html.length());
    client.println("Connection: close\r\n");
    client.println();
    client.print(html);
}

// -------------------- 路由解析 --------------------
int parseRoute(const String& line, String& action) {
    if (!line.startsWith("GET ")) return 0;
    int space1 = 4;
    int space2 = line.indexOf(' ', space1);
    if (space2 <= space1) return 0;
    String path = line.substring(space1, space2);
    
    if (path == "/" || path == "/index" || path == "/index.html") return 1;
    if (path == "/status") return 2;
    if (path.startsWith("/api")) {
        int q = path.indexOf('?');
        if (q >= 0) {
            String qs = path.substring(q + 1);
            int eq = qs.indexOf('=');
            if (eq > 0) {
                action = qs.substring(eq + 1);
                // 移除可能的 & 后面的内容
                int amp = action.indexOf('&');
                if (amp > 0) action = action.substring(0, amp);
            }
        }
        return 3;
    }
    return 0;
}

// -------------------- 命令处理 --------------------
String handleCommand(const String& action) {
    String resp;
    if (action == "led_toggle") {
        ledState = !ledState;
        digitalWrite(LED_BUILTIN, ledState ? HIGH : LOW);
        resp = "{\"type\":\"led\",\"state\":" + String(ledState ? "true" : "false") + "}";
    }
    else if (action == "gp1_toggle") {
        gp1State = !gp1State;
        digitalWrite(4, gp1State ? HIGH : LOW);
        resp = "{\"type\":\"gpio\",\"pin\":1,\"state\":" + String(gp1State ? "true" : "false") + "}";
    }
    else if (action == "gp2_toggle") {
        gp2State = !gp2State;
        digitalWrite(5, gp2State ? HIGH : LOW);
        resp = "{\"type\":\"gpio\",\"pin\":2,\"state\":" + String(gp2State ? "true" : "false") + "}";
    }
    else if (action == "gp3_toggle") {
        gp3State = !gp3State;
        digitalWrite(6, gp3State ? HIGH : LOW);
        resp = "{\"type\":\"gpio\",\"pin\":3,\"state\":" + String(gp3State ? "true" : "false") + "}";
    }
    else if (action == "scan") {
        scanCount = random(5, 15);  // 模拟扫描结果
        resp = "{\"type\":\"scan_result\",\"count\":" + String(scanCount) + "}";
    }
    else if (action == "counter_reset") { 
        counter = 0; 
        resp = "{\"type\":\"counter\",\"value\":0}"; 
    }
    else if (action == "counter_inc") { 
        counter++; 
        resp = "{\"type\":\"counter\",\"value\":" + String(counter) + "}"; 
    }
    else if (action == "counter_dec") { 
        counter--; 
        resp = "{\"type\":\"counter\",\"value\":" + String(counter) + "}"; 
    }
    else if (action == "reboot") {
        resp = "{\"type\":\"reboot\",\"msg\":\"Rebooting...\"}";
        delay(100);
        NVIC_SystemReset();
    }
    else { 
        resp = "{\"type\":\"error\",\"msg\":\"Unknown: " + action + "\"}"; 
    }
    return resp;
}

// -------------------- 状态 JSON --------------------
String getStatusJSON() {
    String json = "{";
    json += "\"type\":\"status\",";
    json += "\"led\":" + String(ledState ? "true" : "false") + ",";
    json += "\"gp1\":" + String(gp1State ? "true" : "false") + ",";
    json += "\"gp2\":" + String(gp2State ? "true" : "false") + ",";
    json += "\"gp3\":" + String(gp3State ? "true" : "false") + ",";
    json += "\"counter\":" + String(counter) + ",";
    json += "\"scanCount\":" + String(scanCount) + ",";
    json += "\"uptime\":" + String((millis() - bootTime) / 1000) + ",";
    json += "\"device\":\"RTL8720DN @ 200MHz\"";
    json += "}";
    return json;
}

// -------------------- HTML 页面 --------------------
const char* getHTML() {
    return R"=====(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>BW16 控制台</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:'PingFang SC','Microsoft YaHei',sans-serif;background:#0f0f1a;color:#e0e0e0;min-height:100vh;overflow-x:hidden}
.navbar{display:flex;align-items:center;justify-content:space-between;padding:14px 24px;background:linear-gradient(135deg,#1a1a2e,#16213e);border-bottom:1px solid #2a2a4a;position:sticky;top:0;z-index:100}
.navbar-brand{display:flex;align-items:center;gap:10px;font-size:1.15rem;font-weight:700;color:#fff}
.dot{width:10px;height:10px;border-radius:50%;background:#4ade80;animation:pulseDot 2s infinite}
.navbar-info{display:flex;gap:16px;font-size:0.82rem;color:#888;align-items:center}
.main{padding:20px;max-width:900px;margin:0 auto;display:flex;flex-direction:column;gap:18px}
.card{background:#1a1a2e;border:1px solid #2a2a4a;border-radius:14px;padding:20px}
.card-title{font-size:0.9rem;font-weight:600;color:#a0a8c0;margin-bottom:16px;text-transform:uppercase;letter-spacing:.5px}
.card-title::before{content:'// ';color:#4ade80}
.status-row{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:10px}
.status-item{background:#12122a;border-radius:10px;padding:14px 16px}
.status-item .lbl{font-size:0.72rem;color:#666;text-transform:uppercase;letter-spacing:.5px}
.status-item .val{font-size:1.3rem;font-weight:700;color:#fff;margin-top:4px}
.led-control{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:16px}
.led-circle{width:52px;height:52px;border-radius:50%;border:3px solid #333;transition:all .3s}
.led-circle.on{background:#ff4444;box-shadow:0 0 24px #ff4444,0 0 48px rgba(255,68,68,.5);border-color:#ff6666;animation:ledGlow 1.5s infinite alternate}
.led-circle.off{background:#2a2a2a;box-shadow:none;border-color:#444}
@keyframes ledGlow{from{box-shadow:0 0 8px #ff4444}to{box-shadow:0 0 32px #ff4444,0 0 56px rgba(255,68,68,.3)}}
.toggle-btn{min-width:96px;padding:10px 20px;border-radius:10px;border:2px solid #3a3a6a;background:#12122a;color:#e0e0e0;font-size:0.9rem;font-weight:600;cursor:pointer;transition:all .25s}
.toggle-btn.active{background:#4ade80;color:#0a0a0a;border-color:#4ade80}
.toggle-btn.inactive{background:#1e1e3a;color:#888;border-color:#333}
.gpio-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:12px}
.gpio-item{background:#12122a;border-radius:10px;padding:16px;display:flex;align-items:center;justify-content:space-between}
.gpio-pin{font-size:0.72rem;color:#555;margin-bottom:2px}
.gpio-name{font-size:0.95rem;font-weight:600;color:#fff}
.counter-section{display:flex;align-items:center;justify-content:center;gap:18px;flex-wrap:wrap}
.counter-display{font-size:3rem;font-weight:900;color:#fff;min-width:120px;text-align:center;background:#12122a;border-radius:12px;padding:10px 24px;letter-spacing:3px}
.counter-display span{color:#4ade80}
.btn{padding:10px 22px;border-radius:10px;border:none;font-size:0.9rem;font-weight:600;cursor:pointer;transition:all .2s}
.btn-inc{background:#4ade80;color:#0a0a0a}.btn-dec{background:#f59e0b;color:#0a0a0a}
.btn-reset{background:#222;color:#e0e0e0;border:1px solid #444}
.btn:hover{transform:translateY(-2px);box-shadow:0 4px 14px rgba(0,0,0,.4)}
.btn:active{transform:translateY(0)}
.scan-section{display:flex;align-items:center;gap:14px;flex-wrap:wrap}
.progress-wrap{flex:1;min-width:100px;height:10px;background:#1a1a2e;border-radius:5px;overflow:hidden;border:1px solid #2a2a4a}
.progress-bar{height:100%;background:linear-gradient(90deg,#4ade80,#22d3ee);width:0%;transition:width .4s;border-radius:5px}
.scan-badge{background:#12122a;border-radius:8px;padding:8px 14px;font-size:0.82rem;color:#555}
.scan-badge strong{color:#4ade80}
.log-terminal{background:#08080f;border-radius:10px;padding:14px;font-family:'Courier New',monospace;font-size:0.8rem;max-height:240px;overflow-y:auto;line-height:1.8;color:#9cf}
.log-terminal::-webkit-scrollbar{width:5px}
.log-terminal::-webkit-scrollbar-thumb{background:#2a2a4a;border-radius:3px}
.latency{padding:3px 8px;border-radius:6px;font-size:0.75rem;background:#1a1a2e;color:#555}
.latency.good{background:rgba(5,46,22,.25);color:#4ade80}.latency.ok{background:rgba(66,32,6,.25);color:#f59e0b}.latency.bad{background:rgba(74,5,24,.25);color:#f87171}
.conn-badge{padding:3px 8px;border-radius:6px;font-size:0.75rem;background:#1e1e3a;color:#4ade80}
.conn-badge.offline{background:rgba(74,5,24,.25);color:#f87171}
@keyframes pulseDot{0%,100%{opacity:1;transform:scale(1)}50%{opacity:.5;transform:scale(.85)}}
@media(max-width:600px){.main{padding:14px}.navbar{padding:12px 16px}.status-row{grid-template-columns:1fr 1fr}.counter-display{font-size:2.2rem}}
</style>
</head>
<body>
<nav class="navbar">
  <div class="navbar-brand"><div class="dot"></div>BW16 控制台</div>
  <div class="navbar-info">
    <span id="conn-badge" class="conn-badge">● 在线</span>
    <span id="latency" class="latency">--</span>
    <span id="uptime">运行: 0s</span>
  </div>
</nav>
<div class="main">
  <div class="card">
    <div class="card-title">设备状态</div>
    <div class="status-row">
      <div class="status-item"><div class="lbl">板载 LED</div><div class="val" id="s-led">关闭</div></div>
      <div class="status-item"><div class="lbl">计数器</div><div class="val" id="s-counter">0</div></div>
      <div class="status-item"><div class="lbl">扫描计数</div><div class="val" id="s-scan">0</div></div>
      <div class="status-item"><div class="lbl">运行时间</div><div class="val" id="s-uptime">--</div></div>
    </div>
  </div>
  <div class="card">
    <div class="card-title">板载 LED 控制</div>
    <div class="led-control">
      <div style="display:flex;align-items:center;gap:14px">
        <div class="led-circle off" id="led-circle"></div>
        <div><div style="font-weight:600">板载指示灯</div><div style="font-size:0.75rem;color:#555;margin-top:2px">GPIO D10 / 低电平驱动</div></div>
      </div>
      <button class="toggle-btn inactive" id="led-btn" onclick="sendCmd('led_toggle')">打开</button>
    </div>
  </div>
  <div class="card">
    <div class="card-title">GPIO 扩展输出</div>
    <div class="gpio-grid">
      <div class="gpio-item">
        <div><div class="gpio-pin">GPIO D4</div><div class="gpio-name">输出 1</div></div>
        <button class="toggle-btn inactive" id="gp1-btn" onclick="sendCmd('gp1_toggle')">打开</button>
      </div>
      <div class="gpio-item">
        <div><div class="gpio-pin">GPIO D5</div><div class="gpio-name">输出 2</div></div>
        <button class="toggle-btn inactive" id="gp2-btn" onclick="sendCmd('gp2_toggle')">打开</button>
      </div>
      <div class="gpio-item">
        <div><div class="gpio-pin">GPIO D6</div><div class="gpio-name">输出 3</div></div>
        <button class="toggle-btn inactive" id="gp3-btn" onclick="sendCmd('gp3_toggle')">打开</button>
      </div>
    </div>
  </div>
  <div class="card">
    <div class="card-title">计数器</div>
    <div class="counter-section">
      <button class="btn btn-dec" onclick="sendCmd('counter_dec')">- 1</button>
      <div class="counter-display"><span id="counter-val">0</span></div>
      <button class="btn btn-inc" onclick="sendCmd('counter_inc')">+ 1</button>
      <button class="btn btn-reset" onclick="sendCmd('counter_reset')">归零</button>
    </div>
  </div>
  <div class="card">
    <div class="card-title">WiFi 扫描（模拟）</div>
    <div class="scan-section">
      <button class="btn btn-inc" id="scan-btn" onclick="startScan()">开始扫描</button>
      <div class="progress-wrap"><div class="progress-bar" id="scan-progress"></div></div>
      <div class="scan-badge">已发现: <strong id="scan-count">0</strong> 个目标</div>
    </div>
  </div>
  <div class="card">
    <div class="card-title">实时日志</div>
    <div class="log-terminal" id="terminal"></div>
    <div style="display:flex;gap:8px;margin-top:10px">
      <input id="cmd-input" placeholder="发送自定义命令..." style="flex:1;background:#08080f;border:1px solid #2a2a4a;border-radius:8px;padding:8px 12px;color:#e0e0e0;font-size:0.85rem">
      <button class="btn btn-inc" onclick="sendCustom()">发送</button>
      <button class="btn btn-reset" onclick="clearLog()">清屏</button>
    </div>
  </div>
  <div class="card" style="text-align:center">
    <button class="btn btn-reset" style="color:#f87171" onclick="if(confirm('确定要重启设备吗?')) sendCmd('reboot')">🔁 重启设备</button>
  </div>
</div>
<script>
var pollTimer = null;
var lastLatency = 0;
function apiUrl(action) { return '/api?action=' + encodeURIComponent(action) + '&_=' + Date.now(); }
function statusUrl()   { return '/status?_=' + Date.now(); }
function sendCmd(action) {
  var t0 = Date.now();
  fetch(apiUrl(action)).then(function(r){return r.json()}).then(function(d){lastLatency=Date.now()-t0;handleResp(d,action)}).catch(function(e){log('ERR','Request failed','err')});
}
function pollStatus() {
  var t0 = Date.now();
  fetch(statusUrl()).then(function(r){return r.json()}).then(function(d){lastLatency=Date.now()-t0;
    document.getElementById('conn-badge').textContent='● 在线';document.getElementById('conn-badge').className='conn-badge';
    handleStatus(d);}).catch(function(e){document.getElementById('conn-badge').textContent='● 离线';document.getElementById('conn-badge').className='conn-badge offline'});
}
function startPolling(){if(pollTimer)clearInterval(pollTimer);pollTimer=setInterval(pollStatus,2000);pollStatus()}
function handleStatus(d){
  var latEl=document.getElementById('latency');
  latEl.textContent=lastLatency+'ms';latEl.className='latency '+(lastLatency<200?'good':lastLatency<600?'ok':'bad');
  if(d.uptime!==undefined)document.getElementById('uptime').textContent='运行: '+d.uptime+'s';
  updLed(d.led);document.getElementById('s-led').textContent=d.led?'点亮':'关闭';
  updGp(1,d.gp1);updGp(2,d.gp2);updGp(3,d.gp3);
  updCnt(d.counter);updScan(d.scanCount);
  if(d.uptime!==undefined)document.getElementById('s-uptime').textContent=d.uptime+'s';
}
function handleResp(d,action){
  var t=d.type;
  if(t==='led'){updLed(d.state);log('LED',d.state?'ON':'OFF','info')}
  else if(t==='gpio'){updGp(d.pin,d.state);log('GPIO'+d.pin,d.state?'HIGH':'LOW','info')}
  else if(t==='counter'){updCnt(d.value)}
  else if(t==='scan_result'){updScan(d.count);document.getElementById('scan-btn').disabled=false;log('SCAN','Done, found '+d.count+' targets','info')}
  else if(t==='reboot'){log('SYS',d.msg,'warn')}
  else if(t==='error'){log('ERR',d.msg,'err')}
}
function updLed(on){var c=document.getElementById('led-circle'),b=document.getElementById('led-btn');c.className='led-circle '+(on?'on':'off');b.textContent=on?'关闭':'打开';b.className='toggle-btn '+(on?'active':'inactive')}
function updGp(pin,on){var b=document.getElementById('gp'+pin+'-btn');if(!b)return;b.textContent=on?'关闭':'打开';b.className='toggle-btn '+(on?'active':'inactive')}
function updCnt(v){document.getElementById('counter-val').textContent=v;document.getElementById('s-counter').textContent=v}
function updScan(c){document.getElementById('scan-count').textContent=c;document.getElementById('s-scan').textContent=c}
function startScan(){
  var btn=document.getElementById('scan-btn');btn.disabled=true;
  document.getElementById('scan-progress').style.width='0%';
  log('SCAN','Scanning nearby WiFi...','info');
  fetch(apiUrl('scan')).then(function(r){return r.json()}).then(function(d){handleResp(d,'scan')}).catch(function(e){log('ERR','Scan failed','err')});
  var p=0;var t=setInterval(function(){p+=12;document.getElementById('scan-progress').style.width=Math.min(p,90)+'%';if(p>=90)clearInterval(t)},200);
}
function log(tag,msg,type){
  var term=document.getElementById('terminal');
  var now=new Date();var ts=String(now.getHours()).padStart(2,'0')+':'+String(now.getMinutes()).padStart(2,'0')+':'+String(now.getSeconds()).padStart(2,'0');
  var colors={info:'#4ade80',warn:'#f59e0b',err:'#f87171',send:'#60a5fa'};
  var div=document.createElement('div');
  div.innerHTML='<span style="color:#444">['+ts+']</span> <span style="color:'+(colors[type]||'#9cf')+'">['+tag+']</span> '+msg;
  term.appendChild(div);term.scrollTop=term.scrollHeight;
  while(term.children.length>80)term.removeChild(term.firstChild);
}
function clearLog(){document.getElementById('terminal').innerHTML='';log('SYS','Log cleared','info')}
function sendCustom(){var v=document.getElementById('cmd-input').value.trim();if(!v)return;log('SEND',v,'send');sendCmd(v);document.getElementById('cmd-input').value=''}
document.addEventListener('DOMContentLoaded',function(){log('SYS','Connecting to device...','info');startPolling();document.getElementById('cmd-input').addEventListener('keypress',function(e){if(e.key==='Enter')sendCustom()});});
</script>
</body>
</html>
)=====";
}

// -------------------- 客户端处理 --------------------
void handleClient(WiFiClient& client) {
    String currentLine = "";
    int route = 0;
    String action = "";
    unsigned long timeout = millis() + 1000;  // 1秒超时

    while (client.connected() && millis() < timeout) {
        if (!client.available()) {
            delay(1);
            continue;
        }
        
        char c = client.read();
        if (c == '\n') {
            if (currentLine.length() == 0) break;
            if (route == 0) route = parseRoute(currentLine, action);
            currentLine = "";
        } else if (c != '\r') {
            currentLine += c;
        }
    }

    if (route == 1) sendHTML(client, String(getHTML()));
    else if (route == 2) sendJSON(client, getStatusJSON());
    else if (route == 3) sendJSON(client, handleCommand(action));
    else sendResponse(client, "404 Not Found", "text/plain", 404);

    client.stop();
}

// -------------------- 初始化 --------------------
void setup() {
    Serial.begin(115200);
    delay(100);

    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(4, OUTPUT);
    pinMode(5, OUTPUT);
    pinMode(6, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);
    digitalWrite(4, LOW);
    digitalWrite(5, LOW);
    digitalWrite(6, LOW);

    bootTime = millis();
    Serial.println("===[A1] Pins configured===");

    // AP 启动
    Serial.print("===[A2] AP begin '"); Serial.print(AP_SSID);
    Serial.print("' ch="); Serial.println(AP_CHANNEL);
    int apStatus = WiFi.apbegin(AP_SSID, AP_PASS, AP_CHANNEL);
    Serial.print("===[A3] apbegin ret="); Serial.println(apStatus);
    Serial.print("===[A3] WL_CONNECTED="); Serial.println((int)WL_CONNECTED);
    Serial.print("===[A3] WL_IDLE_STATUS="); Serial.println((int)WL_IDLE_STATUS);

    // 检查 AP 是否真正启动
    IPAddress ip = WiFi.localIP();
    Serial.print("===[A4] localIP=");
    Serial.print((int)ip[0]); Serial.print(".");
    Serial.print((int)ip[1]); Serial.print(".");
    Serial.print((int)ip[2]); Serial.print(".");
    Serial.println((int)ip[3]);

    // 额外检查 WiFi.status()
    Serial.print("===[A4] WiFi.status()="); Serial.println((int)WiFi.status());

    if (apStatus == WL_CONNECTED && ip[0] != 0) {
        Serial.print("===[A5] AP OK! IP: "); Serial.println(IPAddress2Str(ip));
        uint8_t mac[6]; WiFi.macAddress(mac);
        char macStr[18]; sprintf(macStr, "%02X:%02X:%02X:%02X:%02X:%02X",
            mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
        Serial.print("===[A5] MAC: "); Serial.println(macStr);
        deviceReady = true;
    } else {
        Serial.println("===[A5] AP FAILED - trying alternative...");
        // 尝试直接启动，不传密码
        int altStatus = WiFi.apbegin(AP_SSID, AP_PASS);
        Serial.print("===[A6] apbegin(no ch) ret="); Serial.println(altStatus);
        IPAddress ip2 = WiFi.localIP();
        Serial.print("===[A7] IP2=");
        Serial.print((int)ip2[0]); Serial.print(".");
        Serial.print((int)ip2[1]); Serial.print(".");
        Serial.print((int)ip2[2]); Serial.print(".");
        Serial.println((int)ip2[3]);
        if (ip2[0] != 0) {
            deviceReady = true;
            Serial.println("===[A8] AP OK via alt path!");
        } else {
            Serial.println("===[A8] AP FAILED - all attempts exhausted");
        }
    }

    Serial.println("===[A9] About to server.begin()===");
    server.begin();
    Serial.println("===[A10] server.begin() done===");
    Serial.println();
    Serial.println("========== BW16 Web Control ==========");
    if (deviceReady) {
        Serial.print("  WiFi: "); Serial.println(AP_SSID);
        Serial.print("  Password: "); Serial.println(AP_PASS);
        Serial.print("  Open: http://"); Serial.println(IPAddress2Str(WiFi.localIP()));
    } else {
        Serial.println("  AP not ready");
    }
    Serial.println("========================================");
}


void loop() {
    WiFiClient client = server.available();
    if (client) {
        handleClient(client);
    }
    delay(10);
}
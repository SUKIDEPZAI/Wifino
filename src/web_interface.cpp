#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "definitions.h"

WebServer server(80);
int num_networks = 0;

// Nguyên mẫu hàm
void start_deauth(int wifi_number, int attack_type, uint16_t reason);
void stop_deauth();
extern int eliminated_stations;

String getEncryptionType(wifi_auth_mode_t encryptionType) {
    switch (encryptionType) {
        case WIFI_AUTH_OPEN: return "OPEN";
        case WIFI_AUTH_WEP: return "WEP";
        case WIFI_AUTH_WPA_PSK: return "WPA";
        case WIFI_AUTH_WPA2_PSK: return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
        case WIFI_AUTH_WPA3_PSK: return "WPA3";
        default: return "UNKNOWN";
    }
}

void handle_root() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
    <title>ESP32 Mobile Deauther</title>
    <style>
        :root { --bg: #0d1117; --card: #161b22; --border: #30363d; --text: #c9d1d9; --accent: #58a6ff; --danger: #f85149; --success: #3fb950; }
        * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
        body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif; background: var(--bg); color: var(--text); margin: 0; padding: 16px; line-height: 1.5; }
        h1, h2 { text-align: center; margin: 16px 0; font-weight: 500; }
        h1 { font-size: 1.5rem; color: var(--accent); }
        h2 { font-size: 1.2rem; border-bottom: 1px solid var(--border); padding-bottom: 8px; }
        .card { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 16px; margin-bottom: 16px; }
        .network-list { display: flex; flex-direction: column; gap: 10px; }
        .network-item { display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; padding: 12px; background: var(--bg); border-radius: 8px; border: 1px solid transparent; transition: border-color 0.2s; cursor: pointer; }
        .network-item.selected { border-color: var(--accent); background: rgba(88, 166, 255, 0.1); }
        .network-info { display: flex; flex-direction: column; flex: 1; min-width: 0; }
        .ssid { font-weight: 600; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
        .details { font-size: 0.8rem; color: #8b949e; margin-top: 4px; }
        .rssi { font-size: 0.9rem; font-weight: 600; color: var(--success); }
        .controls { display: flex; flex-direction: column; gap: 12px; }
        button { padding: 14px; font-size: 1rem; font-weight: 600; border: none; border-radius: 8px; cursor: pointer; transition: opacity 0.2s; }
        button:active { opacity: 0.8; }
        .btn-primary { background: var(--accent); color: #fff; }
        .btn-danger { background: var(--danger); color: #fff; }
        .btn-secondary { background: var(--border); color: var(--text); }
        .stats { text-align: center; font-size: 1.1rem; margin: 16px 0; padding: 12px; background: rgba(63, 185, 80, 0.1); border-radius: 8px; border: 1px solid var(--success); }
        .stats span { font-weight: 700; color: var(--success); }
        select, input { width: 100%; padding: 12px; border-radius: 8px; border: 1px solid var(--border); background: var(--bg); color: var(--text); font-size: 1rem; margin-top: 4px; }
        label { font-size: 0.9rem; font-weight: 500; margin-bottom: 4px; display: block; }
    </style>
</head>
<body>
    <h1>📡 ESP32 Mobile Deauther</h1>
    
    <div class="card">
        <h2>Mạng WiFi xung quanh</h2>
        <div id="network-list" class="network-list">
)rawliteral";

    for (int i = 0; i < num_networks; i++) {
        String ssid = WiFi.SSID(i);
        if (ssid.length() == 0) ssid = "<ẩn>";
        int rssi = WiFi.RSSI(i);
        String enc = getEncryptionType(WiFi.encryptionType(i));
        html += "<div class='network-item' onclick='selectNetwork(" + String(i) + ")' id='net-" + String(i) + "'>";
        html += "<div class='network-info'>";
        html += "<span class='ssid'>" + ssid + "</span>";
        html += "<span class='details'>" + WiFi.BSSIDstr(i) + " • Kênh " + String(WiFi.channel(i)) + " • " + enc + "</span>";
        html += "</div>";
        html += "<span class='rssi'>" + String(rssi) + " dBm</span>";
        html += "</div>";
    }

    html += R"rawliteral(
        </div>
        <button class="btn-secondary" style="margin-top:12px;" onclick="location.reload()">🔄 Quét lại mạng</button>
    </div>

    <div class="card">
        <h2>Tấn công</h2>
        <div class="controls">
            <div>
                <label for="reason">Lý do (Reason Code)</label>
                <select id="reason">
                    <option value="1">1 - Unspecified reason</option>
                    <option value="2">2 - Previous auth invalid</option>
                    <option value="3">3 - Station leaving</option>
                    <option value="4">4 - Inactivity</option>
                    <option value="7">7 - Class 3 frame from nonassociated</option>
                </select>
            </div>
            <button class="btn-primary" onclick="startDeauth()">🚀 Bắt đầu Deauth mục tiêu</button>
            <button class="btn-danger" onclick="stopDeauth()">⏹️ Dừng tấn công</button>
            <button class="btn-secondary" onclick="deauthAll()">💥 Deauth tất cả (Thận trọng)</button>
        </div>
        <div class="stats">
            Đã ngắt kết nối: <span id="eliminated">0</span> trạm
        </div>
    </div>

    <script>
        let selectedNetwork = -1;

        function selectNetwork(id) {
            selectedNetwork = id;
            document.querySelectorAll('.network-item').forEach(el => el.classList.remove('selected'));
            document.getElementById('net-' + id).classList.add('selected');
        }

        function startDeauth() {
            if (selectedNetwork < 0) { alert('Vui lòng chọn một mạng trước!'); return; }
            const reason = document.getElementById('reason').value;
            fetch('/deauth?net_num=' + selectedNetwork + '&reason=' + reason)
                .then(() => { updateStats(); });
        }

        function deauthAll() {
            if (!confirm('CẢNH BÁO: Tấn công TẤT CẢ các mạng có thể gây mất ổn định. Tiếp tục?')) return;
            const reason = document.getElementById('reason').value;
            fetch('/deauth_all?reason=' + reason)
                .then(() => { updateStats(); });
        }

        function stopDeauth() {
            fetch('/stop');
        }

        function updateStats() {
            fetch('/stats').then(r => r.text()).then(t => {
                document.getElementById('eliminated').innerText = t;
            });
        }

        setInterval(updateStats, 2000);
    </script>
</body>
</html>
)rawliteral";
    server.send(200, "text/html", html);
}

void handle_deauth() {
    if (server.hasArg("net_num") && server.hasArg("reason")) {
        int net = server.arg("net_num").toInt();
        uint16_t reason = server.arg("reason").toInt();
        start_deauth(net, DEAUTH_TYPE_SINGLE, reason);
        server.send(200, "text/plain", "OK");
    } else {
        server.send(400, "text/plain", "Missing parameters");
    }
}

void handle_deauth_all() {
    if (server.hasArg("reason")) {
        uint16_t reason = server.arg("reason").toInt();
        start_deauth(0, DEAUTH_TYPE_ALL, reason);
        server.send(200, "text/plain", "OK");
    } else {
        server.send(400, "text/plain", "Missing reason");
    }
}

void handle_stop() {
    stop_deauth();
    server.send(200, "text/plain", "OK");
}

void handle_stats() {
    server.send(200, "text/plain", String(eliminated_stations));
}

void setup_web_server() {
    server.on("/", handle_root);
    server.on("/deauth", handle_deauth);
    server.on("/deauth_all", handle_deauth_all);
    server.on("/stop", handle_stop);
    server.on("/stats", handle_stats);
    server.begin();
}

void handle_client() {
    server.handleClient();
}
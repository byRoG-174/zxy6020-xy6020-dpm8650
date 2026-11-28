#pragma once
#include <Arduino.h>

const char html_index[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>PSU Control Panel</title>
    <style>
        body { background-color: #272624; color: #fff; font-family: Arial, sans-serif; margin: 0; padding: 20px; }
        h1 { color: #ccc; font-size: 36px; text-align: center; margin-bottom: 5px; }
        .status-bar {
            max-width: 600px; margin: 10px auto; padding: 8px 15px; background-color: #1e1e1d;
            border: 1px solid #444; border-radius: 6px; display: flex; justify-content: space-around;
            font-size: 14px; font-weight: bold; color: #bbb; box-sizing: border-box;
        }
        .status-item span { color: #4CAF50; }
        .mode-cv { color: #a0a0ff !important; }
        .mode-cc { color: #ffa0a0 !important; }
        .my-button, .small-button, .preset-button {
            color: #fff; background-color: #383b38; border: none; border-radius: 7px;
            padding: 10px 20px; font-size: 16px; cursor: pointer; margin-bottom: 10px;
            transition: background-color 0.2s;
        }
        .my-button:hover, .small-button:hover, .preset-button:hover { background-color: #555; }
        .my-active-button { background-color: #4CAF50 !important; font-weight: bold; }
        .my-off-active-button { background-color: #f44336 !important; font-weight: bold; }
        .preset-container { display: flex; justify-content: space-between; max-width: 600px; margin: 10px auto; gap: 10px; }
        .preset-button { flex: 1; padding: 12px; font-size: 14px; font-weight: bold; background-color: #2d302d; border: 1px solid #555; }
        .preset-sub { font-size: 11px; color: #888; font-weight: normal; display: block; margin-top: 3px; }
        .my-container { width: 100%; max-width: 600px; border: 2px solid grey; border-radius: 10px; margin: 20px auto; padding: 15px; background-color: #333; box-sizing: border-box; }
        table { width: 100%; border-collapse: collapse; } td { padding: 5px; vertical-align: middle; }
        .segment-label { font-size: 20px; color: gray; text-align: right; width: 35%; }
        .unit { font-size: 28px; font-weight: bold; text-align: left; padding-left: 10px; width: 15%; }
        .colored-voltage { color: #a0a0ff; } .colored-current { color: #ffa0a0; } .colored-power { color: #a0ffa0; }
        #connection-state { color: lightgreen; font-weight: bold; font-size: 0.8em; }
        canvas { image-rendering: pixelated; display: inline-block; background-color: #1a1a1a; border-radius: 4px; padding: 4px; }
    </style>
</head>
<body onload="init()">
    <center>
        <div id="main-page">
            <h1>PSU Control <span id="connection-state">✓</span></h1>
            <div class="status-bar">
                <div class="status-item">Device: <span id="info-model">---</span></div>
                <div class="status-item">Link: <span id="info-proto">---</span></div>
                <div class="status-item">Mode: <span id="info-mode">---</span></div>
                <div class="status-item">Bridge: <span id="info-bridge">---</span></div>
            </div>
            <div class="preset-container">
                <button class="preset-button" onclick="loadPreset(1)" oncontextmenu="savePresetField(1, event)">M1 <span id="lbl-m1" class="preset-sub">5.0V / 2.50A</span></button>
                <button class="preset-button" onclick="loadPreset(2)" oncontextmenu="savePresetField(2, event)">M2 <span id="lbl-m2" class="preset-sub">12.0V / 2.50A</span></button>
                <button class="preset-button" onclick="loadPreset(3)" oncontextmenu="savePresetField(3, event)">M3 <span id="lbl-m3" class="preset-sub">19.0V / 3.50A</span></button>
            </div>
            <button class="my-button" id="on-button" onclick="setOutput(1)">ON</button>
            <button class="my-button" id="off-button" onclick="setOutput(0)">OFF</button><br><br>
            <button class="small-button" id="settings-button" onclick="goToSettings()">Settings</button>
            <div class="my-container">
                <strong>Actual values</strong>
                <table>
                    <tr><td class="segment-label">Voltage:</td><td><canvas id="actVoltage" width="160" height="58"></canvas></td><td class="unit colored-voltage">V</td></tr>
                    <tr><td class="segment-label">Current:</td><td><canvas id="actCurrent" width="160" height="58"></canvas></td><td class="unit colored-current">A</td></tr>
                    <tr><td class="segment-label">Power:</td><td><canvas id="actPower" width="160" height="58"></canvas></td><td class="unit colored-power">W</td></tr>
                    <tr><td class="segment-label">Input V:</td><td><canvas id="inputVoltage" width="160" height="58"></canvas></td><td class="unit" style="color: #ffffa0">V</td></tr>
                </table>
            </div>
            <div class="my-container">
                <strong>Limits</strong>
                <table>
                    <tr><td class="segment-label">Voltage:</td><td><canvas id="targetVoltage" width="160" height="58"></canvas></td><td class="unit">V</td><td><button class="small-button" onclick="setTargetValue('voltage')">SET</button></td></tr>
                    <tr><td class="segment-label">Current:</td><td><canvas id="targetCurrent" width="160" height="58"></canvas></td><td class="unit">A</td><td><button class="small-button" onclick="setTargetValue('current')">SET</button></td></tr>
                    <tr><td class="segment-label">Power:</td><td><canvas id="targetPower" width="160" height="58"></canvas></td><td class="unit">W</td><td><button class="small-button" onclick="setTargetValue('power')">SET</button></td></tr>
                </table>
            </div>
        </div>
    </center>
    <script>
        class SimpleSegment {
            constructor(canvasId, colorOn) {
                this.canvas = document.getElementById(canvasId);
                if (!this.canvas) return;
                this.ctx = this.canvas.getContext('2d');
                this.colorOn = colorOn || '#fff';
                this.colorOff = '#222222'; 
                this.digitWidth = 24;
                this.digitSpacing = 6;
                
                this.patterns = {
                    '0': "1111110", '1': "0110000", '2': "1101101", '3': "1111001", '4': "0110011",
                    '5': "1011011", '6': "1011111", '7': "1110000", '8': "1111111", '9': "1111011",
                    '-': "0000001", ' ': "0000000"
                };
                this.clear();
            }
            clear() { if (this.canvas) this.ctx.clearRect(0, 0, this.canvas.width, this.canvas.height); }
            getSegCoords(idx) {
                const w = this.digitWidth;
                const h = 48; 
                const t = 4;  
                
                if (idx === 0) return [t, 0, w - 2 * t, t];               
                if (idx === 1) return [w - t, t, t, (h / 2) - t];         
                if (idx === 2) return [w - t, h / 2, t, (h / 2) - t];     
                if (idx === 3) return [t, h - t, w - 2 * t, t];           
                if (idx === 4) return [0, h / 2, t, (h / 2) - t];         
                if (idx === 5) return [0, t, t, (h / 2) - t];             
                if (idx === 6) return [t, (h / 2) - (t / 2), w - 2 * t, t]; 
                return;
            }
            drawNumber(value, decimals = 2) {
                this.clear(); if (!this.canvas) return;
                let str = Number(value).toFixed(decimals);
                let currentX = 10;
                for (let i = 0; i < str.length; i++) {
                    const char = str[i];
                    if (char === '.') {
                        this.ctx.fillStyle = this.colorOn;
                        this.ctx.fillRect(currentX - 2, 44, 4, 4);
                        continue;
                    }
                    const patternStr = this.patterns[char] || this.patterns[' '];
                    for (let idx = 0; idx < 7; idx++) {
                        const isOn = patternStr.charAt(idx) === '1';
                        const [x, y, segW, segH] = this.getSegCoords(idx);
                        this.ctx.fillStyle = isOn ? this.colorOn : this.colorOff;
                        this.ctx.fillRect(x + currentX, y + 4, segW, segH);
                    }
                    currentX += this.digitWidth + this.digitSpacing;
                }
            }
        }
        let dispActV, dispActI, dispActP, dispInV;
        let dispTarV, dispTarI, dispTarP;

        function init() { createSegments(); requestData(); setInterval(requestData, 1000); }
        function createSegments() {
            dispActV = new SimpleSegment('actVoltage', '#a0a0ff');
            dispActI = new SimpleSegment('actCurrent', '#ffa0a0');
            dispActP = new SimpleSegment('actPower', '#a0ffa0');
            dispInV  = new SimpleSegment('inputVoltage', '#ffffa0');
            dispTarV = new SimpleSegment('targetVoltage', '#cccccc');
            dispTarI = new SimpleSegment('targetCurrent', '#cccccc');
            dispTarP = new SimpleSegment('targetPower', '#cccccc');
        }
        function requestData() {
            fetch('/control')
                .then(res => res.json())
                .then(d => {
                    document.getElementById('connection-state').style.color = 'lightgreen';
                    document.getElementById('connection-state').innerText = '✓';
                    updateUI(d);
                })
                .catch(() => {
                    document.getElementById('connection-state').style.color = '#f44336';
                    document.getElementById('connection-state').innerText = '✗';
                });
        }
        function updateUI(d) {
            let onB = document.getElementById('on-button'), offB = document.getElementById('off-button');
            if (d.out_status === 1) { onB.className = 'my-button my-active-button'; offB.className = 'my-button'; } 
            else { onB.className = 'my-button'; offB.className = 'my-button my-off-active-button'; }
            if (d.psu_model) document.getElementById('info-model').innerText = d.psu_model;
            if (d.psu_proto) document.getElementById('info-proto').innerText = d.psu_proto;
            if (d.bridge)    document.getElementById('info-bridge').innerText = d.bridge;
            if (d.psu_mode) {
                const mEl = document.getElementById('info-mode'); mEl.innerText = d.psu_mode;
                mEl.className = (d.psu_mode === "CV") ? "mode-cv" : "mode-cc";
            }
            if (d.m1_v !== undefined) document.getElementById('lbl-m1').innerText = d.m1_v.toFixed(1) + "V/" + d.m1_i.toFixed(2) + "A";
            if (d.m2_v !== undefined) document.getElementById('lbl-m2').innerText = d.m2_v.toFixed(1) + "V/" + d.m2_i.toFixed(2) + "A";
            if (d.m3_v !== undefined) document.getElementById('lbl-m3').innerText = d.m3_v.toFixed(1) + "V/" + d.m3_i.toFixed(2) + "A";
            if (dispActV) dispActV.drawNumber(d.act_v || 0, 2);
            if (dispActI) dispActI.drawNumber(d.act_i || 0, 3);
            if (dispActP) dispActP.drawNumber(d.act_p || 0, 2);
            if (dispInV)  dispInV.drawNumber(d.in_v || 0, 2);
            if (dispTarV) dispTarV.drawNumber(d.tar_v || 0, 2);
            if (dispTarI) dispTarI.drawNumber(d.tar_i || 0, 3);
            if (dispTarP) dispTarP.drawNumber(d.tar_p || 0, 2);
        }
        function setOutput(s) { 
            const fd = new URLSearchParams(); fd.append("status", s);
            fetch('/set_out', { method: 'POST', body: fd.toString(), headers: {'Content-Type': 'application/x-www-form-urlencoded'} }).then(() => requestData()); 
        }
        function setTargetValue(t) { 
            let v = prompt("Enter target " + t + ":"); if (!v) return; 
            const fd = new URLSearchParams(); fd.append("type", t); fd.append("val", v);
            fetch('/set_target', { method: 'POST', body: fd.toString(), headers: {'Content-Type': 'application/x-www-form-urlencoded'} }).then(() => requestData()); 
        }
        function loadPreset(idx) { 
            const fd = new URLSearchParams(); fd.append("type", "preset"); fd.append("val", idx);
            fetch('/set_target', { method: 'POST', body: fd.toString(), headers: {'Content-Type': 'application/x-www-form-urlencoded'} }).then(() => requestData()); 
        }
        function savePresetField(idx, e) { 
            if (e) e.preventDefault(); 
            let v = prompt("New V for M" + idx + ":"); if (!v) return; 
            let i = prompt("New I for M" + idx + ":"); if (!i) return; 
            const fd = new URLSearchParams(); fd.append("type", "save_m" + idx); fd.append("val", v); fd.append("val_i", i);
            fetch('/set_target', { method: 'POST', body: fd.toString(), headers: {'Content-Type': 'application/x-www-form-urlencoded'} }).then(() => requestData()); 
        }
        function goToSettings() { window.location.href = '/settings.html'; }
    </script>
</body>
</html>
)rawliteral";
const char html_settings[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Settings</title>
    <style>
        body { background-color: #272624; color: #fff; font-family: Arial, sans-serif; margin: 0; padding: 20px; }
        h1 { color: gray; font-size: 36px; text-align: center; }
        .my-button, .back-button { color: #fff; border: none; border-radius: 7px; padding: 12px 24px; font-size: 16px; cursor: pointer; margin-top: 15px; transition: background-color 0.2s; width: 100%; box-sizing: border-box; }
        .my-button { background-color: #4CAF50; font-weight: bold; } .my-button:hover { background-color: #45a049; }
        .back-button { background-color: #383b38; } .back-button:hover { background-color: #555; }
        .my-container { width: 100%; max-width: 500px; border: 2px solid grey; border-radius: 10px; margin: 20px auto; padding: 20px; background-color: #333; box-sizing: border-box; }
        .form-group { margin-bottom: 15px; text-align: left; }
        .form-group-checkbox { margin-bottom: 15px; text-align: left; display: flex; align-items: center; }
        .form-group-checkbox input { width: auto; margin-right: 10px; transform: scale(1.3); }
        label { display: block; margin-bottom: 5px; color: #ccc; font-size: 14px; } .form-group-checkbox label { display: inline; margin-bottom: 0; }
        input[type="text"], input[type="password"], input[type="number"], select { width: 100%; padding: 10px; border: 1px solid #555; border-radius: 5px; background-color: #1a1a1a; color: #fff; font-size: 16px; box-sizing: border-box; }
        input:focus, select:focus { border-color: #869486; outline: none; }
        .section-title { font-size: 18px; color: #a0a0ff; border-bottom: 1px solid #555; padding-bottom: 5px; margin: 15px 0 10px 0; }
        #status-msg { text-align: center; font-weight: bold; margin-top: 10px; min-height: 20px; }
    </style>
</head>
<body onload="loadSettings()">
    <div class="my-container">
        <h1>Device Settings</h1>
        <div id="status-msg">Loading...</div>
        <form id="settings-form" onsubmit="saveSettings(event)">
            <div class="section-title">Hardware Profile</div>
            <div class="form-group">
                <select id="psu_type" name="psu_type">
                    <option value="0">XY6020 (Modbus RTU)</option>
                    <option value="1">ZXY6020 (Ming He)</option>
                    <option value="2">DPM8650 (Juntek)</option>
                </select>
            </div>
            <div class="section-title">Wi-Fi</div>
            <div class="form-group">
                <label for="wifi_ssid">SSID:</label> <input type="text" id="wifi_ssid" required>
            </div>
            <div class="form-group">
                <label for="wifi_password">Password:</label> <input type="password" id="wifi_password">
            </div>
            <div class="section-title">MQTT</div>
            <div class="form-group-checkbox">
                <input type="checkbox" id="use_mqtt" onchange="toggleMqttFields()">
                <label for="use_mqtt">Enable MQTT</label>
            </div>
            <div id="mqtt-fields">
                <div class="form-group">
                    <label for="mqtt_broker">Broker:</label> <input type="text" id="mqtt_broker">
                </div>
                <div class="form-group">
                    <label for="mqtt_port">Port:</label> <input type="number" id="mqtt_port">
                </div>
            </div>
            <button type="submit" class="my-button">Save & Reboot</button>
        </form>
        <button class="back-button" onclick="goBack()">◄ Back</button>
    </div>
    <script>
        const statusMsg = document.getElementById('status-msg');
        function toggleMqttFields() {
            const chk = document.getElementById('use_mqtt');
            document.getElementById('mqtt-fields').style.opacity = chk.checked ? "1" : "0.4";
            document.getElementById('mqtt_broker').disabled = !chk.checked;
            document.getElementById('mqtt_port').disabled = !chk.checked;
        }
        function loadSettings() {
            fetch('/config').then(res => res.json()).then(d => {
                statusMsg.innerText = '';
                if (d.wifi_ssid) document.getElementById('wifi_ssid').value = d.wifi_ssid;
                if (d.wifi_password) document.getElementById('wifi_password').value = d.wifi_password;
                if (d.mqtt_broker) document.getElementById('mqtt_broker').value = d.mqtt_broker;
                if (d.mqtt_port) document.getElementById('mqtt_port').value = d.mqtt_port;
                if (d.psu_type !== undefined) document.getElementById('psu_type').value = d.psu_type;
                document.getElementById('use_mqtt').checked = (d.use_mqtt === 1);
                toggleMqttFields();
            }).catch(() => {
                statusMsg.style.color = '#ffffa0'; statusMsg.innerText = 'Admin Mode: Enter configuration.';
            });
        }
        function saveSettings(e) {
            e.preventDefault(); statusMsg.style.color = '#fff'; statusMsg.innerText = 'Saving...';
            const d = new URLSearchParams();
            d.append("psu_type", document.getElementById("psu_type").value);
            d.append("wifi_ssid", document.getElementById("wifi_ssid").value);
            d.append("wifi_password", document.getElementById("wifi_password").value);
            d.append("mqtt_broker", document.getElementById("mqtt_broker").value);
            d.append("mqtt_port", document.getElementById("mqtt_port").value);
            d.append("use_mqtt", document.getElementById("use_mqtt").checked ? "1" : "0");
            fetch('/config', { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, body: d.toString() })
                .then(res => { if (!res.ok) throw new Error(); return res.json(); })
                .then(() => { statusMsg.style.color = '#4CAF50'; statusMsg.innerText = 'Saved! Rebooting...'; })
                .catch(() => { statusMsg.style.color = '#f44336'; statusMsg.innerText = 'Save error.'; });
        }
        function goBack() { window.location.href = '/'; }
    </script>
</body>
</html>
)rawliteral";

#ifndef WEBPAGES_H
#define WEBPAGES_H

#include <Arduino.h>

const char html_header[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <meta charset="UTF-8">
  <title>Centrale Scambi - Setup</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    :root {
      --bg-color: #e9ecef;
      --text-color: #333;
      --card-bg: rgba(255, 255, 255, 0.85);
      --card-border: rgba(255, 255, 255, 0.4);
      --shadow-color: rgba(0, 0, 0, 0.1);
      --glass-blur: blur(12px);
      --primary-color: #FF6F00;
      --nav-bg: rgba(50, 50, 50, 0.8);
      --nav-text: #fff;
    }
    @media (prefers-color-scheme: dark) {
      :root {
        --bg-color: #121212;
        --text-color: #e0e0e0;
        --card-bg: rgba(30, 30, 30, 0.75);
        --card-border: rgba(255, 255, 255, 0.1);
        --shadow-color: rgba(0, 0, 0, 0.4);
        --primary-color: #FFB74D;
        --nav-bg: rgba(20, 20, 20, 0.8);
      }
    }
    body {
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
      text-align: center; margin: 0; padding: 20px;
      background-color: var(--bg-color); color: var(--text-color);
      transition: background-color 0.3s, color 0.3s;
    }
    h2, h3, h4 { color: var(--primary-color); }
    .container, .dash-card, .turnout-card {
      background: var(--card-bg);
      backdrop-filter: var(--glass-blur);
      -webkit-backdrop-filter: var(--glass-blur);
      border: 1px solid var(--card-border);
      border-radius: 12px;
      box-shadow: 0 8px 32px var(--shadow-color);
      padding: 20px; margin-bottom: 20px;
      display: inline-block; text-align: left; max-width: 600px; width: 100%; box-sizing: border-box;
    }
    input[type=text], input[type=password], input[type=number], select {
      width: 100%; padding: 10px; margin: 8px 0 15px 0;
      border: 1px solid var(--card-border); border-radius: 6px; box-sizing: border-box;
      background: var(--card-bg); color: var(--text-color); font-family: inherit;
    }
    input[type=submit], .btn {
      background-color: #FF6F00; color: white; padding: 12px 20px;
      border: none; border-radius: 6px; cursor: pointer; width: 100%;
      font-size: 16px; font-weight: bold; transition: 0.2s;
    }
    input[type=submit]:hover, .btn:hover { opacity: 0.9; transform: translateY(-2px); }
    .nav { display: flex; flex-wrap: wrap; justify-content: center; gap: 8px; margin-bottom: 25px; }
    .nav a {
      text-decoration: none; padding: 10px 15px;
      background: var(--nav-bg); color: var(--nav-text);
      border-radius: 8px; font-size: 14px; font-weight: bold; transition: 0.2s;
      backdrop-filter: blur(4px); -webkit-backdrop-filter: blur(4px);
    }
    .nav a:hover { opacity: 0.8; }
    .nav a.active { background: var(--primary-color); box-shadow: 0 0 10px rgba(255,111,0,0.5); }
    .nav a.danger { background: #d32f2f; }
    .btn-group { display: flex; gap: 8px; justify-content: center; margin-top: 15px; flex-wrap: wrap; }
    .btn-sw {
      border: none; font-weight: bold; cursor: pointer; flex: 1;
      padding: 12px 16px; border-radius: 8px; font-size: 14px; min-width: 100px;
      transition: all 0.3s ease; opacity: 0.4; transform: scale(0.95);
    }
    .btn-sw:hover { opacity: 0.7; }
    .active-btn {
      opacity: 1 !important;
      transform: scale(1.05) !important;
      box-shadow: 0 0 12px currentColor;
    }
    .ch-group { display: flex; gap: 10px; margin-top: 10px; }
    .ch-group div { flex: 1; text-align: center; font-size: 13px; font-weight: bold; }
    .test-btn {
      width: 100%; padding: 8px; margin-top: 5px; border: none; border-radius: 4px;
      cursor: pointer; background-color: #555; color: white; transition: 0.2s;
    }
  </style>
</head>
<body>
  <h2>Centrale Scambi</h2>
  <div class="nav">
    <a href="/">Sistema</a>
    <a href="/mqtt">MQTT</a>
    <a href="/mapping">Hardware</a>
    <a href="/dashboard">Dashboard</a>
    <a href="/info">Info</a>
    <a href="#" class="danger" onclick="if(confirm('Cancellare TUTTO e ripristinare?')){fetch('/hard_reset',{method:'POST',credentials:'include'}).then(r=>r.text()).then(t=>{document.body.innerHTML=t;});}return false;">Hard Reset</a>
  </div>
)rawliteral";

const char dashboard_html[] PROGMEM = R"rawliteral(
  <div class="container" id="dash-container" style="text-align: center;">
    <h3>Caricamento stato...</h3>
  </div>
  <script>
    document.querySelector('a[href="/dashboard"]').classList.add('active');

    function formatUptime(seconds) {
      let h = Math.floor(seconds / 3600);
      let m = Math.floor((seconds % 3600) / 60);
      let s = seconds % 60;
      return `${h}h ${m}m ${s}s`;
    }

    function caricaDashboard() {
      fetch('/api/status').then(r => r.json()).then(data => {
        let html = '';
        let mqttColor = data.mqtt_connected ? '#4CAF50' : '#F44336';
        let mqttText = data.mqtt_connected ? 'CONNESSO' : 'DISCONNESSO';

        html += `<div style="display:flex; justify-content:space-around; flex-wrap:wrap; background:rgba(0,0,0,0.05); padding:15px; border-radius:8px; margin-bottom:25px; border-left: 5px solid ${mqttColor};">
          <div style="margin:5px 10px;"><b>Wi-Fi:</b><br>${data.rssi} dBm<br><span style="font-size:11px; opacity:0.7;">IP: ${data.ip}</span></div>
          <div style="margin:5px 10px;"><b>Uptime:</b><br>${formatUptime(data.uptime)}</div>
          <div style="margin:5px 10px; font-size:15px; font-weight:bold; color:${mqttColor};"><b>MQTT:</b><br>${mqttText}</div>
        </div>`;

        if (data.scambi.length === 0) {
          html += `<p style="opacity:0.7;">Nessuno scambio configurato. Vai nella sezione Hardware.</p>`;
        } else {
          data.scambi.forEach(s => {
            let isStraight = s.stato === 'straight';
            html += `<div class="dash-card" style="width:100%; box-sizing:border-box; text-align:center; padding:15px;">
              <h4 style="margin:0 0 10px 0;">ID: <span style="color:var(--primary-color);">${s.id}</span></h4>
              <div class="btn-group">
                <button class="btn-sw ${isStraight ? 'active-btn' : ''}" style="background:#4CAF50; color:white;" onclick="cmdScambio('${s.id}','straight')">DRITTO</button>
                <button class="btn-sw ${!isStraight ? 'active-btn' : ''}" style="background:#FF9800; color:white;" onclick="cmdScambio('${s.id}','turnout')">DEVIATA</button>
              </div>
            </div>`;
          });
        }
        document.getElementById('dash-container').innerHTML = html;
      });
    }

    function cmdScambio(id, cmd) {
      fetch(`/test_turnout?id=${id}&cmd=${cmd}`)
        .then(r => { if(!r.ok) alert("Errore"); caricaDashboard(); });
    }

    caricaDashboard();
    setInterval(caricaDashboard, 4000);
  </script>
</body></html>
)rawliteral";

const char system_html[] PROGMEM = R"rawliteral(
  <div class="container" style="text-align: center; background: rgba(255, 111, 0, 0.1); border-left: 5px solid #FF6F00;">
    <b>Stato Wi-Fi:</b> %WIFI_STATUS%
  </div>
  <div class="container">
    <h3>Configurazione Rete Wi-Fi</h3>
    <form action="/save_wifi" method="POST">
      <label>Seleziona Rete Wi-Fi (SSID):</label>
      <select name="ssid" id="ssid_select"><option value="">Scansione reti in corso...</option></select>
      <label>Oppure manuale:</label>
      <input type="text" name="ssid_manual" placeholder="Nome della rete nascosta">
      <label>Password Wi-Fi:</label>
      <input type="password" name="password" placeholder="La tua password">
      <input type="submit" value="Salva Wi-Fi">
    </form>
  </div>
  <div class="container">
    <h3>Identita e Sicurezza</h3>
    <form action="/save_security" method="POST">
      <label>Nome Scheda (mDNS e OTA):</label>
      <input type="text" name="hostname" value="%HOSTNAME%" required>
      <p style="font-size: 12px; opacity: 0.7;">Indirizzo locale: <strong>http://[nome-scheda].local</strong></p>
      <label>Nuova Password di Accesso:</label>
      <input type="password" name="web_pass" placeholder="Lascia vuoto per non cambiare">
      <input type="submit" value="Salva Sicurezza">
    </form>
  </div>
  <script>
    document.querySelector('a[href="/"]').classList.add('active');
    fetch('/scan_wifi').then(r => r.text()).then(html => {
      document.getElementById('ssid_select').innerHTML = html;
    });
  </script>
</body></html>
)rawliteral";

const char mqtt_html_top[] PROGMEM = R"rawliteral(
  <div class="container">
    <h3>Configurazione Broker MQTT</h3>
    <form action="/save_mqtt" method="POST">
      <label>Server MQTT (IP numerico o nome .local):</label>
      <input type="text" name="mqtt_server" placeholder="es. plastico.local o 192.168.1.X" required value=")rawliteral";

const char mqtt_html_bottom[] PROGMEM = R"rawliteral(">
      <input type="submit" value="Salva MQTT">
    </form>
  </div>
  <script>document.querySelector('a[href="/mqtt"]').classList.add('active');</script>
</body></html>
)rawliteral";

const char info_html[] PROGMEM = R"rawliteral(
  <div class="container" style="text-align: center;">
    <h3>Informazioni Sistema</h3>
    <p><strong>Firmware Scambi Rocrail</strong></p>
    <p>ESP32 + PCA9685 + CD74HC4067</p>
    <p>8 scambi con feedback multiplexer</p>
    <p style="opacity: 0.6; font-size: 12px;">Autore: Michele Bigi</p>
  </div>
  <script>document.querySelector('a[href="/info"]').classList.add('active');</script>
</body></html>
)rawliteral";

const char mapping_script[] PROGMEM = R"rawliteral(
  <script>
    document.querySelector('a[href="/mapping"]').classList.add('active');

    function testRelay(inputId, btn) {
      var chVal = document.querySelector('input[name="' + inputId + '"]').value;
      if(chVal === "") { alert("Inserisci un canale."); return; }
      var state = btn.classList.contains('active') ? 0 : 1;
      if(state === 1) {
        btn.classList.add('active');
        btn.style.backgroundColor = '#F44336';
        btn.innerText = 'SPEGNI';
      } else {
        btn.classList.remove('active');
        btn.style.backgroundColor = '#555';
        btn.innerText = 'TEST';
      }
      fetch('/test_relay?ch=' + chVal + '&state=' + state);
    }
  </script>
  <p style="font-size:12px; opacity:0.7; max-width:600px; margin:0 auto 20px;">
    Canali PCA9685 dallo schema: Scambio N &rarr; Deviata = (N-1)*2, Dritto = (N-1)*2+1
  </p>
  <form action="/save_mapping" method="POST">
)rawliteral";

#endif

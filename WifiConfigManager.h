#ifndef WIFICONFIGMANAGER_H
#define WIFICONFIGMANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <functional>
#include "WebPages.h"

class WifiConfigManager {
  private:
    WebServer server;
    Preferences preferences;
    bool setupMode;

    String ssid;
    String password;
    String mqtt_server_name;
    String hostname;
    String webUser = "admin";
    String webPass;

    std::function<void(int, bool)> onTestRelay;
    std::function<String()> onGetStatusJSON;
    std::function<void(String, String)> onTestTurnout;

    bool checkAuth() {
        if (!server.authenticate(webUser.c_str(), webPass.c_str())) {
            server.requestAuthentication();
            return false;
        }
        return true;
    }

    void startAP() {
        setupMode = true;
        WiFi.disconnect(true);
        delay(100);
        WiFi.mode(WIFI_AP_STA);
        String apName = "Setup-" + hostname;
        WiFi.softAP(apName.c_str());
        Serial.printf("\n[AP Mode] Rete creata: %s\n", apName.c_str());
        if (MDNS.begin(hostname.c_str())) { MDNS.addService("http", "tcp", 80); }
    }

    void connectSTA() {
        WiFi.setHostname(hostname.c_str());
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid.c_str(), password.c_str());
        int tentativi = 0;
        while (WiFi.status() != WL_CONNECTED && tentativi < 20) { delay(500); tentativi++; }
        if (WiFi.status() == WL_CONNECTED) {
            setupMode = false;
            ArduinoOTA.setHostname(hostname.c_str());
            ArduinoOTA.setPassword(webPass.c_str());
            ArduinoOTA.begin();
            if (MDNS.begin(hostname.c_str())) { MDNS.addService("http", "tcp", 80); }
        } else {
            startAP();
        }
    }

    void setupRoutes() {
        server.on("/", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            String html = String(html_header) + String(system_html);
            String currentNetwork = (WiFi.status() == WL_CONNECTED) ? "Connesso a <b>" + WiFi.SSID() + "</b>" : "Non connesso (Modalita AP)";
            html.replace("%WIFI_STATUS%", currentNetwork);
            html.replace("%HOSTNAME%", hostname);
            server.send(200, "text/html", html);
        });

        server.on("/dashboard", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            server.send(200, "text/html", String(html_header) + String(dashboard_html));
        });

        server.on("/api/status", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            if (onGetStatusJSON) server.send(200, "application/json", onGetStatusJSON());
        });

        server.on("/test_turnout", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            if (server.hasArg("id") && server.hasArg("cmd")) {
                String cmd = server.arg("cmd");
                if (cmd != "straight" && cmd != "turnout") { server.send(400, "text/plain", "Comando non valido"); return; }
                if (onTestTurnout) onTestTurnout(server.arg("id"), cmd);
                server.send(200, "text/plain", "OK");
            }
        });

        server.on("/save_security", HTTP_POST, [this]() {
            if (!checkAuth()) return;
            preferences.begin("network", false);
            if (server.hasArg("hostname") && server.arg("hostname") != "") preferences.putString("hostname", server.arg("hostname"));
            if (server.hasArg("web_pass") && server.arg("web_pass") != "") preferences.putString("web_pass", server.arg("web_pass"));
            preferences.end();
            server.send(200, "text/html", "<meta charset='UTF-8'><meta http-equiv='refresh' content='5;url=/'><h2>Sicurezza Aggiornata!</h2><p>Riavvio...</p>");
            delay(1000); ESP.restart();
        });

        server.on("/scan_wifi", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            int n = WiFi.scanNetworks();
            String options = "<option value=''>-- Seleziona una rete --</option>";
            for (int i = 0; i < n; ++i) options += "<option value='" + WiFi.SSID(i) + "'>" + WiFi.SSID(i) + " (" + String(WiFi.RSSI(i)) + "dBm)</option>";
            server.send(200, "text/plain", options);
        });

        server.on("/save_wifi", HTTP_POST, [this]() {
            if (!checkAuth()) return;
            String newSsid = server.arg("ssid_manual") != "" ? server.arg("ssid_manual") : server.arg("ssid");
            String newPass = server.arg("password");
            if (newSsid != "") {
                preferences.begin("network", false);
                preferences.putString("ssid", newSsid);
                preferences.putString("password", newPass);
                preferences.end();
                server.send(200, "text/html", "<meta charset='UTF-8'><meta http-equiv='refresh' content='5;url=/'><h2>Wi-Fi Salvato!</h2><p>Riavvio...</p>");
                delay(1000); ESP.restart();
            }
        });

        server.on("/hard_reset", HTTP_POST, [this]() {
            if (!checkAuth()) return;
            preferences.begin("network", false); preferences.clear(); preferences.end();
            preferences.begin("turnouts", false); preferences.clear(); preferences.end();
            server.send(200, "text/html", "<meta charset='UTF-8'><meta http-equiv='refresh' content='4;url=/'><h2 style='color:red;'>HARD RESET COMPLETATO</h2>");
            delay(1500); ESP.restart();
        });

        server.on("/mqtt", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            preferences.begin("network", true);
            String currentMqtt = preferences.getString("mqtt_host", "plastico.local");
            preferences.end();
            server.send(200, "text/html", String(html_header) + String(mqtt_html_top) + currentMqtt + String(mqtt_html_bottom));
        });

        server.on("/save_mqtt", HTTP_POST, [this]() {
            if (!checkAuth()) return;
            if (server.hasArg("mqtt_server")) {
                preferences.begin("network", false);
                preferences.putString("mqtt_host", server.arg("mqtt_server"));
                preferences.end();
                server.send(200, "text/html", "<meta charset='UTF-8'><meta http-equiv='refresh' content='5;url=/'><h2>MQTT Salvato!</h2>");
                delay(1000); ESP.restart();
            }
        });

        server.on("/info", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            server.send(200, "text/html", String(html_header) + String(info_html));
        });

        server.on("/test_relay", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            if (server.hasArg("ch") && server.hasArg("state")) {
                int ch = server.arg("ch").toInt();
                if (ch < 0 || ch > 15) { server.send(400, "text/plain", "Canale non valido"); return; }
                if (onTestRelay) onTestRelay(ch, server.arg("state").toInt() == 1);
                server.send(200, "text/plain", "OK");
            }
        });

        server.on("/mapping", HTTP_GET, [this]() {
            if (!checkAuth()) return;
            String html = String(html_header) + String(mapping_script);
            preferences.begin("turnouts", true);
            for (int i = 1; i <= 8; i++) {
                String idVal = preferences.getString(("id_" + String(i)).c_str(), "");
                int chSVal = preferences.getInt(("chS_" + String(i)).c_str(), (i - 1) * 2 + 1);
                int chDVal = preferences.getInt(("chD_" + String(i)).c_str(), (i - 1) * 2);
                int pulseVal = preferences.getInt(("pulse_" + String(i)).c_str(), 300);

                html += "<div class='turnout-card'><h3>Scambio " + String(i) + "</h3>";
                html += "<label>ID Rocrail:</label><input type='text' name='id_" + String(i) + "' value='" + idVal + "'>";
                html += "<div class='ch-group'>";
                html += "<div>Dritto (SC)<input type='number' name='chS_" + String(i) + "' value='" + String(chSVal) + "' min='0' max='15'>";
                html += "<button type='button' class='test-btn' onclick='testRelay(\"chS_" + String(i) + "\", this)'>TEST</button></div>";
                html += "<div>Deviata (SD)<input type='number' name='chD_" + String(i) + "' value='" + String(chDVal) + "' min='0' max='15'>";
                html += "<button type='button' class='test-btn' onclick='testRelay(\"chD_" + String(i) + "\", this)'>TEST</button></div>";
                html += "</div>";
                html += "<label>Durata Impulso (ms):</label><input type='number' name='pulse_" + String(i) + "' value='" + String(pulseVal) + "' min='100' max='2000'>";
                html += "</div>";
            }
            preferences.end();
            html += "<input type='submit' value='SALVA MAPPATURA'></form></body></html>";
            server.send(200, "text/html", html);
        });

        server.on("/save_mapping", HTTP_POST, [this]() {
            if (!checkAuth()) return;
            preferences.begin("turnouts", false);
            for (int i = 1; i <= 8; i++) {
                if (server.hasArg("id_" + String(i))) preferences.putString(("id_" + String(i)).c_str(), server.arg("id_" + String(i)));
                if (server.hasArg("chS_" + String(i))) preferences.putInt(("chS_" + String(i)).c_str(), server.arg("chS_" + String(i)).toInt());
                if (server.hasArg("chD_" + String(i))) preferences.putInt(("chD_" + String(i)).c_str(), server.arg("chD_" + String(i)).toInt());
                if (server.hasArg("pulse_" + String(i))) preferences.putInt(("pulse_" + String(i)).c_str(), server.arg("pulse_" + String(i)).toInt());
            }
            preferences.end();
            server.send(200, "text/html", "<meta charset='UTF-8'><meta http-equiv='refresh' content='5;url=/'><h2>Mappatura Salvata!</h2>");
            delay(1000); ESP.restart();
        });
    }

  public:
    WifiConfigManager() : server(80), setupMode(false) {}

    void setTestCallback(std::function<void(int, bool)> cb) { onTestRelay = cb; }
    void setJsonCallback(std::function<String()> cb) { onGetStatusJSON = cb; }
    void setTestTurnoutCallback(std::function<void(String, String)> cb) { onTestTurnout = cb; }

    void begin() {
        preferences.begin("network", true);
        ssid = preferences.getString("ssid", "");
        password = preferences.getString("password", "");
        mqtt_server_name = preferences.getString("mqtt_host", "plastico.local");
        hostname = preferences.getString("hostname", "turnout");
        webPass = preferences.getString("web_pass", "turnout");
        preferences.end();
        if (ssid == "") startAP(); else connectSTA();
        setupRoutes();
        server.begin();
    }

    void loop() {
        server.handleClient();
        if (!setupMode && WiFi.status() == WL_CONNECTED) { ArduinoOTA.handle(); }
    }

    bool isSetupMode() const { return setupMode; }

    IPAddress getBrokerIP() {
        IPAddress ip;
        if (ip.fromString(mqtt_server_name)) { return ip; }
        String host = mqtt_server_name;
        if (host.endsWith(".local")) { host = host.substring(0, host.length() - 6); }
        return MDNS.queryHost(host);
    }
};

#endif

#include <WiFi.h>
#include <ESPmDNS.h>
#include <PubSubClient.h>
#include <Adafruit_PWMServoDriver.h>
#include "NVSManager.h"
#include "WifiConfigManager.h"
#include "TurnoutDriver.h"
#include "MuxReader.h"
#include <vector>

NVSManager networkConfig("network");
NVSManager hardwareConfig("turnouts");

WifiConfigManager netManager;
WiFiClient espClient;
PubSubClient mqttClient(espClient);
Adafruit_PWMServoDriver pca = Adafruit_PWMServoDriver(0x40);

// Pin GPIO per il multiplexer CD74HC4067 (WeMos D1 R32)
const int MUX_S0  = 2;   // D4
const int MUX_S1  = 23;  // D11
const int MUX_S2  = 19;  // D12
const int MUX_S3  = 18;  // D13
const int MUX_SIG = 4;   // D2
// EN collegato a GND sulla PCB (mux sempre abilitato)
MuxReader mux(MUX_S0, MUX_S1, MUX_S2, MUX_S3, MUX_SIG);

const int mqtt_port = 1883;
const char* topic_sub = "rocrail/service/command";
const char* topic_feedback = "rocrail/service/info";
const char* topic_lwt = "railway/status/scambi";

unsigned long lastMqttReconnectAttempt = 0;
String cachedHostname = "turnout";

struct ScambioConfigurato {
    String id;
    TurnoutDriver* driver;
    bool stato; // true = dritto, false = deviata
};
std::vector<ScambioConfigurato> scambiAttivi;

String estraiAttributo(String xml, String attributo) {
    String search = " " + attributo + "=\"";
    int inizio = xml.indexOf(search);
    if (inizio == -1) return "";
    inizio += search.length();
    int fine = xml.indexOf("\"", inizio);
    if (fine == -1) return "";
    return xml.substring(inizio, fine);
}

void inviaFeedbackRocrail(String id, String addr1, String cmd) {
    if (!mqttClient.connected()) return;
    String xml = "<sw id=\"" + id + "\" addr1=\"" + addr1 + "\" cmd=\"" + cmd + "\"/>";
    mqttClient.publish(topic_feedback, xml.c_str());
    Serial.printf("[MQTT Feedback]: %s\n", xml.c_str());
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    if (length > 1024) return;
    char msgBuffer[1025];
    memcpy(msgBuffer, payload, length);
    msgBuffer[length] = '\0';
    String msg = String(msgBuffer);

    if (msg.indexOf("<sw ") != -1) {
        String id = estraiAttributo(msg, "id");
        String addr1 = estraiAttributo(msg, "addr1");
        String cmd = estraiAttributo(msg, "cmd");

        for (auto& s : scambiAttivi) {
            if (s.id == id) {
                if (cmd == "straight" && !s.driver->isBusy()) {
                    s.driver->commandStraight();
                    s.stato = true;
                    inviaFeedbackRocrail(id, addr1, "straight");
                    Serial.printf(">>> Rocrail -> Scambio %s: DRITTO\n", id.c_str());
                } else if (cmd == "turnout" && !s.driver->isBusy()) {
                    s.driver->commandDiverge();
                    s.stato = false;
                    inviaFeedbackRocrail(id, addr1, "turnout");
                    Serial.printf(">>> Rocrail -> Scambio %s: DEVIATA\n", id.c_str());
                }
                break;
            }
        }
    }
}

String generaStatoJSON() {
    char buf[512];
    int pos = snprintf(buf, sizeof(buf),
        "{\"uptime\":%lu,\"mqtt_connected\":%s,\"ip\":\"%s\",\"rssi\":%d,\"scambi\":[",
        millis() / 1000,
        mqttClient.connected() ? "true" : "false",
        WiFi.localIP().toString().c_str(),
        WiFi.RSSI());

    for (size_t i = 0; i < scambiAttivi.size(); i++) {
        if (i > 0) pos += snprintf(buf + pos, sizeof(buf) - pos, ",");
        pos += snprintf(buf + pos, sizeof(buf) - pos,
            "{\"id\":\"%s\",\"stato\":\"%s\"}",
            scambiAttivi[i].id.c_str(),
            scambiAttivi[i].stato ? "straight" : "turnout");
    }
    snprintf(buf + pos, sizeof(buf) - pos, "]}");
    return String(buf);
}

void eseguiTestScambioWeb(String id, String cmd) {
    for (auto& s : scambiAttivi) {
        if (s.id == id && !s.driver->isBusy()) {
            if (cmd == "straight") {
                s.driver->commandStraight();
                s.stato = true;
                inviaFeedbackRocrail(id, "", "straight");
            } else if (cmd == "turnout") {
                s.driver->commandDiverge();
                s.stato = false;
                inviaFeedbackRocrail(id, "", "turnout");
            }
            break;
        }
    }
}

void webTestRelay(int channel, bool state) {
    pca.setPWM(channel, 0, state ? 4095 : 0);
}

void setup() {
    Serial.begin(115200);
    Wire.begin();
    pca.begin();
    pca.setPWMFreq(1000);
    mux.begin();

    netManager.setTestCallback(webTestRelay);
    netManager.setTestTurnoutCallback(eseguiTestScambioWeb);
    netManager.setJsonCallback(generaStatoJSON);

    netManager.begin();

    if (!netManager.isSetupMode()) {
        cachedHostname = networkConfig.readString("hostname", "turnout");
        mqttClient.setBufferSize(1024);
        mqttClient.setCallback(mqttCallback);

        for (int i = 1; i <= 8; i++) {
            String id = hardwareConfig.readString(("id_" + String(i)).c_str(), "");
            if (id != "") {
                int chS = hardwareConfig.readInt(("chS_" + String(i)).c_str(), (i - 1) * 2 + 1);
                int chD = hardwareConfig.readInt(("chD_" + String(i)).c_str(), (i - 1) * 2);
                int pulse = hardwareConfig.readInt(("pulse_" + String(i)).c_str(), 300);

                TurnoutDriver* drv = new TurnoutDriver(&pca, chS, chD, pulse);
                drv->begin();
                scambiAttivi.push_back({id, drv, true});
            }
        }
    }
}

void loop() {
    netManager.loop();

    for (auto& s : scambiAttivi) {
        s.driver->update();
    }

    if (!netManager.isSetupMode()) {
        if (!mqttClient.connected()) {
            unsigned long now = millis();
            if (now - lastMqttReconnectAttempt > 15000) {
                lastMqttReconnectAttempt = now;
                IPAddress brokerIP = netManager.getBrokerIP();
                if (brokerIP != IPAddress(0, 0, 0, 0)) {
                    mqttClient.setServer(brokerIP, mqtt_port);
                    String lwtMsg = "{\"module\":\"" + cachedHostname + "\", \"status\":\"offline\"}";
                    if (mqttClient.connect(cachedHostname.c_str(), NULL, NULL, topic_lwt, 0, true, lwtMsg.c_str())) {
                        mqttClient.subscribe(topic_sub);
                        String onlineMsg = "{\"module\":\"" + cachedHostname + "\", \"status\":\"online\"}";
                        mqttClient.publish(topic_lwt, onlineMsg.c_str(), true);
                        Serial.println("[MQTT] Connesso a Rocrail.");
                    } else {
                        Serial.printf("[MQTT] Connessione fallita (rc=%d). Riprovo tra 15s...\n", mqttClient.state());
                    }
                } else {
                    Serial.println("[MQTT] mDNS non ha trovato Rocrail. Riprovo tra 15s...");
                }
            }
        } else {
            mqttClient.loop();
        }
    }
}

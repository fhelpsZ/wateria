/*
  WaterIA — exemplo de envio HTTP para o backend Flask.
  Ajuste Wi-Fi, URL do servidor e pinos para a montagem do grupo.
  O Echo do JSN-SR04T deve passar por divisor de tensão antes do ESP32.
*/
#include <WiFi.h>
#include <HTTPClient.h>

const char* WIFI_SSID = "NOME_DA_REDE";
const char* WIFI_PASSWORD = "SENHA_DA_REDE";
// Use o IPv4 do computador na rede local, não localhost/127.0.0.1.
const char* API_URL = "http://192.168.1.100:5000/api/readings";
const int TRIG_PIN = 26;
const int ECHO_PIN = 27;
const unsigned long SEND_EVERY_MS = 3000;
unsigned long lastSend = 0;

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Faixa de espera limitada a aproximadamente 4,5 m.
  const unsigned long duration = pulseIn(ECHO_PIN, HIGH, 26000UL);
  if (duration == 0) return -1.0;
  return duration * 0.0343f / 2.0f;
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP do ESP32: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  if (millis() - lastSend < SEND_EVERY_MS) {
    delay(20);
    return;
  }
  lastSend = millis();
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    return;
  }

  const float distance = readDistanceCm();
  if (distance < 0.0f) {
    Serial.println("Sem eco válido; leitura ignorada.");
    return;
  }

  WiFiClient client;
  HTTPClient http;
  http.setTimeout(2500);
  if (!http.begin(client, API_URL)) {
    Serial.println("Não foi possível abrir a conexão HTTP.");
    return;
  }
  http.addHeader("Content-Type", "application/json");
  String payload = "{\"distance_cm\":" + String(distance, 2) +
                   ",\"device_id\":\"wateria-esp32\",\"source\":\"esp32\"}";
  const int code = http.POST(payload);
  Serial.printf("Distância: %.1f cm | HTTP: %d\n", distance, code);
  if (code > 0) Serial.println(http.getString());
  http.end();
}

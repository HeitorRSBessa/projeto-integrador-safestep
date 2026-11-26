/*
 * Projeto Integrador - Engenharia Eletrica
 * Detector de Queda Vestivel com Alerta Automatico (SafeStep)
 *
 * Hardware minimo (compativel com testes de bancada):
 *  - ESP32 DevKit (LED onboard = GPIO 2, Botao BOOT = GPIO 0)
 *  - MPU6050 (I2C: SDA = GPIO 21, SCL = GPIO 22, VCC = 3.3V, GND = GND)
 *  - Buzzer ativo 5V -> GPIO 25
 *
 * Hardware completo (opcional / vestivel):
 *  - Motor de vibracao (via transistor BC547/2N2222 + diodo 1N4148) -> GPIO 26
 *  - LED Verde (monitorando) -> GPIO 27 (com resistor 220 ohm)
 *  - LED Vermelho (alerta)   -> GPIO 14 (com resistor 220 ohm)
 *  - Botao "Estou bem" / Reset (3s) -> GPIO 32 (INPUT_PULLUP para GND)
 *  - Botao de Panico                -> GPIO 33 (INPUT_PULLUP para GND)
 *
 * Dashboard Web:
 *  - Modo AP (sem internet): SSID "DetectorQueda-ESP32" | Senha "12345678" | http://192.168.4.1
 *  - Modo STA (com internet / hotspot): habilita envio de alerta no Telegram
 */

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <math.h>
#include "dashboard_html.h"

// ================= CONFIGURACAO WI-FI =================
// true  = ESP32 cria sua propria rede Wi-Fi (ideal para apresentacao sem internet)
// false = ESP32 conecta no hotspot do celular / Wi-Fi (necessario para Telegram)
const bool USAR_MODO_AP = false;
const char* AP_SSID     = "DetectorQueda-ESP32";
const char* AP_PASS     = "12345678";

const char* STA_SSID    = "Tp-Link_Bessa";
const char* STA_PASS    = "telefone30273264";

// ================= CONFIGURACAO TELEGRAM =================
const bool TELEGRAM_ATIVO        = true; // Mude para true ao usar USAR_MODO_AP = false
const char* TELEGRAM_BOT_TOKEN   = "8674699208:AAFDb3W_5S1A9iw8cCQ_fci1UmyBW-mm_-A";
const char* TELEGRAM_CHAT_ID     = "9160320336";

// ================= PINOS ESP32 =================
const int PIN_SDA         = 21;
const int PIN_SCL         = 22;
const int PIN_LED_ONBOARD = 2;   // LED azul embutido no ESP32
const int PIN_BTN_BOOT    = 0;   // Botao BOOT fisico do ESP32
const int PIN_BUZZER      = 25;
const int PIN_VIBRA       = 26;
const int PIN_LED_VERDE   = 27;
const int PIN_LED_VERM    = 14;
const int PIN_BTN_CANCEL  = 32;
const int PIN_BTN_PANICO  = 33;

// ================= MPU6050 (I2C DIRETO, +-8g) =================
const uint8_t MPU_ADDR = 0x68;
// Escala +-8g -> 4096 LSB/g (evita saturacao em impactos > 2g)
const float ACCEL_SENS = 4096.0f;

// ================= MAQUINA DE ESTADOS =================
enum EstadoSistema { MONITORANDO, PRE_ALARME, EMERGENCIA };
EstadoSistema estadoAtual = MONITORANDO;

enum EstagioDeteccao {
  EST_NORMAL,
  EST_QUEDA_LIVRE,
  EST_POS_IMPACTO
};
EstagioDeteccao estagioDeteccao = EST_NORMAL;

// ================= PARAMETROS CALIBRAVEIS =================
float limiarQuedaLivre        = 0.50f;   // g (abaixo de 0.50g)
float limiarImpacto           = 2.40f;   // g (acima de 2.40g apos queda livre)
float limiarImpactoDireto     = 3.20f;   // g (choque extremo sem queda livre previa)
float anguloDeitadoMin        = 60.0f;   // graus em relacao a vertical calibrada
unsigned long tempoPreAlarmeMs = 15000;  // 15 segundos para cancelar

const unsigned long JANELA_IMPACTO_MS    = 1000; // ate 1s apos queda livre
const unsigned long TEMPO_CONFIRMACAO_MS = 2000; // 2s de avaliacao pos-impacto
const float MARGEM_IMOBILIDADE_G         = 0.35f; // |A - 1g| < 0.35g = parado

// ================= VARIAVEIS DE RUNTIME =================
WebServer server(80);

float axG = 0.0f, ayG = 0.0f, azG = 1.0f;
float accelMagG = 1.0f;
float anguloAtual = 0.0f;

// Vetor de referencia vertical ("em pe")
float refX = 0.0f, refY = 0.0f, refZ = 1.0f;

unsigned long tUltimaAmostra    = 0;
unsigned long tInicioPreAlarme  = 0;
unsigned long tEstagioInicio    = 0;
unsigned long tBtnCancelPress   = 0;
bool btnCancelSegurando         = false;
bool mpuOk                      = false;
bool alertaTelegramEnviado      = false;

// ================= TELEGRAM =================
void enviarAlertaTelegram() {
  if (!TELEGRAM_ATIVO || USAR_MODO_AP || WiFi.status() != WL_CONNECTED) {
    return;
  }

  WiFiClientSecure client;
  client.setInsecure(); // Evita erro de certificado raiz no ESP32
  HTTPClient https;

  String url = String("https://api.telegram.org/bot") + TELEGRAM_BOT_TOKEN + "/sendMessage";
  if (https.begin(client, url)) {
    https.addHeader("Content-Type", "application/json");
    String msg = "ALERTA DE QUEDA (SafeStep)! Aceleracao: " + String(accelMagG, 2) +
                 "g | Inclinacao: " + String(anguloAtual, 0) + " graus. Verifique imediatamente.";
    String payload = "{\"chat_id\":\"" + String(TELEGRAM_CHAT_ID) + "\",\"text\":\"" + msg + "\"}";
    int code = https.POST(payload);
    Serial.printf("[TELEGRAM] HTTP %d\n", code);
    https.end();
  }
}

// ================= FUNCOES MPU6050 =================
bool iniciarMPU6050() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  // Acorda o MPU6050 (PWR_MGMT_1 = 0)
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  if (Wire.endTransmission(true) != 0) {
    return false;
  }

  // Configura acelerometro para +-8g (ACCEL_CONFIG = 0x10)
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1C);
  Wire.write(0x10);
  Wire.endTransmission(true);

  // Filtro passa-baixa digital (DLPF ~44 Hz) para reduzir ruido
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1A);
  Wire.write(0x03);
  Wire.endTransmission(true);

  return true;
}

bool lerMPU6050() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B); // ACCEL_XOUT_H
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom(MPU_ADDR, (uint8_t)6, (uint8_t)true) != 6) return false;

  int16_t rawX = (Wire.read() << 8) | Wire.read();
  int16_t rawY = (Wire.read() << 8) | Wire.read();
  int16_t rawZ = (Wire.read() << 8) | Wire.read();

  axG = rawX / ACCEL_SENS;
  ayG = rawY / ACCEL_SENS;
  azG = rawZ / ACCEL_SENS;
  accelMagG = sqrtf(axG * axG + ayG * ayG + azG * azG);

  if (accelMagG > 0.2f) {
    float dot = (axG * refX + ayG * refY + azG * refZ) / accelMagG;
    if (dot > 1.0f) dot = 1.0f;
    if (dot < -1.0f) dot = -1.0f;
    anguloAtual = acosf(dot) * (180.0f / PI);
  }
  return true;
}

void calibrarVertical() {
  float sx = 0, sy = 0, sz = 0;
  int validas = 0;
  for (int i = 0; i < 20; i++) {
    if (lerMPU6050()) {
      sx += axG;
      sy += ayG;
      sz += azG;
      validas++;
    }
    delay(10);
  }
  if (validas > 0) {
    float mx = sx / validas;
    float my = sy / validas;
    float mz = sz / validas;
    float norm = sqrtf(mx * mx + my * my + mz * mz);
    if (norm > 0.2f) {
      refX = mx / norm;
      refY = my / norm;
      refZ = mz / norm;
    }
  }
  Serial.printf("[CAL] Vetor vertical calibrado: (%.2f, %.2f, %.2f)\n", refX, refY, refZ);
}

// ================= ALGORITMO DE QUEDA EM 3 ESTAGIOS =================
bool processarDeteccaoQueda(unsigned long agora) {
  switch (estagioDeteccao) {
    case EST_NORMAL:
      if (accelMagG < limiarQuedaLivre) {
        estagioDeteccao = EST_QUEDA_LIVRE;
        tEstagioInicio = agora;
        Serial.printf("[IMU] Estagio 1: Queda livre (A=%.2fg)\n", accelMagG);
      } else if (accelMagG > limiarImpactoDireto) {
        estagioDeteccao = EST_POS_IMPACTO;
        tEstagioInicio = agora;
        Serial.printf("[IMU] Estagio 2: Impacto direto extremo (A=%.2fg)\n", accelMagG);
      }
      break;

    case EST_QUEDA_LIVRE:
      if (accelMagG > limiarImpacto) {
        estagioDeteccao = EST_POS_IMPACTO;
        tEstagioInicio = agora;
        Serial.printf("[IMU] Estagio 2: Impacto apos queda livre (A=%.2fg)\n", accelMagG);
      } else if (agora - tEstagioInicio > JANELA_IMPACTO_MS) {
        estagioDeteccao = EST_NORMAL;
      }
      break;

    case EST_POS_IMPACTO:
      if (agora - tEstagioInicio >= TEMPO_CONFIRMACAO_MS) {
        bool imovel  = fabsf(accelMagG - 1.0f) < MARGEM_IMOBILIDADE_G;
        bool deitado = anguloAtual >= anguloDeitadoMin;
        estagioDeteccao = EST_NORMAL;

        Serial.printf("[IMU] Estagio 3: A=%.2fg, Ang=%.1f graus -> %s\n",
                      accelMagG, anguloAtual, (imovel && deitado) ? "QUEDA CONFIRMADA" : "DESCARTADO");
        if (imovel && deitado) {
          return true;
        }
      }
      break;
  }
  return false;
}

// ================= ATUADORES (NAO-BLOQUEANTES) =================
void atualizarAtuadores(unsigned long agora) {
  if (estadoAtual == MONITORANDO) {
    digitalWrite(PIN_LED_ONBOARD, LOW);
    digitalWrite(PIN_LED_VERDE, HIGH);
    digitalWrite(PIN_LED_VERM, LOW);
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_VIBRA, LOW);
  } else if (estadoAtual == PRE_ALARME) {
    bool pulso = ((agora / 200) % 2) == 0;
    digitalWrite(PIN_LED_ONBOARD, pulso ? HIGH : LOW);
    digitalWrite(PIN_LED_VERDE, LOW);
    digitalWrite(PIN_LED_VERM, pulso ? HIGH : LOW);
    digitalWrite(PIN_BUZZER, pulso ? HIGH : LOW);
    digitalWrite(PIN_VIBRA, pulso ? HIGH : LOW);
  } else {
    digitalWrite(PIN_LED_ONBOARD, HIGH);
    digitalWrite(PIN_LED_VERDE, LOW);
    digitalWrite(PIN_LED_VERM, HIGH);
    digitalWrite(PIN_BUZZER, HIGH);
    digitalWrite(PIN_VIBRA, HIGH);
  }
}

// ================= BOTOES E SERIAL =================
void resetarParaMonitorando(const char* origem) {
  estadoAtual = MONITORANDO;
  estagioDeteccao = EST_NORMAL;
  alertaTelegramEnviado = false;
  Serial.printf("[%s] Sistema retornou para MONITORANDO\n", origem);
}

void verificarBotoesESerial(unsigned long agora) {
  bool cancelPressionado = (digitalRead(PIN_BTN_CANCEL) == LOW) || (digitalRead(PIN_BTN_BOOT) == LOW);
  bool panicoPressionado = (digitalRead(PIN_BTN_PANICO) == LOW);

  if (Serial.available() > 0) {
    char c = Serial.read();
    if ((c == 'c' || c == 'C' || c == 'r' || c == 'R') && estadoAtual != MONITORANDO) {
      resetarParaMonitorando("SERIAL");
    }
  }

  if (panicoPressionado && estadoAtual != EMERGENCIA) {
    estadoAtual = EMERGENCIA;
    estagioDeteccao = EST_NORMAL;
    Serial.println("[BOTAO] Panico acionado -> EMERGENCIA");
  }

  if (cancelPressionado) {
    if (!btnCancelSegurando) {
      btnCancelSegurando = true;
      tBtnCancelPress = agora;
      if (estadoAtual == PRE_ALARME) {
        resetarParaMonitorando("BOTAO");
      }
    } else if (estadoAtual == EMERGENCIA && (agora - tBtnCancelPress >= 3000)) {
      resetarParaMonitorando("BOTAO 3s");
      btnCancelSegurando = false;
    }
  } else {
    btnCancelSegurando = false;
  }
}

// ================= ROTAS WEB SERVER =================
const char* nomeEstado() {
  if (estadoAtual == PRE_ALARME) return "PRE_ALARME";
  if (estadoAtual == EMERGENCIA) return "EMERGENCIA";
  return "MONITORANDO";
}

const char* nomeEstagio() {
  if (estagioDeteccao == EST_QUEDA_LIVRE) return "Queda Livre";
  if (estagioDeteccao == EST_POS_IMPACTO) return "Avaliando";
  return "Normal";
}

void configurarRotasWeb() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", DASHBOARD_HTML);
  });

  server.on("/api/status", HTTP_GET, []() {
    unsigned long agora = millis();
    unsigned long restante = 0;
    if (estadoAtual == PRE_ALARME) {
      unsigned long decorrido = agora - tInicioPreAlarme;
      restante = (decorrido < tempoPreAlarmeMs) ? (tempoPreAlarmeMs - decorrido) : 0;
    }

    char json[360];
    snprintf(json, sizeof(json),
      "{\"estado\":\"%s\",\"estagio\":\"%s\",\"accelG\":%.2f,\"angulo\":%.1f,"
      "\"restanteMs\":%lu,\"limiarQueda\":%.2f,\"limiarImpacto\":%.2f,"
      "\"anguloMin\":%.0f,\"tempoPreMs\":%lu,\"mpuOk\":%s}",
      nomeEstado(), nomeEstagio(), accelMagG, anguloAtual,
      restante, limiarQuedaLivre, limiarImpacto,
      anguloDeitadoMin, tempoPreAlarmeMs, mpuOk ? "true" : "false"
    );
    server.send(200, "application/json", json);
  });

  server.on("/api/cancelar", HTTP_POST, []() {
    if (estadoAtual == PRE_ALARME) {
      resetarParaMonitorando("WEB");
      server.send(200, "text/plain", "Pre-alarme cancelado!");
    } else {
      server.send(200, "text/plain", "Nenhum pre-alarme ativo");
    }
  });

  server.on("/api/reset", HTTP_POST, []() {
    resetarParaMonitorando("WEB");
    server.send(200, "text/plain", "Sistema resetado para Monitorando");
  });

  server.on("/api/panico", HTTP_POST, []() {
    estadoAtual = EMERGENCIA;
    estagioDeteccao = EST_NORMAL;
    server.send(200, "text/plain", "Emergencia acionada!");
  });

  server.on("/api/calibrar", HTTP_POST, []() {
    if (mpuOk) {
      calibrarVertical();
      server.send(200, "text/plain", "Posicao vertical calibrada!");
    } else {
      server.send(500, "text/plain", "MPU6050 nao detectado");
    }
  });

  server.on("/api/config", HTTP_POST, []() {
    if (server.hasArg("queda"))   limiarQuedaLivre = constrain(server.arg("queda").toFloat(), 0.1f, 0.9f);
    if (server.hasArg("impacto")) limiarImpacto    = constrain(server.arg("impacto").toFloat(), 1.5f, 6.0f);
    if (server.hasArg("angulo"))  anguloDeitadoMin = constrain(server.arg("angulo").toFloat(), 25.0f, 85.0f);
    if (server.hasArg("tempo"))   tempoPreAlarmeMs = (unsigned long)constrain(server.arg("tempo").toInt(), 3, 30) * 1000UL;
    server.send(200, "text/plain", "Limiares atualizados!");
  });

  server.begin();
}

// ================= SETUP & LOOP =================
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_LED_ONBOARD, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_VIBRA, OUTPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_VERM, OUTPUT);
  pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
  pinMode(PIN_BTN_CANCEL, INPUT_PULLUP);
  pinMode(PIN_BTN_PANICO, INPUT_PULLUP);

  mpuOk = iniciarMPU6050();
  if (mpuOk) {
    Serial.println("[OK] MPU6050 inicializado em +-8g");
    calibrarVertical();
  } else {
    Serial.println("[AVISO] MPU6050 nao encontrado! Verifique SDA=21, SCL=22, 3.3V e GND.");
  }

  if (USAR_MODO_AP) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("[WIFI] Modo AP ativo -> SSID: %s | Senha: %s | IP: %s\n",
                  AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());
  } else {
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("[WIFI AP] Ativo -> SSID: %s | IP: %s\n",
                  AP_SSID, WiFi.softAPIP().toString().c_str());

    Serial.println("[WIFI] Escaneando redes 2.4 GHz...");
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n; i++) {
      Serial.printf("  - %s (canal %d, sinal %d dBm)\n",
                    WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i));
    }
    WiFi.scanDelete();

    WiFi.begin(STA_SSID, STA_PASS);
    Serial.printf("[WIFI STA] Conectando em %s", STA_SSID);
    int tentativas = 0;
    while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
      delay(300);
      Serial.print(".");
      tentativas++;
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("\n[WIFI STA] Conectado! IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
      Serial.printf("\n[WIFI STA] Ainda tentando conectar (status=%d)\n", (int)WiFi.status());
    }
  }

  configurarRotasWeb();
}

void loop() {
  server.handleClient();
  unsigned long agora = millis();

  // Amostragem do sensor a 50 Hz (a cada 20 ms)
  if (agora - tUltimaAmostra >= 20) {
    tUltimaAmostra = agora;

    if (mpuOk) {
      lerMPU6050();
    }

    verificarBotoesESerial(agora);

    if (estadoAtual == MONITORANDO) {
      if (mpuOk && processarDeteccaoQueda(agora)) {
        estadoAtual = PRE_ALARME;
        tInicioPreAlarme = agora;
        Serial.println("[ESTADO] -> PRE_ALARME (15s para cancelar)");
      }
    } else if (estadoAtual == PRE_ALARME) {
      if (agora - tInicioPreAlarme >= tempoPreAlarmeMs) {
        estadoAtual = EMERGENCIA;
        Serial.println("[ESTADO] -> EMERGENCIA!");
      }
    }

    if (estadoAtual == EMERGENCIA && !alertaTelegramEnviado) {
      alertaTelegramEnviado = true;
      enviarAlertaTelegram();
    }

    atualizarAtuadores(agora);

    // Telemetria estruturada para graficos no PC/Serial Plotter
    Serial.printf("DATA,%.2f,%.1f,%d\n", accelMagG, anguloAtual, (int)estadoAtual);

    static unsigned long tLogWifi = 0;
    static unsigned long tReconectWifi = 0;
    if (!USAR_MODO_AP && WiFi.status() != WL_CONNECTED && (agora - tReconectWifi >= 15000)) {
      tReconectWifi = agora;
      WiFi.disconnect();
      WiFi.begin(STA_SSID, STA_PASS);
      Serial.printf("[WIFI STA] Tentando reconectar em %s...\n", STA_SSID);
    }

    if (agora - tLogWifi >= 5000) {
      tLogWifi = agora;
      if (USAR_MODO_AP) {
        Serial.printf("[WIFI AP] IP: %s\n", WiFi.softAPIP().toString().c_str());
      } else if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WIFI STA] Conectado em %s | IP: %s (AP: %s)\n",
                      STA_SSID, WiFi.localIP().toString().c_str(), WiFi.softAPIP().toString().c_str());
      } else {
        Serial.printf("[WIFI STA] Nao conectado em %s (status=%d) | AP: %s\n",
                      STA_SSID, (int)WiFi.status(), WiFi.softAPIP().toString().c_str());
      }
    }
  }
}

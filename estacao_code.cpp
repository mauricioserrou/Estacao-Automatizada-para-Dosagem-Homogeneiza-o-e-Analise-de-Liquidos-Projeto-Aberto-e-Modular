/*
 * ============================================================================
 * PROJETO: Estação Compacta Automatizada para Dosagem e Análise de Líquidos
 * ARQUIVO: estacao_analise_esp32.ino
 * MICROCONTROLADOR: ESP32-S / ESP32 DevKit V1 (30 pinos, nível lógico 3,3 V)
 * COMPATIBILIDADE: Arduino IDE (ESP32 Board Core v3.x)
 * LICENÇA: Open Source / Open Hardware (Uso Educacional e Científico)
 * ============================================================================
 */

#include <WiFi.h>
#include <WebServer.h>

// ============================================================================
// 1. CONFIGURAÇÃO DE REDE WI-FI (MODO PONTO DE ACESSO - ACCESS POINT)
// ============================================================================
const char* AP_SSID = "Estacao_Analise_ESP32";
const char* AP_PASS = "12345678"; // Mínimo de 8 caracteres

WebServer server(80);

// ============================================================================
// 2. MAPEAMENTO DE PINOS (CONFORME DOCUMENTAÇÃO TÉCNICA E PINOUT)
// ============================================================================
// Bomba 1 - Canal A (Driver Ponte H 1 - Canal A)
const uint8_t PIN_PWM_A = 25; // ENA / PWMA
const uint8_t PIN_DIR_A = 26; // IN1 / AIN1 (IN2 / AIN2 conectado ao GND)

// Bomba 2 - Canal B (Driver Ponte H 1 - Canal B)
const uint8_t PIN_PWM_B = 27; // ENB / PWMB
const uint8_t PIN_DIR_B = 14; // IN3 / BIN1 (IN4 / BIN2 conectado ao GND)

// Bomba 3 - Misturador por Recirculação (Driver Ponte H 2 - Canal A)
const uint8_t PIN_PWM_M = 32; // ENA / PWMA
const uint8_t PIN_DIR_M = 33; // IN1 / AIN1 (IN2 / AIN2 conectado ao GND)

// Interface Física (Chave táctil normalmente aberta)
const uint8_t PIN_BOTAO = 4;  // Configurado com resistor interno INPUT_PULLUP

// Pinos Livres para Expansão Modular de Sensores (Exemplos)
// const uint8_t PIN_SENSOR_ADC_1 = 34; // Entrada analógica pura (pH / Turbidez)
// const uint8_t PIN_SENSOR_ADC_2 = 35; // Entrada analógica pura (Condutividade)

// ============================================================================
// 3. PARÂMETROS PWM (HARDWARE LEDC - 1 kHz, 8 BITS) E TEMPOS DO CICLO
// ============================================================================
const uint32_t PWM_FREQ = 1000; // 1 kHz
const uint8_t  PWM_RES  = 8;    // Resolução de 8 bits (0 a 255)

// Duty cycle padrão (0 a 255) - ajustável conforme vazão calibrada
uint8_t dutyCanalA  = 180; // ~70,6%
uint8_t dutyCanalB  = 150; // ~58,8%
uint8_t dutyMistura = 200; // ~78,4%

// Tempos das etapas (em milissegundos)
unsigned long tempoDosagemA       = 3000;  // Etapa 1: Dosagem A (ajustável via Web)
const unsigned long TEMPO_PAUSA   = 500;   // Etapa 2: Pausa de estabilização (0,5 s)
unsigned long tempoDosagemB       = 2000;  // Etapa 3: Dosagem B (ajustável via Web)
unsigned long tempoMistura        = 15000; // Etapa 4: Mistura por recirculação (15,0 s)
const unsigned long TEMPO_CALIB   = 10000; // Pulso padrão de calibração (10,0 s)
const unsigned long TEMPO_ESCORVA = 5000;  // Pulso padrão de escorva / priming (5,0 s)

// ============================================================================
// 4. MÁQUINA DE ESTADOS (CONTROLE ASSÍNCRONO NÃO-BLOQUEANTE)
// ============================================================================
enum EstadoSistema {
  IDLE,
  DOSANDO_A,
  PAUSA_ESTABILIZACAO,
  DOSANDO_B,
  MISTURANDO,
  CALIBRANDO_A,
  CALIBRANDO_B,
  ESCORVA_MISTURA
};

EstadoSistema estadoAtual = IDLE;
unsigned long tempoInicioEtapa = 0;

// ============================================================================
// 5. FUNÇÕES DE ACIONAMENTO DE POTÊNCIA
// ============================================================================
void pararTodasBombas() {
  digitalWrite(PIN_DIR_A, LOW);
  digitalWrite(PIN_DIR_B, LOW);
  digitalWrite(PIN_DIR_M, LOW);

  ledcWrite(PIN_PWM_A, 0);
  ledcWrite(PIN_PWM_B, 0);
  ledcWrite(PIN_PWM_M, 0);
}

void acionarBomba(uint8_t pinDir, uint8_t pinPwm, uint8_t duty) {
  pararTodasBombas(); // Garante acionamento individual seguro
  digitalWrite(pinDir, HIGH);
  ledcWrite(pinPwm, duty);
}

void mudarEstado(EstadoSistema novoEstado) {
  estadoAtual = novoEstado;
  tempoInicioEtapa = millis();

  switch (estadoAtual) {
    case IDLE:
      pararTodasBombas();
      Serial.println("[STATUS] Sistema em espera (IDLE).");
      break;

    case DOSANDO_A:
      Serial.println("[ETAPA 1/4] Dosando Canal A...");
      acionarBomba(PIN_DIR_A, PIN_PWM_A, dutyCanalA);
      break;

    case PAUSA_ESTABILIZACAO:
      pararTodasBombas();
      Serial.println("[ETAPA 2/4] Pausa de estabilizacao (0,5 s)...");
      break;

    case DOSANDO_B:
      Serial.println("[ETAPA 3/4] Dosando Canal B...");
      acionarBomba(PIN_DIR_B, PIN_PWM_B, dutyCanalB);
      break;

    case MISTURANDO:
      Serial.println("[ETAPA 4/4] Misturando por recirculacao (15,0 s)...");
      acionarBomba(PIN_DIR_M, PIN_PWM_M, dutyMistura);
      break;

    case CALIBRANDO_A:
      Serial.println("[CALIBRACAO] Canal A ativo por 10,0 s...");
      acionarBomba(PIN_DIR_A, PIN_PWM_A, dutyCanalA);
      break;

    case CALIBRANDO_B:
      Serial.println("[CALIBRACAO] Canal B ativo por 10,0 s...");
      acionarBomba(PIN_DIR_B, PIN_PWM_B, dutyCanalB);
      break;

    case ESCORVA_MISTURA:
      Serial.println("[ESCORVA] Bomba de recirculacao ativa por 5,0 s...");
      acionarBomba(PIN_DIR_M, PIN_PWM_M, dutyMistura);
      break;
  }
}

String obterTextoStatus() {
  switch (estadoAtual) {
    case IDLE:                return "Pronto para iniciar";
    case DOSANDO_A:           return "Etapa 1/4: Dosando Canal A...";
    case PAUSA_ESTABILIZACAO: return "Etapa 2/4: Pausa (0,5 s)...";
    case DOSANDO_B:           return "Etapa 3/4: Dosando Canal B...";
    case MISTURANDO:          return "Etapa 4/4: Misturando (15,0 s)...";
    case CALIBRANDO_A:        return "Calibrando Canal A (10,0 s)...";
    case CALIBRANDO_B:        return "Calibrando Canal B (10,0 s)...";
    case ESCORVA_MISTURA:     return "Escorvando Misturador (5,0 s)...";
    default:                  return "Desconhecido";
  }
}

// ============================================================================
// 6. INTERFACE WEB RESPONSIVA (WEB APP EMBARCADO)
// ============================================================================
String gerarHTML() {
  String html = R"rawliteral(
  <!DOCTYPE html>
  <html lang="pt-BR">
  <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Estação de Análise - ESP32</title>
    <style>
      body { font-family: Arial, sans-serif; background: #f0f2f5; color: #1c1e21; margin: 0; padding: 16px; }
      .container { max-width: 440px; margin: auto; background: #fff; padding: 20px; border-radius: 12px; box-shadow: 0 2px 10px rgba(0,0,0,0.08); }
      h2 { margin-top: 0; font-size: 20px; text-align: center; color: #0d47a1; }
      .status-box { background: #e3f2fd; color: #0d47a1; padding: 12px; border-radius: 8px; text-align: center; font-weight: bold; margin-bottom: 16px; }
      label { display: block; font-size: 13px; font-weight: bold; margin-top: 10px; color: #444; }
      input { width: 100%; padding: 8px; margin-top: 4px; border: 1px solid #ccc; border-radius: 6px; box-sizing: border-box; font-size: 15px; }
      button { width: 100%; padding: 12px; margin-top: 12px; border: none; border-radius: 8px; font-size: 15px; font-weight: bold; cursor: pointer; }
      .btn-start { background: #2e7d32; color: #fff; }
      .btn-stop  { background: #c62828; color: #fff; }
      .btn-save  { background: #1565c0; color: #fff; }
      .btn-cal   { background: #455a64; color: #fff; font-size: 13px; padding: 10px; }
      .grid-3 { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 8px; margin-top: 8px; }
      .section-title { margin-top: 20px; padding-top: 12px; border-top: 1px solid #eee; font-size: 14px; font-weight: bold; color: #333; }
    </style>
    <script>
      setInterval(() => {
        fetch('/status').then(r => r.text()).then(txt => {
          document.getElementById('status').innerText = txt;
        });
      }, 1000);
    </script>
  </head>
  <body>
    <div class="container">
      <h2>Estação Compacta de Análise</h2>
      <div class="status-box" id="status">)rawliteral" + obterTextoStatus() + R"rawliteral(</div>

      <button class="btn-start" onclick="fetch('/iniciar')">INICIAR CICLO AUTOMATIZADO</button>
      <button class="btn-stop" onclick="fetch('/parar')">PARADA DE EMERGÊNCIA</button>

      <div class="section-title">Parâmetros de Dosagem e Mistura</div>
      <form action="/config" method="GET">
        <label>Tempo Dosagem Canal A (segundos):</label>
        <input type="number" step="0.1" min="0.1" name="tA" value=")rawliteral" + String(tempoDosagemA / 1000.0, 1) + R"rawliteral(">

        <label>Tempo Dosagem Canal B (segundos):</label>
        <input type="number" step="0.1" min="0.1" name="tB" value=")rawliteral" + String(tempoDosagemB / 1000.0, 1) + R"rawliteral(">

        <label>Tempo Mistura / Recirculação (segundos):</label>
        <input type="number" step="0.5" min="1.0" name="tM" value=")rawliteral" + String(tempoMistura / 1000.0, 1) + R"rawliteral(">

        <button type="submit" class="btn-save">Salvar Parâmetros</button>
      </form>

      <div class="section-title">Calibração (10 s) e Escorva (Priming)</div>
      <div class="grid-3">
        <button class="btn-cal" onclick="fetch('/calA')">Calibrar A (10s)</button>
        <button class="btn-cal" onclick="fetch('/calB')">Calibrar B (10s)</button>
        <button class="btn-cal" onclick="fetch('/escorvaM')">Escorva M (5s)</button>
      </div>
    </div>
  </body>
  </html>
  )rawliteral";
  return html;
}

void configurarRotasWeb() {
  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", gerarHTML());
  });

  server.on("/status", HTTP_GET, []() {
    server.send(200, "text/plain", obterTextoStatus());
  });

  server.on("/iniciar", HTTP_GET, []() {
    if (estadoAtual == IDLE) {
      mudarEstado(DOSANDO_A);
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/parar", HTTP_GET, []() {
    mudarEstado(IDLE);
    server.send(200, "text/plain", "PARADO");
  });

  server.on("/config", HTTP_GET, []() {
    if (estadoAtual == IDLE) {
      if (server.hasArg("tA")) tempoDosagemA = (unsigned long)(server.arg("tA").toFloat() * 1000.0);
      if (server.hasArg("tB")) tempoDosagemB = (unsigned long)(server.arg("tB").toFloat() * 1000.0);
      if (server.hasArg("tM")) tempoMistura  = (unsigned long)(server.arg("tM").toFloat() * 1000.0);
    }
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.on("/calA", HTTP_GET, []() {
    if (estadoAtual == IDLE) mudarEstado(CALIBRANDO_A);
    server.send(200, "text/plain", "OK");
  });

  server.on("/calB", HTTP_GET, []() {
    if (estadoAtual == IDLE) mudarEstado(CALIBRANDO_B);
    server.send(200, "text/plain", "OK");
  });

  server.on("/escorvaM", HTTP_GET, []() {
    if (estadoAtual == IDLE) mudarEstado(ESCORVA_MISTURA);
    server.send(200, "text/plain", "OK");
  });
}

// ============================================================================
// 7. SETUP E LOOP PRINCIPAL
// ============================================================================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_DIR_A, OUTPUT);
  pinMode(PIN_DIR_B, OUTPUT);
  pinMode(PIN_DIR_M, OUTPUT);
  pinMode(PIN_BOTAO, INPUT_PULLUP);

  // Configura canais PWM via hardware LEDC (1 kHz, 8 bits - ESP32 Core v3.x)
  ledcAttach(PIN_PWM_A, PWM_FREQ, PWM_RES);
  ledcAttach(PIN_PWM_B, PWM_FREQ, PWM_RES);
  ledcAttach(PIN_PWM_M, PWM_FREQ, PWM_RES);

  pararTodasBombas();

  // Inicializa ponto de acesso Wi-Fi
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.println("\n=== Estacao de Analise Iniciada ===");
  Serial.print("Rede Wi-Fi (AP): ");
  Serial.println(AP_SSID);
  Serial.print("IP de Acesso: ");
  Serial.println(WiFi.softAPIP());

  configurarRotasWeb();
  server.begin();
}

void loop() {
  server.handleClient();

  // Disparo pelo botão físico na bancada com debounce
  if (estadoAtual == IDLE && digitalRead(PIN_BOTAO) == LOW) {
    delay(50);
    if (digitalRead(PIN_BOTAO) == LOW) {
      mudarEstado(DOSANDO_A);
    }
  }

  unsigned long agora = millis();

  switch (estadoAtual) {
    case DOSANDO_A:
      if (agora - tempoInicioEtapa >= tempoDosagemA) {
        mudarEstado(PAUSA_ESTABILIZACAO);
      }
      break;

    case PAUSA_ESTABILIZACAO:
      if (agora - tempoInicioEtapa >= TEMPO_PAUSA) {
        mudarEstado(DOSANDO_B);
      }
      break;

    case DOSANDO_B:
      if (agora - tempoInicioEtapa >= tempoDosagemB) {
        mudarEstado(MISTURANDO);
      }
      break;

    case MISTURANDO:
      if (agora - tempoInicioEtapa >= tempoMistura) {
        mudarEstado(IDLE);
        Serial.println("[CONCLUIDO] Amostra homogeneizada e pronta para leitura.");
      }
      break;

    case CALIBRANDO_A:
    case CALIBRANDO_B:
      if (agora - tempoInicioEtapa >= TEMPO_CALIB) {
        mudarEstado(IDLE);
      }
      break;

    case ESCORVA_MISTURA:
      if (agora - tempoInicioEtapa >= TEMPO_ESCORVA) {
        mudarEstado(IDLE);
      }
      break;

    case IDLE:
    default:
      break;
  }
}

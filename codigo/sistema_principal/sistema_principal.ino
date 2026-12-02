
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "pagina.h"

// ---------- Wi-Fi (hotspot 2,4 GHz) ----------
const char* WIFI_SSID = "";
const char* WIFI_PASS = "";

// ---------- Pinos ----------
const int PIN_TRIG = 14;
const int PIN_ECHO = 3;
const int PIN_MQ2  = 2;
const int PIN_R    = 18;
const int PIN_G    = 19;
const int PIN_B    = 20;
const int PIN_BUZ  = 21;

const bool LED_ANODO_COMUM = false;

// ---------- Calibração do nível ----------
float DIST_VAZIO_CM = 30.0;
float DIST_CHEIO_CM = 8.0;

// ---------- Calibração do gás ----------
int GAS_AVISO  = 2300;
int GAS_LIMITE = 3000;

// Ignorar leituras de gás durante os primeiros 3 minutos
const unsigned long GAS_IGNORAR_MS = 180000;

// ---------- Limiares do nível ----------
const float NIVEL_AVISO  = 70.0;
const float NIVEL_ALERTA = 90.0;

// Aquecimento inicial apresentado no LCD
const int AQUECIMENTO_S = 30;

// ---------- Objetos ----------
LiquidCrystal_I2C *lcd = nullptr;
WebServer servidor(80);

// ---------- Variáveis dos sensores ----------
float nivelPct = 0;
float ultimaDist = 30.0;

int gasRaw = 0;
int gasPct = 0;

// 0 = NORMAL, 1 = AVISO, 2 = ALERTA
int estadoNivel = 0;
int estadoGas = 0;
int estado = 0;

const char* NOMES[] = {
  "NORMAL",
  "AVISO",
  "ALERTA"
};

// ---------- Temporizadores ----------
unsigned long tSensores = 0;
unsigned long tBuzzer = 0;
unsigned long tLed = 0;

bool buzLigado = false;
bool ledLigado = true;
bool nivelCriticoAnterior = false;


// ==================================================
// LEITURA DO SENSOR ULTRASSONICO
// ==================================================

float lerDistanciaCm() {

  float v[5];
  int n = 0;

  for (int i = 0; i < 5; i++) {

    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);

    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);

    digitalWrite(PIN_TRIG, LOW);

    unsigned long t = pulseIn(PIN_ECHO, HIGH, 30000);

    if (t > 0) {
      v[n++] = t * 0.0343 / 2.0;
    }

    delay(25);
  }

  if (n == 0) {
    return -1;
  }

  // Ordenar valores
  for (int i = 1; i < n; i++) {

    float k = v[i];
    int j = i - 1;

    while (j >= 0 && v[j] > k) {
      v[j + 1] = v[j];
      j--;
    }

    v[j + 1] = k;
  }

  // Devolver mediana
  return v[n / 2];
}


// ==================================================
// LEITURA DO SENSOR MQ-2
// ==================================================

int lerGasRaw() {

  long soma = 0;

  for (int i = 0; i < 10; i++) {
    soma += analogRead(PIN_MQ2);
    delay(2);
  }

  return soma / 10;
}


// ==================================================
// ATUALIZAR ESTADOS DOS SENSORES
// ==================================================

void atualizaSensores() {

  // ---------- NÍVEL DE ENCHIMENTO ----------

  float d = lerDistanciaCm();

  if (d > 0) {
    ultimaDist = d;
  }

  nivelPct =
    (DIST_VAZIO_CM - ultimaDist) /
    (DIST_VAZIO_CM - DIST_CHEIO_CM) * 100.0;

  nivelPct = constrain(nivelPct, 0.0, 100.0);

  if (nivelPct >= NIVEL_ALERTA) {
    estadoNivel = 2;
  }
  else if (nivelPct >= NIVEL_AVISO) {
    estadoNivel = 1;
  }
  else {
    estadoNivel = 0;
  }


  // ---------- GÁS MQ-2 ----------

  gasRaw = lerGasRaw();

  gasPct = constrain(
    map(gasRaw, 0, 4095, 0, 100),
    0,
    100
  );

  if (millis() < GAS_IGNORAR_MS) {
    estadoGas = 0;
  }
  else if (gasRaw > GAS_LIMITE) {
    estadoGas = 2;
  }
  else if (gasRaw > GAS_AVISO) {
    estadoGas = 1;
  }
  else {
    estadoGas = 0;
  }


  // ---------- ESTADO GERAL ----------

  estado = max(estadoNivel, estadoGas);
}


// ==================================================
// CONTROLO DO LED RGB
// ==================================================

void cor(int r, int g, int b) {

  if (LED_ANODO_COMUM) {
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }

  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}


void atualizaLeds() {

  // GÁS EM ALERTA: VERMELHO A PISCAR
  if (estadoGas == 2) {

    if (millis() - tLed >= 400) {
      tLed = millis();
      ledLigado = !ledLigado;
    }

    if (ledLigado) {
      cor(255, 0, 0);
    }
    else {
      cor(0, 0, 0);
    }
  }

  // ENCHIMENTO CRÍTICO: VERMELHO FIXO
  else if (estadoNivel == 2) {

    ledLigado = true;
    cor(255, 0, 0);
  }

  // AVISO DE ENCHIMENTO OU GÁS
  else if (estadoNivel == 1 || estadoGas == 1) {

    ledLigado = true;
    cor(255, 255, 0);
  }

  // ESTADO NORMAL
  else {

    ledLigado = true;
    cor(0, 255, 0);
  }
}


// ==================================================
// CONTROLO DO BUZZER
// ==================================================

void buzzer(bool ligado) {

  ledcWrite(PIN_BUZ, ligado ? 128 : 0);
}



void atualizaBuzzer() {

  // GÁS EM ALERTA: ALARME INTERMITENTE
  if (estadoGas == 2) {

    if (millis() - tBuzzer >= 300) {
      tBuzzer = millis();
      buzLigado = !buzLigado;
      buzzer(buzLigado);
    }
  }

  // ENCHIMENTO CRÍTICO: BIPS REPETIDOS
  else if (estadoNivel == 2) {

    if (millis() - tBuzzer >= 1000) {
      tBuzzer = millis();
      buzLigado = !buzLigado;
      buzzer(buzLigado);
    }
  }

  // SEM ALERTAS
  else {
    buzzer(false);
    buzLigado = false;
  }

  nivelCriticoAnterior = (estadoNivel == 2);
}

// ==================================================
// MOSTRAR INFORMAÇÕES NO LCD
// ==================================================

void mostraLcd() {

  if (!lcd) return;

  char t[20];
  char l1[20];
  char l2[20];

  snprintf(
    t,
    sizeof(t),
    "N:%3d%% %s",
    (int)nivelPct,
    NOMES[estadoNivel]
  );

  snprintf(l1, sizeof(l1), "%-16s", t);

  snprintf(
    t,
    sizeof(t),
    "G:%3d%% %s",
    gasPct,
    NOMES[estadoGas]
  );

  snprintf(l2, sizeof(l2), "%-16s", t);

  lcd->setCursor(0, 0);
  lcd->print(l1);

  lcd->setCursor(0, 1);
  lcd->print(l2);
}


// ==================================================
// LIGAÇÃO WI-FI
// ==================================================

void ligaWiFi() {

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long t0 = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - t0 < 15000
  ) {
    delay(300);
  }

  // Se não conseguir ligar ao hotspot,
  // cria a sua própria rede Wi-Fi.
  if (WiFi.status() != WL_CONNECTED) {

    WiFi.mode(WIFI_AP);

    WiFi.softAP("CLI-Caixote", "12345678");
  }
}


// ==================================================
// ENDEREÇO IP
// ==================================================

String enderecoIP() {

  return (WiFi.getMode() == WIFI_AP)
    ? WiFi.softAPIP().toString()
    : WiFi.localIP().toString();
}


// ==================================================
// SERVIDOR WEB
// ==================================================

void enviaPagina() {

  servidor.send_P(200, "text/html", PAGINA);
}


void enviaDados() {

  char buf[200];

  snprintf(
    buf,
    sizeof(buf),
    "{\"nivel\":%d,\"gas\":%d,\"est_nivel\":\"%s\",\"est_gas\":\"%s\",\"gas_raw\":%d}",
    (int)nivelPct,
    gasPct,
    NOMES[estadoNivel],
    NOMES[estadoGas],
    gasRaw
  );

  servidor.sendHeader("Cache-Control", "no-store");

  servidor.send(
    200,
    "application/json",
    buf
  );
}


// ==================================================
// SETUP
// ==================================================

void setup() {

  Serial.begin(115200);

  delay(1000);


  // ---------- CONFIGURAR PINOS ----------

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);

  cor(0, 0, 0);


  // ---------- CONFIGURAR BUZZER ----------

  ledcAttach(PIN_BUZ, 2000, 8);

  buzzer(false);


  // ---------- CONFIGURAR ADC ----------

  analogReadResolution(12);

  analogSetPinAttenuation(PIN_MQ2, ADC_11db);


  // ---------- CONFIGURAR LCD ----------

  Wire.begin(6, 7);

  byte endereco = 0;

  for (byte a = 1; a < 127; a++) {

    Wire.beginTransmission(a);

    if (Wire.endTransmission() == 0) {
      endereco = a;
      break;
    }
  }

  if (endereco != 0) {

    lcd = new LiquidCrystal_I2C(endereco, 16, 2);

    lcd->init();
    lcd->backlight();

    lcd->setCursor(0, 0);
    lcd->print("CLI a iniciar");
  }
  else {

    Serial.println("LCD nao encontrado");
  }


  // ---------- AQUECIMENTO INICIAL ----------

  for (int s = AQUECIMENTO_S; s > 0; s--) {

    if (lcd) {

      char b[20];

      snprintf(
        b,
        sizeof(b),
        "Aquecer MQ2 %2ds",
        s
      );

      lcd->setCursor(0, 1);
      lcd->print(b);
    }

    delay(1000);
  }


  // ---------- LIGAR WI-FI ----------

  if (lcd) {
    lcd->clear();
    lcd->print("A ligar Wi-Fi...");
  }

  ligaWiFi();


  // ---------- INICIAR SERVIDOR ----------

  servidor.on("/", enviaPagina);
  servidor.on("/data", enviaDados);

  servidor.begin();


  Serial.print("IP: ");
  Serial.println(enderecoIP());


  if (lcd) {

    lcd->clear();

    lcd->setCursor(0, 0);
    lcd->print("Abrir no browser");

    lcd->setCursor(0, 1);
    lcd->print(enderecoIP());

    delay(4000);

    lcd->clear();
  }
}


// ==================================================
// LOOP PRINCIPAL
// ==================================================

void loop() {

  servidor.handleClient();

  // Atualizar continuamente LED e buzzer
  atualizaBuzzer();
  atualizaLeds();


  // Atualizar sensores a cada segundo
  if (millis() - tSensores >= 1000) {

    tSensores = millis();

    atualizaSensores();

    mostraLcd();


    // ---------- MONITOR SÉRIE ----------

    Serial.printf(
      "Dist=%.1fcm Nivel=%.0f%% (%s) | Gas=%d (%d%%) (%s)\n",
      ultimaDist,
      nivelPct,
      NOMES[estadoNivel],
      gasRaw,
      gasPct,
      NOMES[estadoGas]
    );
  }
}

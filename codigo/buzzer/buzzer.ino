const int PIN_BUZ = 21;
unsigned long tBuzzer = 0;
bool buzLigado = false;

void buzzer(bool ligado) {
  ledcWrite(PIN_BUZ, ligado ? 128 : 0);
}

void setup() {
  ledcAttach(PIN_BUZ, 2000, 8);
  buzzer(false);
}

void loop() {
  if (millis() - tBuzzer >= 400) {
    tBuzzer = millis();
    buzLigado = !buzLigado;
    buzzer(buzLigado);
  }
}

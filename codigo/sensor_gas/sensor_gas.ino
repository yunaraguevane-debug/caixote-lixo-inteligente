const int PIN_MQ2 = 2;
int GAS_AVISO  = 2300;
int GAS_LIMITE = 3000;

int gasRaw = 0, gasPct = 0, estadoGas = 0;

int lerGasRaw() {
  long soma = 0;
  for (int i = 0; i < 10; i++) { soma += analogRead(PIN_MQ2); delay(2); }
  return soma / 10;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_MQ2, ADC_11db);
  delay(5000);
}

void loop() {
  gasRaw = lerGasRaw();
  gasPct = constrain(map(gasRaw, 0, 4095, 0, 100), 0, 100);

  if (gasRaw > GAS_LIMITE)     estadoGas = 2;
  else if (gasRaw > GAS_AVISO) estadoGas = 1;
  else                         estadoGas = 0;

  Serial.printf("Gas=%d (%d%%) estado=%d\n", gasRaw, gasPct, estadoGas);
  delay(1000);
}

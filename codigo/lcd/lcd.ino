#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C *lcd = nullptr;

void setup() {
  Serial.begin(115200);
  Wire.begin(6, 7);

  byte endereco = 0;
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { endereco = a; break; }
  }
  if (endereco == 0) { Serial.println("LCD nao encontrado"); return; }

  lcd = new LiquidCrystal_I2C(endereco, 16, 2);
  lcd->init();
  lcd->backlight();
}

void loop() {
  if (!lcd) return;
  lcd->setCursor(0, 0); lcd->print("N: 45% NORMAL   ");
  lcd->setCursor(0, 1); lcd->print("G: 12% NORMAL   ");
  delay(1000);
}

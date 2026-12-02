const int PIN_R = 18, PIN_G = 19, PIN_B = 20;
const bool LED_ANODO_COMUM = false;

void cor(int r, int g, int b) {
  if (LED_ANODO_COMUM) { r = 255 - r; g = 255 - g; b = 255 - b; }
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

void setup() {
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);
}

void loop() {
  cor(0, 255, 0);   delay(1000);
  cor(255, 255, 0); delay(1000);
  cor(255, 0, 0);   delay(1000);
}

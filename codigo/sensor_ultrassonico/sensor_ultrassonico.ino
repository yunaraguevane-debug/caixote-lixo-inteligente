const int PIN_TRIG = 14;
const int PIN_ECHO = 3;

float lerDistanciaCm() {
  float v[5];
  int n = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    unsigned long t = pulseIn(PIN_ECHO, HIGH, 30000);
    if (t > 0) v[n++] = t * 0.0343 / 2.0;
    delay(25);
  }
  if (n == 0) return -1;
  for (int i = 1; i < n; i++) {
    float k = v[i]; int j = i - 1;
    while (j >= 0 && v[j] > k) { v[j + 1] = v[j]; j--; }
    v[j + 1] = k;
  }
  return v[n / 2];
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
}

void loop() {
  Serial.printf("Dist = %.1f cm\n", lerDistanciaCm());
  delay(500);
}

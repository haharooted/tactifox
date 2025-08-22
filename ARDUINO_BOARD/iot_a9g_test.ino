// MKR FOX 1200  +  A9G, GPS‑only
// Serial  = USB console
// Serial1 = A9G on pins 13 (TX) / 14 (RX)
// PWRKEY  = pin 7 (active‑LOW pulse)

const byte PWRKEY = 7;

void powerOnA9G() {
  pinMode(PWRKEY, OUTPUT);
  digitalWrite(PWRKEY, LOW);          // press
  delay(1100);                        // ≥1 s
  digitalWrite(PWRKEY, HIGH);         // release
  pinMode(PWRKEY, INPUT_PULLUP);      // idle state
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial1.begin(115200);
  Serial.println(F("Powering A9G…"));
  powerOnA9G();
  delay(3000);                        // give GNSS time to boot

  Serial1.println("AT+GPS=1");        // enable GPS
  delay(1000);
}

void loop() {
  static unsigned long t0 = 0;
  if (millis() - t0 > 5000) {         // every 5 s ask for a fix
    Serial1.println("AT+LOCATION=2");
    t0 = millis();
  }

  // pass everything through for monitoring
  while (Serial1.available())
    Serial.write(Serial1.read());
  while (Serial.available())
    Serial1.write(Serial.read());
}

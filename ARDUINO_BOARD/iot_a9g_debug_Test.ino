/*
 * MKR FOX 1200  —  A9G GPS‑only demo with debugging
 * ------------------------------------------------
 * Serial   (USB)        : debug console 115 200 8N1
 * Serial1 (pins 13/14)  : A9G UART 115 200 8N1
 * PWRKEY  (pin 7)       : active‑LOW 1 s pulse to power the modem
 * LED_BUILTIN (pin 6)   : blinks while searching, solid when fixed
 */

const byte PWRKEY = 7;
const uint32_t BAUD = 115200;
const unsigned long AT_TIMEOUT = 1500;    // ms
unsigned long lastLocReq = 0;
bool hasFix = false;

/* ---- helper: send AT command and wait for OK/ERROR or timeout ---- */
bool sendAT(const char *cmd, unsigned long timeout = AT_TIMEOUT) {
  Serial.print(F(">>> "));
  Serial.println(cmd);
  Serial1.println(cmd);

  String buf;
  unsigned long t0 = millis();
  while (millis() - t0 < timeout) {
    while (Serial1.available()) {
      char c = Serial1.read();
      buf += c;
      Serial.write(c);                 // echo to console live
      if (buf.endsWith("OK\r\n"))      return true;
      if (buf.indexOf("ERROR") >= 0)   return false;
    }
  }
  Serial.println(F("*** TIMEOUT ***"));
  return false;
}

/* ---- helper: pulse PWRKEY low for ≥1 s ---- */
void powerOnA9G() {
  pinMode(PWRKEY, OUTPUT);
  digitalWrite(PWRKEY, LOW);
  delay(1100);
  digitalWrite(PWRKEY, HIGH);
  pinMode(PWRKEY, INPUT_PULLUP);       // idle high‑Z
}

/* ---- setup ---- */
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  Serial.begin(BAUD);
  while (!Serial);                     // wait for console

  Serial1.begin(BAUD);
  Serial.println(F("\n=== Powering A9G ==="));
  powerOnA9G();
  delay(3000);                         // let baseband + GNSS boot

  sendAT("AT");                        // basic ping
  sendAT("ATE0");                      // echo off (less noise)
  sendAT("AT+GPS=1");                  // GNSS on
  sendAT("AT+GPSRD=1");                // start 1 Hz NMEA stream
}

/* ---- very tiny parser for $GPGSV ---- */
void parseNMEA(const String &line) {
  if (!line.startsWith("$GPGSV,")) return;

  int fields[4] = {0};
  byte f = 0;
  for (uint16_t i = 0; i < line.length() && f < 4; i++) {
    if (line[i] == ',') ++f;
    else if (isdigit(line[i]) && f < 4) {
      fields[f] = fields[f] * 10 + (line[i] - '0');
    }
  }
  /* fields[2] holds ' Satellites in view' */
  byte inView = fields[2];
  Serial.print(F("[GSV] Sats in view: "));
  Serial.println(inView);
}

/* ---- loop ---- */
void loop() {
  /* stream everything from modem to console, parse NMEA on the fly */
  static String line;
  while (Serial1.available()) {
    char c = Serial1.read();
    Serial.write(c);
    if (c == '\n') {                   // end of NMEA/response line
      parseNMEA(line);
      if (line.startsWith("+LOCATION: ")) {
        if (line.indexOf(',') > 12) {  // crude check for real coords
          hasFix = true;
          digitalWrite(LED_BUILTIN, HIGH);
        }
      }
      line = "";
    } else if (c != '\r') {
      line += c;
    }
  }

  /* blink LED fast while searching */
  static unsigned long lastBlink = 0;
  if (!hasFix && millis() - lastBlink > 200) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    lastBlink = millis();
  }

  /* ask for location every 5 s until we have one */
  if (!hasFix && millis() - lastLocReq > 5000) {
    sendAT("AT+LOCATION=2");
    lastLocReq = millis();
  }

  /* pass anything typed in Serial Monitor straight to the modem */
  while (Serial.available())
    Serial1.write(Serial.read());
}

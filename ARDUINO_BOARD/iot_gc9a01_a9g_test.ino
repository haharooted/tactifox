/**************************************************************************
 *  MKR FOX 1200  +  A9G  +  GC9A01 round display
 *  --------------------------------------------------
 *  USB Serial      : debug console 115 200 8N1
 *  Serial1 (13/14) : A9G UART      115 200 8N1
 *  PWRKEY (D7)     : LOW pulse to power the modem
 *  LED_BUILTIN     : blinks while searching, solid on fix
 *
 *  Display wiring:
 *    CS  -> D5
 *    DC  -> D6
 *    RST -> D4
 *    MOSI-> D8 (MOSI silk)
 *    SCK -> D9 (SCK  silk)
 *    VCC -> 3V3
 *    GND -> GND
 *************************************************************************/

#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <TinyGPSPlus.h>

/* -------- pins ------------------------------------------------------- */
const byte TFT_CS   = 5;
const byte TFT_DC   = 6;
const byte TFT_RST  = 4;
const byte TFT_MOSI = 8;
const byte TFT_SCK  = 9;

const byte PWRKEY   = 7;                 // A9G power key
const byte LED_PIN  = LED_BUILTIN;       // on‑board LED (pin 6)

/* -------- objects ---------------------------------------------------- */
Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST, TFT_MOSI, TFT_SCK);
TinyGPSPlus gps;

/* -------- modem helpers --------------------------------------------- */
const uint32_t BAUD = 115200;
const unsigned long AT_TIMEOUT = 1500;   // ms

bool sendAT(const char *cmd, unsigned long timeout = AT_TIMEOUT)
{
  Serial.print(F(">>> "));
  Serial.println(cmd);

  Serial1.println(cmd);
  String buf;
  unsigned long t0 = millis();

  while (millis() - t0 < timeout) {
    while (Serial1.available()) {
      char c = Serial1.read();
      Serial.write(c);                   // echo live to console
      buf += c;
      if (buf.endsWith("OK\r\n"))  return true;
      if (buf.indexOf("ERROR") >= 0) return false;
    }
  }
  Serial.println(F("*** TIMEOUT ***"));
  return false;
}

void powerOnA9G()
{
  pinMode(PWRKEY, OUTPUT);
  digitalWrite(PWRKEY, LOW);
  delay(1100);                           // ≥1 s low to turn on
  digitalWrite(PWRKEY, HIGH);
  pinMode(PWRKEY, INPUT_PULLUP);         // idle
}

/* -------- setup ------------------------------------------------------ */
void setup()
{
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.begin(BAUD);
  while (!Serial);                       // wait for console

  Serial1.begin(BAUD);

  Serial.println(F("\n=== Powering A9G ==="));
  powerOnA9G();
  delay(3000);                           // GNSS/baseband boot

  sendAT("AT");                          // basic ping
  sendAT("ATE0");                        // echo off
  sendAT("AT+GPS=1");                    // GNSS on
  sendAT("AT+GPSRD=1");                  // 1 Hz NMEA

  /* ---- TFT init ---- */
  tft.begin();
  tft.setRotation(0);
  tft.fillScreen(0x0000);
  tft.setTextColor(0xFFFF);
  tft.setTextSize(2);
  tft.setCursor(10, 110);
  tft.print(F("Waiting GPS…"));
}

/* -------- globals for loop ------------------------------------------ */
bool hasFix            = false;
byte lastSatCount      = 0;
unsigned long lastBlink= 0;
unsigned long lastDisp = 0;
unsigned long lastLocRq= 0;

/* -------- main loop -------------------------------------------------- */
void loop()
{
  /* 1. Pipe bytes from modem to console & TinyGPS++ */
  static String line;
  while (Serial1.available()) {
    char c = Serial1.read();
    Serial.write(c);                     // raw echo

    gps.encode(c);                       // feed parser

    // collect full lines for extra debug
    if (c == '\n') {
      if (line.startsWith("$GPGSV,")) {
        // satellites in view sentence
        Serial.print(F("[DBG] GSV line: "));
        Serial.println(line);
      }
      line = "";
    } else if (c != '\r') {
      line += c;
    }
  }

  /* 2. Blink LED while searching */
  if (!hasFix && millis() - lastBlink > 200) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    lastBlink = millis();
  }

  /* 3. Update display once per second */
  if (millis() - lastDisp > 1000) {
    lastDisp = millis();

    if (gps.satellites.isValid()) {
      byte sats = gps.satellites.value();
      if (sats != lastSatCount) {
        Serial.print(F("[DBG] Satellites in view = "));
        Serial.println(sats);
        lastSatCount = sats;
      }
      tft.fillCircle(120, 120, 110, 0x0000);
      tft.setCursor(40, 110);
      tft.print(F("Sats: "));
      tft.print(sats);
    } else {
      tft.fillCircle(120, 120, 110, 0x0000);
      tft.setCursor(50, 110);
      tft.print(F("No Fix"));
    }
  }

  /* 4. When TinyGPS++ reports a fix, solid LED */
  if (gps.location.isUpdated()) {
    if (!hasFix && gps.location.isValid()) {
      hasFix = true;
      digitalWrite(LED_PIN, HIGH);       // solid
      Serial.println(F("[DBG] *** FIX ACQUIRED ***"));
    }
  }

  /* 5. Ask for cellular‑based location every 5 s until fix */
  if (!hasFix && millis() - lastLocRq > 5000) {
    sendAT("AT+LOCATION=2");
    lastLocRq = millis();
  }

  /* 6. Pass user‑typed commands straight to the modem */
  while (Serial.available())
    Serial1.write(Serial.read());
}

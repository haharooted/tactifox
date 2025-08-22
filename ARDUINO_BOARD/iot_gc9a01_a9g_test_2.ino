/***************************************************************************
 *  MKR FOX 1200  +  A9G  +  GC9A01 ROUND TFT
 *  Rich GPS dashboard  –  18 Apr 2025
 *
 *  Serial  (USB)   : debug console 115 200 8N1
 *  Serial1 (13/14) : A9G UART      115 200 8N1
 *  PWRKEY  (D7)    : LOW ≥1 s pulse to power the modem
 *  LED_BUILTIN     : blinks while searching, solid on fix
 *
 *  GC9A01 wiring:
 *    CS  → D5   •  DC  → D6   •  RST → D4
 *    MOSI→ D8   •  SCK → D9   •  VCC → 3 V3  •  GND → GND
 ***************************************************************************/

// Project Snapshot — “Round Dashboard GPS” (MKR FOX 1200 + A9G + GC9A01)
// Hardware stack

// Board / part	Purpose	Key notes
// Arduino MKR FOX 1200	32‑bit SAMD21 MCU & Sigfox radio	3 V‑only I/O; hardware‑SPI on pins D8 (MOSI), D9 (SCK), D10 (MISO)
// A9G module	GPS, GLONASS, GSM/GPRS	Needs its own 5 V/USB or Li‑ion (peaks ≈ 400 mA). UART @ 115 200 baud.
// GC9A01 1.28″ round TFT (240 × 240)	Colour dashboard display	3 V logic/power, SPI up to ~20 MHz.
// Jumper wires / common ground	—	GND of A9G, TFT and MKR must be tied together.
// Pin map (as coded)

// Function	MKR FOX 1200 pin	Notes
// TFT CS	D5	
// TFT DC	D6	
// TFT RST	D4	
// TFT MOSI	D8 (MOSI)	
// TFT SCK	D9 (SCK)	
// TFT VCC	3 V3	
// TFT GND	GND	
// A9G TXD → MKR	D13 (RX1)	
// A9G RXD ← MKR	D14 (TX1)	
// A9G PWR‑KEY	D7	1 s LOW pulse to power‑on
// LED_BUILTIN	D6	Status blink/solid
// Library stack

// Library	Role
// TinyGPSPlus	Parses NMEA: satellites‑used, lat/lon/alt, speed, time, etc.
// Adafruit GC9A01A	Low‑level SPI driver for the round TFT
// Adafruit GFX + Adafruit BusIO	Graphics primitives + SPI helpers
// All installed from Sketch → Manage Libraries.

// Serial/baud matrix

// Port	Connected to	Baud	Purpose
// Serial (USB)	PC console	115 200	Human‑readable debug: AT echoes, NMEA feed, [DBG] lines
// Serial1	A9G UART	115 200	Modem AT commands & GPS NMEA stream
// What the sketch does (high‑level)
// Boot:

// Pulses PWR‑KEY to wake the A9G

// Sends AT, disables echo (ATE0), turns GNSS on (AT+GPS=1) and streams 1 Hz NMEA (AT+GPSRD=1).

// Debug pipe:

// Every byte from the modem is echoed to the PC console for easy sniffing.

// Helper sendAT() prints >>> AT+... and waits for OK/ERROR with a timeout banner.

// GPS parsing:

// TinyGPSPlus ingests the stream:

// gps.satellites.value() → satellites used

// gps.location.lat()/lng() → double‑precision coordinates

// gps.altitude.meters(), gps.speed.kmph(), gps.time.*

// A lightweight manual parser grabs the sats‑in‑view field from $GxGSV lines for extra insight.

// Status LED:

// Blinks (300 ms) while no fix; goes solid when first fix obtained.

// TFT dashboard update (1 Hz):

// cpp
// Copy
// Edit
// Sat: 7 / 10          // used / in‑view
// Age: 3s              // ms since last valid fix
// 12:34:56 UTC         // GPS time
// Lat: 55.6935         // 4‑dp
// Lon: 12.5083
// Alt:  31 m           // if valid
// Spd:   0.0 km/h      // if valid
// Yellow “Searching…” until fix.

// Red “No GPS data” if NMEA silent > 10 s.

// White text drawn via Adafruit GFX; entire centre of the circle is cleared and redrawn each second.

// Console passthrough:

// Anything typed in the Serial Monitor is forwarded to the A9G, so you can issue manual AT commands on the fly.

// Things to keep in mind
// 3 V only – All MKR pins are 3.3‑V tolerant; never feed 5 V logic.

// Power budget – TFT back‑light ≈ 80 mA, A9G RF burst ≈ 0.4 A (use a beefy USB supply or Li‑ion on the modem).

// First fix time – Cold‑start outdoors may take 30–60 s; AT+GPSRST=1 forces a cold reboot if needed.

// Antenna orientation – Patch antenna metal faces the sky; keep away from aluminium surfaces.

// Library versions – Tested with TinyGPSPlus 1.0.3 and Adafruit GC9A01A 1.2.0 (April 2025).

// Paste this project description into your notes and you’ll have a ready reference for hardware wiring, software architecture, and “gotchas” the next time you pick it up. Happy hacking!



#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <TinyGPSPlus.h>

/* ---------- pin map ---------------------------------------------------- */
constexpr byte TFT_CS    = 5;
constexpr byte TFT_DC    = 6;
constexpr byte TFT_RST   = 4;
constexpr byte TFT_MOSI  = 8;
constexpr byte TFT_SCK   = 9;

constexpr byte A9G_PWRKEY = 7;
constexpr byte LED_PIN    = LED_BUILTIN;      // D6

/* ---------- objects ---------------------------------------------------- */
Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);
TinyGPSPlus gps;

/* ---------- modem helper ------------------------------------------------ */
constexpr uint32_t BAUD = 115200;
constexpr unsigned long AT_TIMEOUT = 1500;    // ms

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
      Serial.write(c);
      buf += c;
      if (buf.endsWith("OK\r\n"))    return true;
      if (buf.indexOf("ERROR") >= 0) return false;
    }
  }
  Serial.println(F("*** TIMEOUT ***"));
  return false;
}

void pulsePWRKEY()
{
  pinMode(A9G_PWRKEY, OUTPUT);
  digitalWrite(A9G_PWRKEY, LOW);
  delay(1100);                               // spec: ≥1 s
  digitalWrite(A9G_PWRKEY, HIGH);
  pinMode(A9G_PWRKEY, INPUT_PULLUP);
}

/* ---------- globals ---------------------------------------------------- */
bool modemOK         = false;
bool hasFix          = false;
byte satsUsed        = 0;
byte satsInView      = 0;

unsigned long lastFixMs   = 0;
unsigned long lastNMEAms  = 0;
unsigned long lastDispMs  = 0;
unsigned long lastBlinkMs = 0;

/* ---------- TFT helpers ------------------------------------------------ */
inline void centerTxt(const char *s, int y,
                      uint16_t col = 0xFFFF, uint8_t sz = 2)
{
  tft.setTextColor(col);
  tft.setTextSize(sz);
  int16_t  x1, y1;
  uint16_t w, h;
  tft.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  tft.setCursor((240 - w) / 2, y);
  tft.print(s);
}

String uintPad(uint8_t n) { return n < 10 ? "0" + String(n) : String(n); }

/* ---------- screen update --------------------------------------------- */
void drawDashboard()
{
  tft.fillCircle(120, 120, 110, 0x0000);   // blank centre

  char buf[40];

  /* 1. satellites line */
  snprintf(buf, sizeof(buf), "Sat: %u / %u", satsUsed, satsInView);
  centerTxt(buf, 40);

  /* 2. fix‑age or searching */
  if (hasFix) {
    snprintf(buf, sizeof(buf), "Age: %lus",
             (millis() - lastFixMs) / 1000);
    centerTxt(buf, 65);
  } else {
    centerTxt("Searching…", 65, 0xFFE0);             // yellow
  }

  /* 3. time (UTC) */
  if (gps.time.isValid()) {
    snprintf(buf, sizeof(buf), "%s:%s:%s UTC",
             uintPad(gps.time.hour()).c_str(),
             uintPad(gps.time.minute()).c_str(),
             uintPad(gps.time.second()).c_str());
    centerTxt(buf, 90);
  }

  /* 4. latitude / longitude */
  if (hasFix) {
    snprintf(buf, sizeof(buf), "Lat: %.4f", gps.location.lat());
    centerTxt(buf, 115);
    snprintf(buf, sizeof(buf), "Lon: %.4f", gps.location.lng());
    centerTxt(buf, 140);
  } else {
    centerTxt("Lat/Lon: —", 125, 0x7BEF);            // grey
  }

  /* 5. altitude + speed */
  if (gps.altitude.isValid()) {
    snprintf(buf, sizeof(buf), "Alt: %ld m", gps.altitude.meters());
    centerTxt(buf, 165);
  }
  if (gps.speed.isValid()) {
    snprintf(buf, sizeof(buf), "Spd: %.1f km/h", gps.speed.kmph());
    centerTxt(buf, 190);
  }

  /* 6. stale NMEA? */
  if (millis() - lastNMEAms > 10000) {
    centerTxt("No GPS data", 215, 0xF800);           // red
  }
}

/* ---------- setup ------------------------------------------------------ */
void setup()
{
  pinMode(LED_PIN, OUTPUT);  digitalWrite(LED_PIN, LOW);

  Serial.begin(BAUD);
  while (!Serial);

  Serial1.begin(BAUD);
  Serial.println(F("\n=== Powering A9G ==="));
  pulsePWRKEY();
  delay(3000);

  modemOK = sendAT("AT") && sendAT("ATE0");

  if (modemOK) {
    sendAT("AT+GPS=1");
    sendAT("AT+GPSRD=1");
  }

  tft.begin();
  tft.setRotation(0);
  tft.fillScreen(0x0000);

  if (!modemOK) centerTxt("Modem FAIL", 110, 0xF800, 3);
}

/* ---------- NMEA helper: satellites in view --------------------------- */
void parseGSVline(const String &nmea)
{
  // ex: $GPGSV,3,1,10,02,37,270,34,07,06,193,31...
  int p1 = nmea.indexOf(',');               // after $GPGSV
  int p2 = nmea.indexOf(',', p1 + 1);       // msg number
  int p3 = nmea.indexOf(',', p2 + 1);       // total msgs
  if (p3 > p2) {
    satsInView =
      nmea.substring(p3 + 1, nmea.indexOf(',', p3 + 1)).toInt();
  }
}

/* ---------- loop ------------------------------------------------------- */
void loop()
{
  /* 1. feed TinyGPS++ and GSV counter */
  static String nmeaLine;
  while (Serial1.available()) {
    char c = Serial1.read();
    Serial.write(c);
    gps.encode(c);
    lastNMEAms = millis();

    if (c == '\n') {
      if (nmeaLine.startsWith("$GPGSV") ||
          nmeaLine.startsWith("$GNGSV"))
        parseGSVline(nmeaLine);
      nmeaLine = "";
    } else if (c != '\r') {
      nmeaLine += c;
    }
  }

  /* 2. capture TinyGPS++ updates */
  if (gps.satellites.isUpdated()) satsUsed = gps.satellites.value();

  if (gps.location.isUpdated() && gps.location.isValid()) {
    hasFix   = true;
    lastFixMs = millis();
    digitalWrite(LED_PIN, HIGH);             // solid LED
  }

  /* blink LED while searching */
  if (!hasFix && millis() - lastBlinkMs > 300) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    lastBlinkMs = millis();
  }

  /* 3. redraw dashboard once/sec */
  if (millis() - lastDispMs > 1000) {
    lastDispMs = millis();
    if (modemOK) drawDashboard();
  }

  /* 4. console passthrough for manual AT cmds */
  while (Serial.available()) Serial1.write(Serial.read());
}

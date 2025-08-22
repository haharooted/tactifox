/***************************************************************************
 *  MKR FOX 1200  +  A9G  +  GC9A01 ROUND TFT
 *  Rich GPS dashboard  +  JSON telemetry  +  HTTP uplink – 19 Apr 2025
 *
 *  ▸ Replace the three USER SETTINGS below with your own data
 *  ▸ Drop into the Arduino IDE, select **Arduino MKR FOX 1200**, upload
 *  ▸ The sketch still prints the JSON frames to USB *and* now fires one
 *    HTTP GET every second (while a GPS fix is valid) to your VPS.
 ***************************************************************************/

#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <TinyGPSPlus.h>
#include <ArduinoJson.h>

/* ---------- USER SETTINGS -------------------------------------------- */
const char  APN[]     = "internet";   // cellular APN (ask your SIM provider)
const char  SIM_PIN[] = "0874";            // "" if the SIM has no PIN
const char  SERVER[]  = "37.27.242.66";   // IP or DNS of your VPS
const char  PATH[]    = "/tactifoxlistener";
/* --------------------------------------------------------------------- */

/* ---------- pin map --------------------------------------------------- */
constexpr byte TFT_CS    = 5;
constexpr byte TFT_DC    = 6;
constexpr byte TFT_RST   = 4;
constexpr byte TFT_MOSI  = 8;
constexpr byte TFT_SCK   = 9;

constexpr byte A9G_PWRKEY = 7;
constexpr byte LED_PIN    = LED_BUILTIN;      // D6

/* ---------- objects --------------------------------------------------- */
Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);
TinyGPSPlus gps;

/* ---------- modem helper --------------------------------------------- */
constexpr uint32_t BAUD       = 115200;
constexpr unsigned long AT_TIMEOUT = 1500;    // ms

bool sendAT(const String &cmd, unsigned long timeout = AT_TIMEOUT)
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

/* ---------- globals --------------------------------------------------- */
bool modemOK         = false;
bool gprsOK          = false;
bool hasFix          = false;
byte satsUsed        = 0;
byte satsInView      = 0;
int  lastRSSI        = -1;                   // dBm

unsigned long lastFixMs   = 0;
unsigned long lastNMEAms  = 0;
unsigned long lastDispMs  = 0;
unsigned long lastBlinkMs = 0;

/* telemetry timing */
constexpr uint16_t FRAME_PERIOD_MS = 1000;   // 1 Hz JSON snapshot
unsigned long      lastFrameMs     = 0;

/* ---------- TFT helpers ---------------------------------------------- */
inline void centerTxt(const char *s, int y,
                      uint16_t col = 0xFFFF, uint8_t sz = 2)
{
  tft.setTextColor(col);
  tft.setTextSize(sz);
  int16_t  x1, y1; uint16_t w, h;
  tft.getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  tft.setCursor((240 - w) / 2, y); tft.print(s);
}

String uintPad(uint8_t n) { return n < 10 ? "0" + String(n) : String(n); }

/* ---------- screen update -------------------------------------------- */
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
  } else centerTxt("Searching…", 65, 0xFFE0);   // yellow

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
  } else centerTxt("Lat/Lon: —", 125, 0x7BEF); // grey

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
  if (millis() - lastNMEAms > 10000) centerTxt("No GPS data", 215, 0xF800); // red
}

/* ---------- SAMD21 core temperature (for fun) ------------------------ */
/* returns °C ×10 */
int16_t readCoreTempCx10()
{
  const float adcToTemp = 1.0 / 2.5;  const int offsetRaw = 855;
  analogReference(AR_INTERNAL1V0);
  ADC->INPUTCTRL.bit.MUXPOS = ADC_INPUTCTRL_MUXPOS_TEMP_Val;
  ADC->CTRLA.bit.ENABLE = 0; while (ADC->STATUS.bit.SYNCBUSY);
  ADC->CTRLA.bit.ENABLE = 1; while (ADC->STATUS.bit.SYNCBUSY);
  ADC->SWTRIG.bit.START = 1;
  while (ADC->STATUS.bit.SYNCBUSY || ADC->INTFLAG.bit.RESRDY == 0);
  uint16_t raw = ADC->RESULT.reg;
  return int16_t((raw - offsetRaw) * adcToTemp * 10);
}

/* ---------- JSON telemetry frame (still printed to USB) -------------- */
void sendFrame()
{
  StaticJsonDocument<256> doc;
  doc["ts"]   = millis();
  doc["sats"] = satsUsed;
  doc["siv"]  = satsInView;
  doc["temp"] = readCoreTempCx10() / 10.0;
  if (gps.location.isValid()) {
    doc["lat"] = gps.location.lat();
    doc["lon"] = gps.location.lng();
  }
  if (gps.altitude.isValid()) doc["alt"] = gps.altitude.meters();
  if (gps.speed.isValid())    doc["spd"] = gps.speed.kmph();

  serializeJson(doc, Serial); Serial.println();
}

/* ---------- NEW: GPRS bring‑up & helpers ----------------------------- */
bool gprsBegin()
{
  if (*SIM_PIN && !sendAT(String("AT+CPIN=\"") + SIM_PIN + "\"")) return false;
  if (!sendAT("AT+CREG?"))                              return false;  // network reg.
  if (!sendAT("AT+CGATT=1"))                            return false;  // attach
  sendAT(String("AT+CGDCONT=1,\"IP\",\"") + APN + "\"");             // PDP context
  return sendAT("AT+CGACT=1,1");                                      // activate
}

int queryRSSIdBm()                                // −113…−51 dBm
{
  Serial1.println("AT+CSQ");
  unsigned long t0 = millis(); String buf;
  while (millis() - t0 < 500) {
    if (Serial1.available()) {
      char c = Serial1.read(); buf += c;
      if (buf.endsWith("\r\n")) break;
    }
  }
  int rssiRaw = buf.substring(buf.indexOf(":") + 1).toInt();
  if (rssiRaw == 99) return -1;
  return -113 + 2 * rssiRaw;
}

void httpGET(const String &query)
{
  String url = "http://" + String(SERVER) + PATH + "?" + query;
  sendAT("AT+HTTPTERM");                 // clean up previous
  if (!sendAT("AT+HTTPINIT")) return;
  sendAT("AT+HTTPPARA=\"CID\",1");
  sendAT("AT+HTTPPARA=\"URL\",\"" + url + "\"");
  sendAT("AT+HTTPACTION=0");             // 0 = GET
  delay(2000);                           // ignore body
  sendAT("AT+HTTPTERM");
}

/* ---------- setup ----------------------------------------------------- */
void setup()
{
  pinMode(LED_PIN, OUTPUT); digitalWrite(LED_PIN, LOW);
  Serial.begin(BAUD); while (!Serial);
  Serial1.begin(BAUD);

  Serial.println(F("\n=== Powering A9G ==="));
  pulsePWRKEY(); delay(3000);

  modemOK = sendAT("AT") && sendAT("ATE0");
  if (modemOK) {
    gprsOK = gprsBegin();
    sendAT("AT+GPS=1");
    sendAT("AT+GPSRD=1");
  }

  tft.begin(); tft.setRotation(0); tft.fillScreen(0x0000);
  if (!modemOK) centerTxt("Modem FAIL", 110, 0xF800, 3);
}

/* ---------- NMEA helper: satellites in view -------------------------- */
void parseGSVline(const String &nmea)
{
  int p1 = nmea.indexOf(','); int p2 = nmea.indexOf(',', p1 + 1);
  int p3 = nmea.indexOf(',', p2 + 1);
  if (p3 > p2)
    satsInView = nmea.substring(p3 + 1, nmea.indexOf(',', p3 + 1)).toInt();
}

/* ---------- loop ------------------------------------------------------ */
void loop()
{
  /* 1. feed TinyGPS++ and GSV counter */
  static String nmeaLine;
  while (Serial1.available()) {
    char c = Serial1.read();
    Serial.write(c);
    gps.encode(c); lastNMEAms = millis();

    if (c == '\n') {
      if (nmeaLine.startsWith("$GPGSV") || nmeaLine.startsWith("$GNGSV"))
        parseGSVline(nmeaLine);
      nmeaLine = "";
    } else if (c != '\r') nmeaLine += c;
  }

  /* 2. capture new GPS data */
  if (gps.satellites.isUpdated()) satsUsed = gps.satellites.value();
  if (gps.location.isUpdated() && gps.location.isValid()) {
    hasFix = true; lastFixMs = millis(); digitalWrite(LED_PIN, HIGH);
  }

  /* blink LED while searching */
  if (!hasFix && millis() - lastBlinkMs > 300) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN)); lastBlinkMs = millis();
  }

  /* 3. redraw dashboard each second */
  if (millis() - lastDispMs > 1000) { lastDispMs = millis(); drawDashboard(); }

  /* 4. emit JSON frame + HTTP uplink each second */
  if (millis() - lastFrameMs >= FRAME_PERIOD_MS) {
    lastFrameMs = millis();
    sendFrame();                              // still write to USB

    if (gprsOK && hasFix) {                   // push only with a fix
      lastRSSI = queryRSSIdBm();
      String q = String("id=gps-brick-1")
               + "&lat="  + String(gps.location.lat() , 6)
               + "&lon="  + String(gps.location.lng() , 6)
               + "&alt="  + String(gps.altitude.meters())
               + "&spd="  + String(gps.speed.kmph()  , 1)
               + "&siv="  + String(satsInView)
               + "&sats=" + String(satsUsed)
               + "&rssi=" + String(lastRSSI);
      httpGET(q);
    }
  }

  /* 5. console passthrough for manual AT cmds */
  while (Serial.available()) Serial1.write(Serial.read());
}

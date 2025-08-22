/********************************************************************
 *  MKR FOX 1200  +  Ai‑Thinker A9G  →  MQTT 15 s + Sigfox 700 s
 *  2025‑04‑22   (clean serial, robust MQTT connect)
 ********************************************************************/
#include <SigFox.h>
#include <TinyGPSPlus.h>
#include <ArduinoJson.h>

/* ---------- USER SETTINGS -------------------------------------- */
const char  APN[]        = "internet";
const char  SIM_PIN[]    = "0874";
const char  BROKER_IP[]  = "37.27.242.66";
const uint16_t MQTT_PORT = 1883;
const char  MQTT_USER[]  = "gps-user";
const char  MQTT_PASS[]  = "BigBonusRepublicServant19";
const char  CLIENTID[]   = "gpsbrick1";      // keep ≤ 23 chars for A9G firmware

constexpr uint32_t MQTT_INTERVAL    = 15000UL;   // 15 s
constexpr uint32_t SIGFOX_INTERVAL  = 600000UL;  // 700 s

/* ---------- FLAGS ------------------------------------------------
 * Set to true when you want to watch every AT request/reply.
 * All high‑speed NMEA is *never* echoed, only AT replies.
 */
#define DEBUG_AT   true
#define DEBUG_STAT true        // satellite line once per second
/* ---------------------------------------------------------------- */

/* ---------- HARDWARE PINS -------------------------------------- */
constexpr byte      PWRKEY      = 7;           // LOW ≥1.2 s boots A9G
constexpr uint32_t  MODEM_BAUD  = 115200;

/* ---------- OBJECTS / GLOBALS ---------------------------------- */
TinyGPSPlus gps;
uint8_t   satsInView   = 0;
bool      gotFix       = false;
bool      mqttOK       = false;
uint32_t  lastSatPrint = 0;
uint32_t  lastMQTT     = 0;
uint32_t  lastSigfox   = 0;

/* === LOW‑LEVEL AT & A9G HELPERS =============================== */
bool sendAT(const char *cmd,
            const char *expect = "OK",
            unsigned long timeout = 3000,
            bool verbose = DEBUG_AT)
{
  /* purge any leftover chars */
  while (Serial1.available()) Serial1.read();

  if (verbose) { Serial.print(F(">> ")); Serial.println(cmd); }
  Serial1.println(cmd);

  String line;
  unsigned long t0 = millis();
  while (millis() - t0 < timeout) {
    while (Serial1.available()) {
      char c = Serial1.read();
      gps.encode(c);                       // feed TinyGPS++ continuously

      if (c == '\r') continue;             // skip CR
      if (c == '\n') {                     // end of line
        if (line.length() && verbose) {
          Serial.print(F("<< ")); Serial.println(line);
        }
        if (line.indexOf(expect) != -1) return true;
        if (line.startsWith("ERROR") || line.startsWith("+CME ERROR"))
          return false;
        line = "";
      } else {
        line += c;
      }
    }
  }
  if (verbose) Serial.println(F("<< TIMEOUT"));
  return false;
}
bool sendAT(const String &s,
            const char *e = "OK",
            unsigned long t = 3000,
            bool v = DEBUG_AT)
{ return sendAT(s.c_str(), e, t, v); }

/* PWRKEY pulse */
void pulsePWRKEY()
{
  pinMode(PWRKEY, OUTPUT);
  digitalWrite(PWRKEY, LOW);
  delay(1200);
  digitalWrite(PWRKEY, HIGH);
  pinMode(PWRKEY, INPUT_PULLUP);
}

/* Parse $GPGSV to count satellites‑in‑view */
void parseGSV(const String &nmea)
{
  int p = 0;
  for (int i = 0; i < 3; ++i) p = nmea.indexOf(',', p + 1);
  satsInView = nmea.substring(p + 1, nmea.indexOf(',', p + 1)).toInt();
}

/* Attach, PDP, GPS stream */
bool initModem()
{
  if (!sendAT("AT")) return false;
  sendAT("ATE0");                                   // echo off
  sendAT(String("AT+CPIN=\"") + SIM_PIN + '"');

  Serial.print(F("Waiting for network"));
  uint32_t t0 = millis();
  while (millis() - t0 < 60000) {
    if (sendAT("AT+CREG?", "+CREG: 1,1", 2000, false) ||
        sendAT("AT+CREG?", "+CREG: 0,1", 2000, false)) {
      Serial.println(F(" OK"));
      break;
    }
    Serial.print('.');
  }
  if (millis() - t0 >= 60000) { Serial.println(F("\n! No network")); return false; }

  sendAT("AT+CGATT=1");
  sendAT(String("AT+CGDCONT=1,\"IP\",\"") + APN + '"');
  for (int i = 0; i < 3; ++i) {
    if (sendAT("AT+CGACT=1,1", "OK", 8000)) break;
    Serial.println(F("CGACT retry…"));
  }

  sendAT("AT+GPS=1");
  sendAT("AT+GPSRD=1");                             // start NMEA stream
  return true;
}

/* ---------------- MQTT HELPERS -------------------------------- */
bool ensureNetwork()
{
  /* make sure we're still attached & context active */
  if (!sendAT("AT+CGATT?", "+CGATT: 1", 2000))
      if (!sendAT("AT+CGATT=1", "OK", 8000)) return false;

  if (!sendAT("AT+CGACT?", "+CGACT: 1,1", 2000))
      if (!sendAT("AT+CGACT=1,1", "OK", 8000)) return false;

  return true;
}

bool mqttConnect()
{
  if (!ensureNetwork()) return false;

  sendAT("AT+MQTTDISCONN", "OK", 3000, false);   // clear stale session

  String cmd = String("AT+MQTTCONN=\"") + BROKER_IP + "\"," + MQTT_PORT +
               ",\"" + CLIENTID + "\",60,0,\"" + MQTT_USER + "\",\"" +
               MQTT_PASS + '"';

  return sendAT(cmd, "OK", 10000);
}

int getRSSI()
{
  if (!sendAT("AT+CSQ", "+CSQ:", 2000, false)) return -1;
  String r;
  unsigned long t0 = millis();
  while (millis() - t0 < 300) { if (Serial1.available()) r += char(Serial1.read()); }
  int i = r.indexOf("+CSQ:");
  if (i == -1) return -1;
  int j = r.indexOf(',', i);
  return r.substring(i + 6, j).toInt();
}

bool mqttPublish()
{
  StaticJsonDocument<192> doc;
  doc["clientid"] = CLIENTID;
  doc["lat"]      = gps.location.lat();
  doc["lon"]      = gps.location.lng();
  doc["alt"]      = gps.altitude.isValid() ? gps.altitude.meters() : 0;
  doc["spd"]      = gps.speed.isValid()    ? gps.speed.kmph()      : 0;
  doc["siv"]      = satsInView;
  doc["used"]     = gps.satellites.value();
  doc["ts"]       = millis() / 1000;
  doc["ss"]       = getRSSI();

  String payload;
  serializeJson(doc, payload);
  payload.replace("\"", "\\\"");

  String cmd = String("AT+MQTTPUB=\"gps/") + CLIENTID + "\",\"" +
               payload + "\",0,0,0";
  return sendAT(cmd, "OK", 5000);
}

/* ========== SETUP ============================================= */
void setup()
{
  Serial.begin(115200);
  while (!Serial && millis() < 4000);
  Serial1.begin(MODEM_BAUD);

  Serial.println(F("\n=== MQTT + Sigfox tracker ==="));
  pulsePWRKEY();
  if (!initModem()) {
    Serial.println(F("Modem init FAILED – halt"));
    while (true) delay(1000);
  }

  /* one‑time Sigfox PA calibration */
  if (!SigFox.begin()) {
    Serial.println(F("Sigfox init FAILED – halt"));
    while (true) delay(1000);
  }
  SigFox.end();                               // sleep until first uplink

  lastMQTT   = millis();                      // start timers
  lastSigfox = millis();
}

/* ========== MAIN LOOP ========================================= */
void loop()
{
  /* 1. Feed TinyGPS++ constantly ------------------------------- */
  static String nmeaLine;
  while (Serial1.available()) {
    char c = Serial1.read();
    gps.encode(c);

    if (c == '\n') {
      if (nmeaLine.startsWith("$GPGSV")) parseGSV(nmeaLine);
      nmeaLine = "";
    } else if (c != '\r') nmeaLine += c;
  }

  /* 2. Optional 1 Hz satellite print --------------------------- */
  if (DEBUG_STAT && millis() - lastSatPrint >= 1000) {
    lastSatPrint = millis();
    Serial.print("\rSIV=");  Serial.print(satsInView);
    Serial.print("\n USED=");  Serial.print(gps.satellites.value());
    Serial.print(gps.location.isValid() ? " (FIX)   " : " (no fix)   ");
  }

  /* 3. Wait for a fix before comms ----------------------------- */
  if (!gps.location.isValid() || gps.satellites.value() == 0) return;
  if (!gotFix) { gotFix = true; Serial.println(F("\nGPS FIX acquired")); }

  /* 4. MQTT every 15 s ---------------------------------------- */
  if (millis() - lastMQTT >= MQTT_INTERVAL) {
    lastMQTT = millis();

    if (!mqttOK) {
      Serial.println(F("Connecting MQTT…"));
      mqttOK = mqttConnect();
      if (!mqttOK) {
        Serial.println(F("MQTT connect failed"));
        return;
      }
      Serial.println(F("MQTT CONNECT OK"));
    }

    if (mqttPublish()) {
      if (DEBUG_STAT)
      {
        Serial.print(F("\nMQTT OK lat="));
        Serial.print(gps.location.lat(), 6);
        Serial.print(F(" lon="));
        Serial.print(gps.location.lng(), 6);
        Serial.print(F(" RSSI="));
        Serial.println(getRSSI());
      }
    } else {
      Serial.println(F("\nMQTT publish failed – reconnect next time"));
      mqttOK = false;
    }
  }

  /* 5. Sigfox every 700 s ------------------------------------- */
  if (millis() - lastSigfox >= SIGFOX_INTERVAL) {
    lastSigfox = millis();

    /* pack 9‑byte payload */
    int32_t latRaw = (int32_t)(gps.location.lat() * 10000);
    int32_t lonRaw = (int32_t)(gps.location.lng() * 10000);
    uint16_t altRaw = (uint16_t)gps.altitude.meters();
    uint8_t  spdRaw = (uint8_t)gps.speed.kmph();
    uint8_t payload[9] = {
      (latRaw >> 16) & 0xFF, (latRaw >> 8) & 0xFF,  latRaw & 0xFF,
      (lonRaw >> 16) & 0xFF, (lonRaw >> 8) & 0xFF,  lonRaw & 0xFF,
      (altRaw >> 8) & 0xFF,  altRaw & 0xFF,
      spdRaw
    };

    Serial.println(F("\n=== Sigfox uplink ==="));
    SigFox.begin();
    SigFox.beginPacket();
    SigFox.write(payload, sizeof(payload));
    int rc = SigFox.endPacket();
    SigFox.end();
    Serial.print(F("Sigfox RC=")); Serial.println(rc);
  }
}

/********************************************************************
 *  MKR FOX 1200  +  Ai‑Thinker A9G  →  MQTT GPS telemetry
 *  ‑ Works with *old* A9G firmware (no AT+LOCATION=2)
 *  ‑ Publishes once every 5 s after GPS fix:
 *    {"clientid","lat","lon","alt","spd","siv","used","ts","ss"}
 ********************************************************************/
#include <TinyGPSPlus.h>
#include <ArduinoJson.h>

/* ---------------- USER SETTINGS -------------------------------- */
const char  APN[]        = "internet";
const char  SIM_PIN[]    = "0874";
const char  BROKER_IP[]  = "37.27.242.66";
const uint16_t MQTT_PORT = 1883;
const char  MQTT_USER[]  = "gps-user";
const char  MQTT_PASS[]  = "BigBonusRepublicServant19";
const char  CLIENTID[]   = "gpsbrick1";
const char  TOPIC[]      = "gps/gpsbrick1";

/* ---------------- HARDWARE PINS -------------------------------- */
constexpr byte      PWRKEY      = 7;        // active‑LOW 1.2 s
constexpr uint32_t  MODEM_BAUD  = 115200;

/* ---------------- OBJECTS / GLOBALS ---------------------------- */
TinyGPSPlus gps;
uint8_t   satsInView   = 0;                 // from $GPGSV
bool      gotFix       = false;
bool      mqttOK       = false;
uint32_t  lastSatPrint = 0;
uint32_t  lastPublish  = 0;

/* ========== LOW‑LEVEL AT HELPER ================================= */
bool sendAT(const char *cmd,
            const char *expect = "OK",
            unsigned long timeout = 3000,
            bool verbose = true)
{
  /* flush input so we start clean */
  while (Serial1.available()) Serial1.read();

  if (verbose) { Serial.print(F(">> ")); Serial.println(cmd); }
  Serial1.println(cmd);

  String line;
  unsigned long t0 = millis();
  while (millis() - t0 < timeout) {
    while (Serial1.available()) {
      char c = Serial1.read();

      /* feed every char to TinyGPS++ so it keeps decoding in background */
      gps.encode(c);

      if (c == '\r') continue;
      if (c == '\n') {
        if (line.length() && verbose) { Serial.print(F("<< ")); Serial.println(line); }

        if (line.indexOf(expect) != -1) return true;
        if (line.startsWith("ERROR"))   return false;
        line = "";
      } else {
        line += c;
      }
    }
  }
  if (verbose) Serial.println(F("<< TIMEOUT"));
  return false;
}

/* overload so we can pass Arduino String objects straight in */
bool sendAT(const String &s,
            const char *expect = "OK",
            unsigned long t = 3000,
            bool v = true)
{ return sendAT(s.c_str(), expect, t, v); }

/* ========== PWRKEY PULSE ======================================= */
void pulsePWRKEY()
{
  pinMode(PWRKEY, OUTPUT);
  digitalWrite(PWRKEY, LOW);
  delay(1200);                      // spec: ≥1 s
  digitalWrite(PWRKEY, HIGH);
  pinMode(PWRKEY, INPUT_PULLUP);
}

/* ========== PARSE $GPGSV to get SIV ============================ */
void parseGSV(const String &nmea)
{
  // $GPGSV,totalMsgs,msg#,SIV,...
  int p = 0;
  for (int i = 0; i < 3; ++i) p = nmea.indexOf(',', p + 1);
  satsInView = nmea.substring(p + 1, nmea.indexOf(',', p + 1)).toInt();
}

/* ========== NETWORK + GPS INITIALISATION ====================== */
bool initModem()
{
  if (!sendAT("AT")) return false;
  sendAT("ATE0");                                   // echo off
  sendAT(String("AT+CPIN=\"") + SIM_PIN + '"');

  /* wait up to 60 s for network */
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

/* ========== MQTT HELPERS ====================================== */
bool mqttConnect()
{
  String cmd = String("AT+MQTTCONN=\"") + BROKER_IP + "\"," + MQTT_PORT +
               ",\"" + CLIENTID + "\",120,0,\"" + MQTT_USER +
               "\",\"" + MQTT_PASS + '"';
  return sendAT(cmd, "OK", 10000);
}

int getRSSI()
{
  if (!sendAT("AT+CSQ", "+CSQ:", 2000, false)) return -1;
  String r;
  unsigned long t0 = millis();
  while (millis() - t0 < 500) { if (Serial1.available()) r += char(Serial1.read()); }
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
  payload.replace("\"", "\\\"");              // escape for AT string

  String cmd = String("AT+MQTTPUB=\"") + TOPIC + "\",\"" +
               payload + "\",0,0,0";
  return sendAT(cmd, "OK", 5000);
}

/* ========== ARDUINO SETUP ===================================== */
void setup()
{
  Serial.begin(115200);
  while (!Serial && millis() < 4000);
  Serial1.begin(MODEM_BAUD);

  Serial.println(F("\n=== A9G → MQTT tracker (NMEA) ==="));
  pulsePWRKEY();
  if (!initModem()) {
    Serial.println(F("Modem init FAILED – halt"));
    while (true) delay(1000);
  }
}

/* ========== MAIN LOOP ========================================= */
void loop()
{
  /* 1. Continuously feed TinyGPS++ and sniff GSV lines */
  static String nmeaLine;
  while (Serial1.available()) {
    char c = Serial1.read();
    gps.encode(c);

    if (c == '\n') {
      if (nmeaLine.startsWith("$GPGSV"))
        parseGSV(nmeaLine);
      nmeaLine = "";
    } else if (c != '\r') {
      nmeaLine += c;
    }
  }

  /* 2. Print SIV/USED once per second */
  if (millis() - lastSatPrint >= 1000) {
    lastSatPrint = millis();
    Serial.print("\rSIV: \n");  Serial.print(satsInView);
    Serial.print("  USED: \n"); Serial.print(gps.satellites.value());
    Serial.print(gps.location.isValid() ? "  (FIX)   " : "  (no fix) \n");
  }

  /* 3. Wait for a real fix before touching MQTT */
  if (!gps.location.isValid() || gps.satellites.value() == 0) return;
  if (!gotFix) { gotFix = true; Serial.println(F("\nGPS FIX acquired")); }

  /* 4. Connect to MQTT once */
  if (!mqttOK) {
    Serial.println(F("Connecting MQTT…"));
    mqttOK = mqttConnect();
    if (!mqttOK) {
      Serial.println(F("MQTT connect failed – will retry"));
      delay(5000);
      return;
    }
    Serial.println(F("MQTT CONNECT OK"));
  }

  /* 5. Publish every 5 s */
  if (millis() - lastPublish < 5000) return;
  lastPublish = millis();

  if (mqttPublish()) {
    Serial.print(F("\nPublished lat="));
    Serial.print(gps.location.lat(), 6);
    Serial.print(F(" lon="));
    Serial.print(gps.location.lng(), 6);
    Serial.print(F(" RSSI="));
    Serial.println(getRSSI());
  } else {
    Serial.println(F("\nPublish failed – forcing MQTT reconnect"));
    mqttOK = false;
  }
}

#include <Arduino.h>

/* ---------- USER CONFIG ------------------------------------------------ */
const char  APN[]         = "internet";
const char  SIM_PIN[]     = "0874";
const char  BROKER_IP[]   = "37.27.242.66";
const uint16_t MQTT_PORT  = 1883;            // use 80 if your broker listens there
const char  MQTT_USER[]   = "gps-user";
const char  MQTT_PASS[]   = "BigBonusRepublicServant19";
const char  TOPIC[]       = "test/a9gHello";
const char  CLIENT_ID[]   = "a9g001";
/* ---------------------------------------------------------------------- */

constexpr byte  A9G_PWRKEY = 7;              // Arduino pin → A9G “PWR”
constexpr uint32_t BAUD    = 115200;

/* ---------- utility: escape double‑quotes ----------------------------- */
String escQuotes(const String &in)
{
  String out;
  for (size_t i = 0; i < in.length(); i++) {
    if (in[i] == '\"') out += '\\';   // prepend back‑slash
    out += in[i];
  }
  return out;
}

/* ---------- generic helpers ------------------------------------------- */
bool sendAT(const String &cmd, unsigned long tout = 3000)
{
  Serial.print(">>> "); Serial.println(cmd);
  Serial1.println(cmd);

  String buf; bool skipNMEA = false;
  unsigned long t0 = millis();
  while (millis() - t0 < tout) {
    while (Serial1.available()) {
      char c = Serial1.read();
      Serial.write(c);                         // echo to USB

      /* ignore whole NMEA sentence */
      if (c == '$') { skipNMEA = true; continue; }
      if (skipNMEA) { if (c == '\n') skipNMEA = false; continue; }

      buf += c;

      if (buf.endsWith("OK\r\n"))                       return true;
      if (buf.indexOf("+MQTTCONNECT") >= 0)             return true;
      if (buf.indexOf("+MQTTPUBLISH") >= 0)             return true;

      if (buf.indexOf("ERROR") >= 0) {
        int e = -1;
        int p = buf.indexOf("+CME ERROR:");
        if (p >= 0) e = buf.substring(p + 11).toInt();
        Serial.print("*** ERROR "); Serial.println(e);
        return false;
      }
    }
  }
  Serial.println("*** TIMEOUT ***");
  return false;
}

/* hold PWRKEY low for ms milliseconds */
void pulsePWRKEY(uint16_t ms = 1200)
{
  pinMode(A9G_PWRKEY, OUTPUT);
  digitalWrite(A9G_PWRKEY, LOW);  delay(ms);
  digitalWrite(A9G_PWRKEY, HIGH); pinMode(A9G_PWRKEY, INPUT_PULLUP);
}

/* ---------- safe power‑up probe --------------------------------------- */
bool ensureModemOn()
{
  auto pingAT = [](unsigned tries) {
    for (unsigned i = 0; i < tries; i++) {
      Serial1.println("AT");
      unsigned long t0 = millis(); String buf;
      while (millis() - t0 < 300) if (Serial1.available()) buf += (char)Serial1.read();
      if (buf.endsWith("OK\r\n")) return true;
      delay(700);
    }
    return false;
  };

  Serial.println("— probing modem —");
  if (pingAT(2)) { Serial.println("modem already ON"); return true; }

  Serial.println("no reply → pulsing PWRKEY");
  pulsePWRKEY();                                 // toggle ON
  delay(5000);                                   // wait for RDY etc.

  if (pingAT(10)) return true;

  Serial.println("second pulse (just in case)");
  pulsePWRKEY();                                 // try once more
  delay(8000);
  return pingAT(10);
}

/* ---------- network helpers ------------------------------------------- */
bool gprsBegin()
{
  if (*SIM_PIN) {
    if (!sendAT(String("AT+CPIN=\"") + SIM_PIN + '\"', 8000)) return false;
  }

  sendAT("AT+CGACT=0,1");                               // deactivate PDP
  sendAT(String("AT+CGDCONT=1,\"IP\",\"") + APN + '"');
  sendAT("AT+CGACT=1,1");                               // activate

  if (!sendAT("AT+CREG?", 5000))  return false;         // registered?
  if (!sendAT("AT+CGATT=1"))      return false;         // attached
  return true;
}

/* ---------- MQTT helpers ---------------------------------------------- */
bool mqttConnect()
{
  String cmd =  String("AT+MQTTCONN=\"") + BROKER_IP + "\"," +
                MQTT_PORT + ",\"" + CLIENT_ID + "\",120,0,\"" +
                MQTT_USER + "\",\"" + MQTT_PASS + "\"";
  return sendAT(cmd, 15000);
}

bool mqttPublish(const String &payload)
{
  String cmd =  String("AT+MQTTPUB=\"") + TOPIC + "\",\"" +
                payload + "\",0,0,0";
  return sendAT(cmd, 5000);
}

void mqttDisconnect()
{
  sendAT("AT+MQTTDISCONN", 3000);
}

/* ---------- SETUP ----------------------------------------------------- */
void setup()
{
  Serial.begin(BAUD); while (!Serial);
  Serial1.begin(BAUD);

  if (!ensureModemOn()) {
    Serial.println("FATAL: no modem"); while (1);
  }
  sendAT("ATE0");
  sendAT("AT+CMEE=2");
  sendAT("AT+GPS=1");     // GPS on
  sendAT("AT+GPSRD=0");   // pause NMEA

  Serial.println("=== Bring up GPRS ===");
  if (!gprsBegin()) { Serial.println("GPRS FAIL"); while (1); }

  Serial.println("=== MQTT connect ===");
  if (!mqttConnect()) { Serial.println("MQTT CONNECT FAIL"); while (1); }

  Serial.println("=== Publish ===");
  /* ---------- Build & send JSON payload ------------------------------ */
  String raw      = "{\"msg\":\"Hello from A9G!\"}";   // JSON as you want it on the broker
  String payload  = escQuotes(raw);                    // escape quotes for AT command

  if (mqttPublish(payload)) Serial.println("Publish OK");
  else                      Serial.println("Publish FAILED");

  mqttDisconnect();
  sendAT("AT+GPSRD=1");   // resume 1 Hz NMEA

  Serial.println("Job done — modem left ON.");
}

/* ---------- LOOP ------------------------------------------------------ */
void loop() { /* nothing; one‑shot */ }

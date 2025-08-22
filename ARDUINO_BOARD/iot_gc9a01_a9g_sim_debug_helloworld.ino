/***************************************************************************
 *  MKR FOX 1200  +  Ai‑Thinker A9G        DEBUG TRACKER w/ SIM PIN
 *  ─ GPS + HTTP uplink, full serial echo ─ 20 Apr 2025
 ***************************************************************************/

#include <TinyGPSPlus.h>

/* ---------- USER CONSTANTS ------------------------------------------- */
const char  APN[]      = "internet";          // TDC Erhverv data APN
const char  SIM_PIN[]  = "0874";              // "" if the SIM has no PIN
const char  SERVER[]   = "37.27.242.66";      // IP or DNS of your VPS
const char  PATH[]     = "/tactifoxlistener";
const char  DEVICEID[] = "gps-brick-1";
/* --------------------------------------------------------------------- */

constexpr byte A9G_PWRKEY = 7;
constexpr uint32_t BAUD   = 115200;

TinyGPSPlus gps;

/* ---------- generic helpers ------------------------------------------ */
bool sendAT(const String &cmd, unsigned long tout = 3000)
{
  Serial.print(">>> "); Serial.println(cmd);
  Serial1.println(cmd);

  String buf; unsigned long t0 = millis();
  while (millis() - t0 < tout) {
    while (Serial1.available()) {
      char c = Serial1.read();
      Serial.write(c); buf += c;
      if (buf.indexOf("OK\r\n")    >= 0) return true;
      if (buf.indexOf("ERROR")     >= 0 ||
          buf.indexOf("+CME ERROR")>= 0) return false;
    }
  }
  Serial.println("*** TIMEOUT ***"); return false;
}

void pulsePWRKEY()
{
  pinMode(A9G_PWRKEY, OUTPUT);
  digitalWrite(A9G_PWRKEY, LOW);  delay(1200);
  digitalWrite(A9G_PWRKEY, HIGH); pinMode(A9G_PWRKEY, INPUT_PULLUP);
}

bool gprsBegin()
{
  if (*SIM_PIN) {                                 // unlock the SIM
    if (!sendAT(String("AT+CPIN=\"")+SIM_PIN+'\"', 5000)) return false;
  }

  if (!sendAT("AT+CREG?", 5000))  return false;   // registered?
  if (!sendAT("AT+CGATT=1"))      return false;   // attach
  sendAT(String("AT+CGDCONT=1,\"IP\",\"") + APN + '"');
  return sendAT("AT+CGACT=1,1");
}

int queryRSSIdBm()
{
  Serial1.println("AT+CSQ");
  unsigned long t0 = millis(); String buf;
  while (millis() - t0 < 500) if (Serial1.available()) buf += (char)Serial1.read();
  int r = buf.substring(buf.indexOf(":") + 1).toInt();
  return (r == 99) ? -1 : -113 + 2 * r;
}

/* ---------- one‑shot HTTP GET (firmware‑safe) ------------------------ */
void httpGET(const String &query)
{
  String url = "http://" + String(SERVER) + PATH + "?" + query;
  Serial.println(">> HTTP GET: " + url);

  // one‑liner present in every A9/A9G firmware
  sendAT("AT+HTTPGET=\"" + url + "\"", 15000);  // wait up to 15 s
}

/* ---------- satellite‑in‑view parser --------------------------------- */
byte satsInView = 0;
void parseGSV(const String &nmea)
{
  int c1 = nmea.indexOf(','); int c2 = nmea.indexOf(',', c1 + 1);
  int c3 = nmea.indexOf(',', c2 + 1);
  if (c3 > c2)
    satsInView = nmea.substring(c3 + 1, nmea.indexOf(',', c3 + 1)).toInt();
}

/* ---------- SETUP ---------------------------------------------------- */
void setup()
{
  Serial.begin(BAUD); while (!Serial);
  Serial1.begin(BAUD);

  Serial.println("\n=== Powering A9G ===");
  pulsePWRKEY(); delay(3000);

  if (!sendAT("AT") || !sendAT("ATE0")) {
    Serial.println("FATAL: no modem"); while (1);
  }

  Serial.println("=== Enable GPS ===");
  sendAT("AT+GPS=1"); sendAT("AT+GPSRD=1");

  Serial.println("=== Bring up GPRS ===");
  if (gprsBegin()) Serial.println("GPRS OK");
  else             Serial.println("GPRS FAIL (check PIN/APN)");
}

/* ---------- LOOP ----------------------------------------------------- */
unsigned long lastReport = 0;
byte satsUsed = 0;
bool fixOK   = false;

void loop()
{
  static String nmea;
  while (Serial1.available()) {
    char c = Serial1.read(); Serial.write(c); gps.encode(c);
    if (c == '\n') {
      if (nmea.startsWith("$GPGSV") || nmea.startsWith("$GNGSV")) parseGSV(nmea);
      nmea = "";
    } else if (c != '\r') nmea += c;
  }

  if (gps.satellites.isUpdated()) satsUsed = gps.satellites.value();

  if (millis() - lastReport >= 1000) {
    lastReport = millis();

    if (gps.location.isValid()) {
      fixOK = true;
      Serial.print("\nFIX lat="); Serial.print(gps.location.lat(), 6);
      Serial.print(" lon=");      Serial.print(gps.location.lng(), 6);
      Serial.print(" alt=");      Serial.print(gps.altitude.meters());
      Serial.print("m spd=");     Serial.print(gps.speed.kmph());
      Serial.print("km/h sats="); Serial.print(satsUsed);
      Serial.print("/");          Serial.println(satsInView);
    } else Serial.println("\nNo GPS fix yet …");

    if (fixOK) {
      int rssi = queryRSSIdBm();
      String q = String("id=")+DEVICEID+
                 "&lat="+String(gps.location.lat(),6)+
                 "&lon="+String(gps.location.lng(),6)+
                 "&alt="+String(gps.altitude.meters())+
                 "&spd="+String(gps.speed.kmph(),1)+
                 "&sats="+String(satsUsed)+
                 "&siv="+String(satsInView)+
                 "&rssi="+String(rssi);
      httpGET(q);
    }
  }

  while (Serial.available()) Serial1.write(Serial.read());
}

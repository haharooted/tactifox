// #include <TinyGPSPlus.h>
// TinyGPSPlus gps;

// void setup() {
//   Serial.begin(9600);      // USB to Mac
//   Serial1.begin(9600);     // GPS on pins 13/14
// }

// void loop() {
//   while (Serial1.available()) gps.encode(Serial1.read());
//   if (gps.location.isUpdated()) {
//     Serial.print("Lat: "); Serial.println(gps.location.lat(), 6);
//     Serial.print("Lon: "); Serial.println(gps.location.lng(), 6);
//   }
// }
/*
  Hello‑world test for MKR FOX 1200
  Opens USB serial and writes one line.
*/

// void setup() {
//   Serial.begin(9600);      // open USB serial at 9600 baud
//   while (!Serial) { }      // wait until the Mac actually connects
//   Serial.println("Hello, world!");
// }

// void loop() {
//   // nothing to do here
// }


// Raw NMEA pass‑through
void setup() {
  Serial.begin(9600);      // USB to Mac
  Serial1.begin(9600);     // GPS default rate
}

void loop() {
  if (Serial1.available())
    Serial.write(Serial1.read());   // pipe GPS → Serial Monitor
}

#include <SigFox.h>
#include <TinyGPS++.h>          // GNSS parser

TinyGPSPlus gps;
#define GPS_SERIAL Serial1      // Pins 13(TX),14(RX) on the MKR

void setup() {
  Serial.begin(9600);
  while (!Serial);  // Wait for serial to be ready

  Serial.println("Initializing GPS serial...");
  GPS_SERIAL.begin(115200);

  Serial.println("Initializing SigFox...");
  if (!SigFox.begin()) {
    Serial.println("SigFox init failed! Halting.");
    while (true);
  } else {
    Serial.println("SigFox initialized successfully.");
  }

  SigFox.end(); // Turn off the radio to save power
  Serial.println("SigFox radio turned off until needed.");
}

void loop() {
  Serial.println("Checking GPS data...");
  
  // Read NMEA sentences
  while (GPS_SERIAL.available()) {
    char c = GPS_SERIAL.read();
    gps.encode(c);
  }

  if (gps.location.isUpdated()) {
    Serial.println("New GPS location available.");
    Serial.print("Latitude: "); Serial.println(gps.location.lat(), 6);
    Serial.print("Longitude: "); Serial.println(gps.location.lng(), 6);
    Serial.print("Altitude: "); Serial.println(gps.altitude.meters());
    Serial.print("Speed: "); Serial.println(gps.speed.kmph());

    int32_t latRaw = (int32_t)(gps.location.lat() * 10000);
    int32_t lonRaw = (int32_t)(gps.location.lng() * 10000);
    uint16_t altRaw = (uint16_t)gps.altitude.meters();
    uint8_t  spdRaw = (uint8_t)(gps.speed.kmph());

    Serial.println("Packing data into payload...");
    uint8_t payload[9];
    payload[0] = (latRaw >> 16) & 0xFF;
    payload[1] = (latRaw >>  8) & 0xFF;
    payload[2] =  latRaw        & 0xFF;
    payload[3] = (lonRaw >> 16) & 0xFF;
    payload[4] = (lonRaw >>  8) & 0xFF;
    payload[5] =  lonRaw        & 0xFF;
    payload[6] = (altRaw >>  8) & 0xFF;
    payload[7] =  altRaw        & 0xFF;
    payload[8] =  spdRaw;

    Serial.println("Waking SigFox radio...");
    SigFox.begin();
    
    Serial.println("Beginning SigFox packet...");
    SigFox.beginPacket();

    Serial.println("Sending payload...");
    SigFox.write(payload, sizeof(payload));
    int rc = SigFox.endPacket();  // returns 0 on success
    Serial.println("Payload sent.");
    
    Serial.print("Uplink RC = ");
    Serial.println(rc);

    Serial.println("Putting SigFox radio to sleep...");
    SigFox.end();

    Serial.println("Delaying for 700 seconds before next try...");
    delay(700000);
  } else {
    Serial.println("No new GPS location yet.");
  }

  Serial.println("Waiting 3 seconds...");
  delay(3000);
}

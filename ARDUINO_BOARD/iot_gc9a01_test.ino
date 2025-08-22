/* --------------------------------------------------------------
 *  GC9A01 ROUND TFT – wiring sanity check (pin order fixed)
 * -------------------------------------------------------------- */

#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>

/* ---------- display pins ---------- */
const byte TFT_CS   = 5;
const byte TFT_DC   = 6;
const byte TFT_RST  = 4;
const byte TFT_MOSI = 8;   // MKR hardware MOSI pin
const byte TFT_SCK  = 9;   // MKR hardware SCK  pin

/*          NOTE THE PARAMETER ORDER ↓↓↓                        */
/*           CS,   DC,   MOSI, SCK,  RST                        */
Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);

void setup() {
  Serial.begin(115200);
  while (!Serial);
  Serial.println(F("\n=== GC9A01 display test (fixed pins) ==="));

  Serial.println(F("Calling tft.begin() ..."));
  tft.begin();                           // no boolean return
  Serial.println(F("tft.begin() done"));

  tft.setRotation(0);
}

void loop() {
  // solid colours
  tft.fillScreen(0xF800);  delay(1000);   // red
  tft.fillScreen(0x07E0);  delay(1000);   // green
  tft.fillScreen(0x001F);  delay(1000);   // blue

  // frame + text
  tft.fillScreen(0x0000);                 // black
  tft.drawCircle(120, 120, 110, 0xFFFF);
  tft.drawCircle(120, 120, 100, 0xFFFF);

  tft.setTextColor(0xFFFF);
  tft.setTextSize(3);
  tft.setCursor(50, 110);
  tft.print(F("HELLO!"));

  while (1);                             // freeze on image
}

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_TCS34725.h>
#include <SparkFun_AS7265X.h>

// ================= PINS =================
#define I2C_SDA 21
#define I2C_SCL 22
#define BUTTON_ON 32
#define BUTTON_OFF 33
#define RELAY_PIN 25
// =======================================

// ================= OLED =================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
// =======================================

// ================= SENSORS ==============
Adafruit_TCS34725 tcs(
  TCS34725_INTEGRATIONTIME_50MS,
  TCS34725_GAIN_4X
);
AS7265X spectral;
// =======================================

// ================= GLOBALS ===============
bool relayState = LOW;
bool lastBtnOn = HIGH, lastBtnOff = HIGH;
bool headerPrinted = false;

uint8_t oledPage = 0;
unsigned long lastPageSwitch = 0;
// =======================================

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);

  pinMode(BUTTON_ON, INPUT_PULLUP);
  pinMode(BUTTON_OFF, INPUT_PULLUP);
  pinMode(RELAY_PIN, OUTPUT);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  tcs.begin();
  spectral.begin(Wire);
}

// ==========================================================
void loop() {

  // ---------- BUTTONS ----------
  bool btnOn = digitalRead(BUTTON_ON);
  bool btnOff = digitalRead(BUTTON_OFF);

  if (lastBtnOn == LOW && btnOn == HIGH) relayState = HIGH;
  if (lastBtnOff == LOW && btnOff == HIGH) relayState = LOW;

  digitalWrite(RELAY_PIN, relayState);
  lastBtnOn = btnOn;
  lastBtnOff = btnOff;
  // -----------------------------

  float t = millis() / 1000.0;

  // ---------- TCS34725 ----------
  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);

  // ---------- AS7265X ----------
  spectral.takeMeasurements();

  // UV
  float A = spectral.getCalibratedA();
  float B = spectral.getCalibratedB();
  float C = spectral.getCalibratedC();
  float D = spectral.getCalibratedD();
  float E = spectral.getCalibratedE();
  float F = spectral.getCalibratedF();

  // VIS
  float Rv = spectral.getCalibratedR();
  float S  = spectral.getCalibratedS();
  float T  = spectral.getCalibratedT();
  float U  = spectral.getCalibratedU();
  float V  = spectral.getCalibratedV();
  float W  = spectral.getCalibratedW();

  // NIR (G–L) — library correct
  float G = spectral.getCalibratedG();
  float H = spectral.getCalibratedH();
  float I = spectral.getCalibratedI();
  float J = spectral.getCalibratedJ();
  float K = spectral.getCalibratedK();
  float L = spectral.getCalibratedL();

  // ================= SERIAL TABLE =================
  if (!headerPrinted) {
    Serial.println("------------------------------------------------------------------------------------------------------------------");
    Serial.println("Time  Rel |  R    G    B    C   |  A    B    C    D    E    F   |  R    S    T    U    V    W   |  G    H    I    J    K    L");
    Serial.println("------------------------------------------------------------------------------------------------------------------");
    headerPrinted = true;
  }

  Serial.printf(
    "%5.1f  %3s | %4d %4d %4d %4d | %4.1f %4.1f %4.1f %4.1f %4.1f %4.1f | "
    "%4.1f %4.1f %4.1f %4.1f %4.1f %4.1f | "
    "%4.1f %4.1f %4.1f %4.1f %4.1f %4.1f\n",
    t, relayState ? "ON" : "OFF",
    r, g, b, c,
    A, B, C, D, E, F,
    Rv, S, T, U, V, W,
    G, H, I, J, K, L
  );

  // ================= OLED PAGE SCROLL =================
  if (millis() - lastPageSwitch > 1000) {
    oledPage = (oledPage + 1) % 4;
    lastPageSwitch = millis();
  }

  display.clearDisplay();
  display.setCursor(0, 0);

  switch (oledPage) {

    case 0:
      display.println("SYSTEM + TCS");
      display.print("T:"); display.print(t,1);
      display.print(" "); display.println(relayState?"ON":"OFF");
      display.print("R:"); display.print(r);
      display.print(" G:"); display.println(g);
      display.print("B:"); display.print(b);
      display.print(" C:"); display.println(c);
      break;

    case 1:
      display.println("UV (A-F)");
      display.printf("A:%.1f B:%.1f\n", A, B);
      display.printf("C:%.1f D:%.1f\n", C, D);
      display.printf("E:%.1f F:%.1f\n", E, F);
      break;

    case 2:
      display.println("VIS (R-W)");
      display.printf("R:%.1f S:%.1f\n", Rv, S);
      display.printf("T:%.1f U:%.1f\n", T, U);
      display.printf("V:%.1f W:%.1f\n", V, W);
      break;

    case 3:
      display.println("NIR (G-L)");
      display.printf("G:%.1f H:%.1f\n", G, H);
      display.printf("I:%.1f J:%.1f\n", I, J);
      display.printf("K:%.1f L:%.1f\n", K, L);
      break;
  }

  display.display();
  delay(300);
}

#include <Arduino.h>
#include <U8g2lib.h>
#include <SPI.h>

U8G2_ST7920_128X64_F_HW_SPI u8g2(U8G2_R0, /* CS=*/ 10, /* reset=*/ 8);

// Simulation variables
float simTemp = 24.0;
float tempDirection = 0.25;
float fanAngle = 0.0;

// History buffer for the mini temperature graph (60 pixels wide)
const uint8_t GRAPH_WIDTH = 60;
uint8_t tempHistory[GRAPH_WIDTH];

void setup(void) {
  u8g2.begin();
  // Initialize graph history to baseline
  for (uint8_t i = 0; i < GRAPH_WIDTH; i++) {
    tempHistory[i] = 24;
  }
}

// Draws a 4-blade rotating fan centered at (cx, cy) with radius r
void drawFan(int cx, int cy, int r, float angle) {
  u8g2.drawCircle(cx, cy, r);
  u8g2.drawDisc(cx, cy, 2);

  for (int i = 0; i < 4; i++) {
    float bladeAngle = angle + (i * PI / 2.0);
    int x1 = cx + cos(bladeAngle) * 3;
    int y1 = cy + sin(bladeAngle) * 3;
    int x2 = cx + cos(bladeAngle) * (r - 2);
    int y2 = cy + sin(bladeAngle) * (r - 2);
    
    // Draw thick blade using two offset lines
    int offsetX = -sin(bladeAngle);
    int offsetY = cos(bladeAngle);
    u8g2.drawLine(x1, y1, x2, y2);
    u8g2.drawLine(x1 + offsetX, y1 + offsetY, x2 + offsetX, y2 + offsetY);
  }
}

void loop(void) {
  // 1. Update simulated temperature (oscillates between 22°C and 58°C)
  simTemp += tempDirection;
  if (simTemp >= 58.0 || simTemp <= 22.0) {
    tempDirection = -tempDirection;
  }

  // 2. Calculate fan PWM % and RPM based on temperature curve
  int fanPercent = map((int)(simTemp * 10), 220, 580, 20, 100);
  fanPercent = constrain(fanPercent, 20, 100);
  int fanRPM = map(fanPercent, 20, 100, 600, 3200);

  // Advance fan blade rotation proportional to speed
  fanAngle += (fanPercent / 100.0) * 0.65;
  if (fanAngle > TWO_PI) fanAngle -= TWO_PI;

  // 3. Shift temperature graph history left and push new value
  for (uint8_t i = 0; i < GRAPH_WIDTH - 1; i++) {
    tempHistory[i] = tempHistory[i + 1];
  }
  tempHistory[GRAPH_WIDTH - 1] = (uint8_t)simTemp;

  // 4. Render UI
  u8g2.clearBuffer();

  // Top Header Bar
  u8g2.setFont(u8g2_font_5x8_tr);
  u8g2.drawStr(2, 8, "THERMAL MONITOR");
  u8g2.drawStr(88, 8, simTemp > 48.0 ? "[HIGH]" : "[NORM]");
  u8g2.drawHLine(0, 10, 128);

  // Left Panel: Temperature & Scrolling Graph
  char tempStr[12];
  dtostrf(simTemp, 4, 1, tempStr);
  strcat(tempStr, " C");

  u8g2.setFont(u8g2_font_helvB10_tr);
  u8g2.drawStr(3, 25, tempStr);

  // Graph box (x: 3..64, y: 29..60)
  u8g2.drawFrame(3, 29, GRAPH_WIDTH + 2, 32);
  for (uint8_t i = 1; i < GRAPH_WIDTH; i++) {
    int y1 = map(tempHistory[i - 1], 20, 60, 59, 31);
    int y2 = map(tempHistory[i], 20, 60, 59, 31);
    u8g2.drawLine(3 + i, y1, 4 + i, y2);
  }

  // Vertical Divider
  u8g2.drawVLine(68, 10, 54);

  // Right Panel: Animated Fan, RPM, and PWM Bar
  drawFan(98, 26, 12, fanAngle);

  char rpmStr[12];
  sprintf(rpmStr, "%d RPM", fanRPM);
  u8g2.setFont(u8g2_font_5x8_tr);
  u8g2.drawStr(74, 48, rpmStr);

  // PWM Duty Cycle Progress Bar
  u8g2.drawFrame(73, 52, 50, 9);
  int barWidth = map(fanPercent, 0, 100, 0, 46);
  u8g2.drawBox(75, 54, barWidth, 5);

  u8g2.sendBuffer();
  delay(50);
}
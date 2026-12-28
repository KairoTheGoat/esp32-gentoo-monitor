#include <Arduino.h>
#include <SPI.h>
#include <U8g2lib.h>

U8G2_SSD1306_128X64_NONAME_F_4W_HW_SPI u8g2(
  U8G2_R0,
  /* cs=*/ 10,
  /* dc=*/ 9,
  /* reset=*/ 8
);

int cpuPct = 0;
int ramPct = 0;
int tempC = 0;
float load1 = 0.0f;
char uptimeStr[16] = "--";

unsigned long lastDataMs = 0;
char rxBuf[96];
uint8_t rxIdx = 0;

void drawBar(int x, int y, int w, int h, int pct) {
  u8g2.drawFrame(x, y, w, h);
  int fill = (w - 2) * constrain(pct, 0, 100) / 100;
  if (fill > 0) {
    u8g2.drawBox(x + 1, y + 1, fill, h - 2);
  }
}

void drawDashboard() {
  u8g2.clearBuffer();

  // Header
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawStr(0, 9, "GENTOO PC MONITOR");
  u8g2.drawHLine(0, 11, 128);

  // CPU row
  char buf[24];
  u8g2.drawStr(0, 24, "CPU");
  snprintf(buf, sizeof(buf), "%3d%%", cpuPct);
  u8g2.setFont(u8g2_font_ncenB10_tr);
  u8g2.drawStr(90, 25, buf);
  u8g2.setFont(u8g2_font_6x10_tr);
  drawBar(0, 27, 84, 7, cpuPct);

  // RAM row
  u8g2.drawStr(0, 43, "RAM");
  snprintf(buf, sizeof(buf), "%3d%%", ramPct);
  u8g2.setFont(u8g2_font_ncenB10_tr);
  u8g2.drawStr(90, 44, buf);
  u8g2.setFont(u8g2_font_6x10_tr);
  drawBar(0, 46, 84, 7, ramPct);

  // Footer: temp, load, uptime
  snprintf(buf, sizeof(buf), "%dC L:%.2f UP:%s", tempC, load1, uptimeStr);
  u8g2.drawStr(0, 63, buf);

  u8g2.sendBuffer();
}

void processLine(char* line) {
  int c, r, t;
  float l;
  char up[16];

  if (sscanf(line, "%d,%d,%d,%f,%15s", &c, &r, &t, &l, up) == 5) {
    cpuPct = constrain(c, 0, 100);
    ramPct = constrain(r, 0, 100);
    tempC = t;
    load1 = l;
    strncpy(uptimeStr, up, sizeof(uptimeStr) - 1);
    uptimeStr[sizeof(uptimeStr) - 1] = '\0';
    lastDataMs = millis();
    drawDashboard();
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  SPI.begin(12, -1, 11, 10);
  u8g2.begin();

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB10_tr);
  u8g2.drawStr(14, 28, "GENTOO MON");
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawStr(16, 46, "Waiting for PC...");
  u8g2.sendBuffer();
}

void loop() {
  while (Serial.available() > 0) {
    char ch = (char)Serial.read();
    if (ch == '\r') continue;

    if (ch == '\n') {
      rxBuf[rxIdx] = '\0';
      if (rxIdx > 0) processLine(rxBuf);
      rxIdx = 0;
    } else if (rxIdx < sizeof(rxBuf) - 1) {
      rxBuf[rxIdx++] = ch;
    }
  }

  // If no data for 3 seconds, show waiting screen
  if (lastDataMs > 0 && millis() - lastDataMs > 3000) {
    lastDataMs = 0;
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(14, 28, "NO PC DATA");
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(10, 46, "Check serial script");
    u8g2.sendBuffer();
  }
}
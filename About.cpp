#include "Common.h"
#include "Storage.h"
#include "Themes.h"
#include "Utils.h"
#include "Menu.h"
#include "Draw.h"
#include <LittleFS.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <qrcode.h>

#define MY_GITHUB_URL "https://github.com"

extern volatile int16_t encoderCount;
extern volatile int16_t encoderCountAccel;

static void displayQRCode(esp_qrcode_handle_t qrcode)
{
  int size = esp_qrcode_get_size(qrcode);

  for(int y = 0 ; y < size ; y++)
    for(int x = 0 ; x < size ; x++)
      if(esp_qrcode_get_module(qrcode, x, y))
        spr.fillRect(4 + x * 4, 168 - size * 4 + y * 4, 4, 4, TH.text);
}

static void drawAboutCommon(uint8_t arrow)
{
  if(arrow & 3) spr.fillRect(282, 11, 22, 3, TH.text_muted);
  if(arrow & 2) spr.fillTriangle(279, 12, 285, 8, 285, 16, TH.text_muted);
  if(arrow & 1) spr.fillTriangle(307, 12, 301, 8, 301, 16, TH.text_muted);

  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(TH.text_muted);
  spr.drawString("ATS-MINI DOKI ED.", 0, 0, FONT_LARGE);
  spr.setTextColor(TH.rds_text);
  spr.drawString("Mod by hedinnkartem-sudo", 2, 25, FONT_SMALL);
}

//
// Page 0: QR-код на твой GitHub
//
void drawAboutHelp(uint8_t arrow)
{
  drawAboutCommon(arrow);
  esp_qrcode_config_t qrcode_config = ESP_QRCODE_CONFIG_DEFAULT();
  qrcode_config.display_func = displayQRCode;
  esp_qrcode_generate(&qrcode_config, MY_GITHUB_URL);

  spr.setTextColor(TH.text);
  spr.drawString("Scan QR for my GitHub:", 134, 54, FONT_SMALL);
  spr.setTextColor(TH.rds_text);
  spr.drawString("hedinnkartem-sudo", 134, 72, FONT_SMALL);
  spr.setTextColor(TH.text_muted);
  spr.drawString("Turn knob -> Game / Info", 134, 102, FONT_SMALL);
  spr.drawString("Click knob -> Exit", 134, 120, FONT_SMALL);
  spr.pushSprite(0, 0);
}

//
// Page 1: SYSTEM screen
//
static void drawAboutSystem(uint8_t arrow)
{
  drawAboutCommon(arrow);

  char text[100];
  sprintf(text, "CPU: %s r%i, %lu MHz", ESP.getChipModel(), ESP.getChipRevision(), ESP.getCpuFreqMHz());
  spr.setTextColor(TH.text);
  spr.drawString(text, 2, 54, FONT_SMALL);

  sprintf(
    text,
    "FLASH: %luM, FREE %luk, PSRAM %luk",
    ESP.getFlashChipSize() / (1024U * 1024U),
    (ESP.getFreeSketchSpace() - ESP.getSketchSize()) / 1024U,
    ESP.getFreePsram() / 1024U
  );
  spr.drawString(text, 2, 72, FONT_SMALL);

  char *ip = getWiFiIPAddress();
  sprintf(text, "MAC: %s%s%s", getMACAddress(), *ip ? " | " : "", *ip ? ip : "");
  spr.drawString(text, 2, 90, FONT_SMALL);

  spr.setTextColor(TH.rds_text);
  spr.drawString("Turn right -> Mini-Game!", 2, 118, FONT_SMALL);

  for(int i=0 ; i<8 ; i++)
  {
    uint16_t rgb = (i&1? 0x001F:0) | (i&2? 0x07E0:0) | (i&4? 0xF800:0);
    spr.fillRect(i*40, 160, 40, 20, rgb);
  }
  spr.pushSprite(0, 0);
}

//
// Page 2: Встроенная мини-игра ARKANOID (управление энкодером!)
//
static void drawAboutGame()
{
  static bool inited = false;
  static float padX = 135.0f;
  static float bx = 160.0f, by = 120.0f;
  static float vx = 2.6f, vy = -2.6f;
  static uint16_t score = 0;
  static uint8_t bricks[4][8];

  auto resetGame = [&]() {
    padX = 135.0f;
    bx = 160.0f; by = 120.0f;
    vx = 2.6f; vy = -2.6f;
    score = 0;
    for(int r = 0; r < 4; r++)
      for(int c = 0; c < 8; c++)
        bricks[r][c] = 1;
    inited = true;
  };

  if(!inited) resetGame();

  // Читаем поворот энкодера напрямую для плавного управления платформой
  int16_t enc = encoderCount;
  encoderCount = 0;
  encoderCountAccel = 0;
  if(enc)
  {
    padX += enc * 16.0f;
    if(padX < 4.0f) padX = 4.0f;
    if(padX > 266.0f) padX = 266.0f;
  }

  // Движение шарика
  bx += vx;
  by += vy;
  if(bx <= 5.0f || bx >= 315.0f) vx = -vx;
  if(by <= 20.0f) vy = -vy;

  // Отскок от платформы
  if(by >= 153.0f && by <= 160.0f && bx >= padX - 4.0f && bx <= padX + 54.0f)
  {
    vy = -fabs(vy);
    vx = ((bx - (padX + 25.0f)) / 25.0f) * 3.2f;
  }

  // Блоки
  bool left = false;
  uint16_t colors[4] = { TH.text_warn, TH.scale_pointer, TH.rds_text, TH.smeter_bar };
  for(int r = 0; r < 4; r++)
  {
    for(int c = 0; c < 8; c++)
    {
      if(!bricks[r][c]) continue;
      left = true;
      int rx = 8 + c * 38;
      int ry = 24 + r * 12;
      if(bx >= rx && bx <= rx + 35 && by >= ry && by <= ry + 9)
      {
        bricks[r][c] = 0;
        vy = -vy;
        score += 10;
      }
      else
      {
        spr.fillRoundRect(rx, ry, 35, 9, 2, colors[r]);
      }
    }
  }

  if(!left || by > 170.0f) resetGame();

  // Верхняя панель игры
  spr.fillRect(0, 0, 320, 17, TH.menu_bg);
  spr.drawLine(0, 17, 320, 17, TH.menu_border);
  spr.setTextDatum(TL_DATUM);
  spr.setTextColor(TH.menu_hdr);
  spr.drawString("ARKANOID (Click to Exit)", 6, 3, FONT_SMALL);

  spr.setTextDatum(TR_DATUM);
  spr.setTextColor(TH.rds_text);
  char buf[16];
  snprintf(buf, sizeof(buf), "Score:%u", score);
  spr.drawString(buf, 314, 3, FONT_SMALL);

  // Платформа и шарик
  spr.fillRoundRect((int)padX, 156, 50, 6, 3, TH.freq_text);
  spr.fillCircle((int)bx, (int)by, 3, TH.scale_pointer);

  spr.pushSprite(0, 0);
}

//
// Draw ABOUT screens
//
void drawAbout()
{
  switch(doAbout(0))
  {
    case 0: drawAboutHelp(1); break;
    case 1: drawAboutSystem(3); break;
    case 2: drawAboutGame(); break;
    default: break;
  }
}

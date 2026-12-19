#include <LittleFS.h>
#include "Common.h"
#include "Themes.h"
#include "Splash.h"

static bool decodePng(LGFX_Sprite &target, const char *path)
{
  bool decoded = target.drawPngFile(LittleFS, path);
  target.releasePngMemory();
  return(decoded);
}

static bool splashHasExpectedDimensions(const char *path)
{
  fs::File file = LittleFS.open(path, "r");
  uint32_t dimensions[2];
  return(file && file.seek(16) &&
         file.read(reinterpret_cast<uint8_t *>(dimensions), sizeof(dimensions)) == sizeof(dimensions) &&
         __builtin_bswap32(dimensions[0]) == static_cast<uint32_t>(spr.width()) &&
         __builtin_bswap32(dimensions[1]) == static_cast<uint32_t>(spr.height()));
}

bool splashDraw()
{
  spr.fillSprite(TFT_BLACK);
  if(decodePng(spr, SPLASH_PATH))
  {
    spr.pushSprite(0, 0);
    return(true);
  }

  // Фирменная заставка DDLC / Natsuki Winter Edition
  uint16_t bg     = 0x18E4; // Вечерний зимний фон
  uint16_t pink   = 0xFC94; // Розовый
  uint16_t ribbon = 0xF9A6; // Красный бантик
  uint16_t gold   = 0xFDE0; // Тёплый свет

  spr.fillSprite(bg);
  spr.drawRoundRect(4, 4, 312, 162, 8, pink);
  spr.drawRoundRect(6, 6, 308, 158, 6, 0x7EBF);

  // Снежинки на фоне
  for(int i = 0; i < 45; i++)
  {
    int sx = (i * 73 + 19) % 300 + 10;
    int sy = (i * 41 + 13) % 150 + 10;
    spr.fillCircle(sx, sy, (i % 3 == 0) ? 2 : 1, 0xFFDF);
  }

  // Пиксельный бантик-заколка Нацуки сверху по центру
  int bx = 160, by = 42;
  spr.fillTriangle(bx - 24, by - 12, bx - 24, by + 12, bx - 3, by, ribbon);
  spr.fillTriangle(bx + 24, by - 12, bx + 24, by + 12, bx + 3, by, ribbon);
  spr.fillRoundRect(bx - 5, by - 6, 10, 12, 2, pink);

  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(0xFFDF);
  spr.drawString("ATS-MINI V4", 160, 82, FONT_LARGE);

  spr.setTextColor(pink);
  spr.drawString("DOKI WINTER EDITION", 160, 110, FONT_SMALL);

  spr.setTextColor(gold);
  spr.drawString("Natsuki & Monika Custom UI + Games", 160, 134, FONT_SMALL);

  spr.pushSprite(0, 0);
  return(true);
}

String splashValidate()
{
  LGFX_Sprite validator(&tft);
  validator.setColorDepth(16);
  if(!validator.createSprite(1, 1))
    return("Not enough memory to validate the PNG image.");

  if(!decodePng(validator, SPLASH_TEMP_PATH) ||
     !splashHasExpectedDimensions(SPLASH_TEMP_PATH))
    return("The splash image must be a valid " + String(spr.width()) + "x" +
           String(spr.height()) + " PNG image.");

  return("");
}

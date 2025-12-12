/*
 * graphics.h
 * Part of Fixitdaz TV Dashboard
 * * DESCRIPTION:
 * This file handles vector graphics drawing.
 * It uses geometric primitives (circles, rects) to draw logos
 * rather than memory-heavy bitmaps.
 */

#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <TFT_eSPI.h>

// Draws the "Fixitdaz" text header with a simple shadow effect
void drawFixitdazLogo(TFT_eSPI &tft, int x, int y) {
  tft.setTextDatum(MC_DATUM);
  tft.setTextSize(1);
  
  // Shadow Layer
  tft.setTextColor(0x3800, TFT_BLACK); 
  tft.drawString("FIXITDAZ", x + 2, y + 2, 4);
  
  // Top Layer
  tft.setTextColor(TFT_ORANGE, TFT_BLACK);
  tft.drawString("FIXITDAZ", x, y, 4);
}

// Draws YouTube Logo (Red Box + White Play Triangle)
void drawYouTubeLogo(TFT_eSPI &tft, int x, int y) {
  tft.fillRoundRect(x, y, 60, 42, 10, TFT_RED);
  
  int center_x = x + 30;
  int center_y = y + 21;
  
  tft.fillTriangle(center_x - 8, center_y - 10,
                   center_x - 8, center_y + 10,
                   center_x + 10, center_y,
                   TFT_WHITE);
}

// Draws TikTok Logo (Note with Cyan/Pink Glitch Effect)
void drawTikTokLogo(TFT_eSPI &tft, int x, int y) {
  
  // 1. Cyan Layer (Offset Left/Up)
  int dX = x + 18;
  int dY = y + 10;
  tft.fillRoundRect(dX - 2, dY - 2, 8, 35, 3, TFT_CYAN);
  tft.fillCircle(dX - 10, dY + 30, 9, TFT_CYAN);
  tft.fillCircle(dX + 5, dY + 5, 8, TFT_CYAN);
  tft.fillCircle(dX + 2, dY + 8, 8, TFT_BLACK); // Masking

  // 2. Pink Layer (Offset Right/Down)
  dX = x + 22; 
  dY = y + 10;
  tft.fillRoundRect(dX, dY, 8, 35, 3, TFT_MAGENTA);
  tft.fillCircle(dX - 10, dY + 30, 9, TFT_MAGENTA);
  tft.fillCircle(dX + 5, dY + 5, 8, TFT_MAGENTA);
  tft.fillCircle(dX + 2, dY + 8, 8, TFT_BLACK); // Masking

  // 3. White Layer (Top)
  dX = x + 20; 
  dY = y + 10;
  tft.fillRoundRect(dX, dY, 8, 35, 3, TFT_WHITE);
  tft.fillCircle(dX - 10, dY + 30, 9, TFT_WHITE);
  tft.fillCircle(dX - 10, dY + 30, 4, TFT_BLACK); // Inner hole
  tft.fillCircle(dX + 5, dY + 5, 8, TFT_WHITE);
  tft.fillCircle(dX + 1, dY + 9, 9, TFT_BLACK); // Masking
}

#endif
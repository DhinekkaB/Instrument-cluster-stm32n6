/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "../Assets/road_background.h"
#include "../Assets/motorcycle_road_background.h"
#include "../Assets/cluster_background.h"
#include "stm32n6570_discovery_xspi.h"
#include "stm32n6570_discovery_xspi.h"
#include "stm32n6570_discovery_ts.h"
#include <stdlib.h>
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

LTDC_HandleTypeDef hltdc;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_LTDC_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


void DrawLine(uint16_t *fb, int x0, int y0,
              int x1, int y1, uint16_t color);


void DrawRing(uint16_t *fb, int cx, int cy,
              int radius, int thickness, uint16_t color);
static void DrawNumber(uint16_t *fb, int x, int y,
                       uint32_t value, int digits,
                       uint16_t color, int scale);

void DrawDigit(uint16_t *fb, int x, int y, int digit,
               uint16_t color, int scale)
{
    static const uint8_t font[10][7] =
    {
        {14,17,19,21,25,17,14}, // 0
        {4,12,4,4,4,4,14},      // 1
        {14,17,1,2,4,8,31},     // 2
        {30,1,1,14,1,1,30},     // 3
        {2,6,10,18,31,2,2},     // 4
        {31,16,16,30,1,1,30},   // 5
        {14,16,16,30,17,17,14}, // 6
        {31,1,2,4,8,8,8},       // 7
        {14,17,17,14,17,17,14}, // 8
        {14,17,17,15,1,1,14}    // 9
    };

    if (digit < 0 || digit > 9) return;

    for (int row = 0; row < 7; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            if (font[digit][row] & (1 << (4 - col)))
            {
                for (int sy = 0; sy < scale; sy++)
                {
                    for (int sx = 0; sx < scale; sx++)
                    {
                        int px = x + col * scale + sx;
                        int py = y + row * scale + sy;

                        if (px < 800 && py < 480)
                            fb[py * 800 + px] = color;
                    }
                }
            }
        }
    }
}
void DrawPixel(uint16_t *fb, int x, int y, uint16_t color)
{
    if (x >= 0 && x < 800 && y >= 0 && y < 480)
        fb[y * 800 + x] = color;
}
void DrawRect(uint16_t *fb, int x, int y,
              int width, int height, uint16_t color)
{
    for (int py = y; py < y + height; py++)
    {
        for (int px = x; px < x + width; px++)
        {
            DrawPixel(fb, px, py, color);
        }
    }
}

static void DrawText(uint16_t *fb, int x, int y,
                     const char *text, uint16_t color, int scale)
{
    /*
     * 5 x 7 FONT
     * Supports A-Z and 0-9.
     * Each column contains 7 vertical pixel bits.
     */
    static const uint8_t font[36][5] =
    {
        /* A-Z */
        {0x7E,0x11,0x11,0x11,0x7E},
        {0x7F,0x49,0x49,0x49,0x36},
        {0x3E,0x41,0x41,0x41,0x22},
        {0x7F,0x41,0x41,0x22,0x1C},
        {0x7F,0x49,0x49,0x49,0x41},
        {0x7F,0x09,0x09,0x09,0x01},
        {0x3E,0x41,0x49,0x49,0x7A},
        {0x7F,0x08,0x08,0x08,0x7F},
        {0x00,0x41,0x7F,0x41,0x00},
        {0x20,0x40,0x41,0x3F,0x01},
        {0x7F,0x08,0x14,0x22,0x41},
        {0x7F,0x40,0x40,0x40,0x40},
        {0x7F,0x02,0x0C,0x02,0x7F},
        {0x7F,0x04,0x08,0x10,0x7F},
        {0x3E,0x41,0x41,0x41,0x3E},
        {0x7F,0x09,0x09,0x09,0x06},
        {0x3E,0x41,0x51,0x21,0x5E},
        {0x7F,0x09,0x19,0x29,0x46},
        {0x46,0x49,0x49,0x49,0x31},
        {0x01,0x01,0x7F,0x01,0x01},
        {0x3F,0x40,0x40,0x40,0x3F},
        {0x1F,0x20,0x40,0x20,0x1F},
        {0x7F,0x20,0x18,0x20,0x7F},
        {0x63,0x14,0x08,0x14,0x63},
        {0x07,0x08,0x70,0x08,0x07},
        {0x61,0x51,0x49,0x45,0x43},

        /* 0-9 */
        {0x3E,0x51,0x49,0x45,0x3E},
        {0x00,0x42,0x7F,0x40,0x00},
        {0x42,0x61,0x51,0x49,0x46},
        {0x21,0x41,0x45,0x4B,0x31},
        {0x18,0x14,0x12,0x7F,0x10},
        {0x27,0x45,0x45,0x45,0x39},
        {0x3C,0x4A,0x49,0x49,0x30},
        {0x01,0x71,0x09,0x05,0x03},
        {0x36,0x49,0x49,0x49,0x36},
        {0x06,0x49,0x49,0x29,0x1E}
    };

    static const uint8_t percent[5] = {0x63,0x13,0x08,0x64,0x63};
    static const uint8_t period[5]  = {0x00,0x60,0x60,0x00,0x00};
    static const uint8_t colon[5]   = {0x00,0x36,0x36,0x00,0x00};
    static const uint8_t dash[5]    = {0x08,0x08,0x08,0x08,0x08};
    static const uint8_t slash[5]   = {0x60,0x18,0x06,0x01,0x00};
    static const uint8_t blank[5]   = {0,0,0,0,0};

    if (scale < 1)
        scale = 1;

    while (*text)
    {
        char c = *text++;
        const uint8_t *glyph = blank;

        if (c >= 'a' && c <= 'z')
            c -= ('a' - 'A');

        if (c >= 'A' && c <= 'Z')
            glyph = font[c - 'A'];
        else if (c >= '0' && c <= '9')
            glyph = font[26 + c - '0'];
        else
        {
            switch (c)
            {
                case '%': glyph = percent; break;
                case '.': glyph = period;  break;
                case ':': glyph = colon;   break;
                case '-': glyph = dash;    break;
                case '/': glyph = slash;   break;
                default:  glyph = blank;   break;
            }
        }

        for (int col = 0; col < 5; col++)
        {
            for (int row = 0; row < 7; row++)
            {
                if (glyph[col] & (1U << row))
                {
                    for (int sy = 0; sy < scale; sy++)
                    {
                        for (int sx = 0; sx < scale; sx++)
                        {
                            DrawPixel(fb,
                                x + col * scale + sx,
                                y + row * scale + sy,
                                color);
                        }
                    }
                }
            }
        }

        x += 6 * scale;
    }
}

/* FUEL PUMP ICON */
static void DrawFuelIcon(uint16_t *fb, int x, int y, uint16_t color)
{
    DrawRect(fb, x, y + 3, 13, 21, color);
    DrawRect(fb, x + 3, y + 6, 7, 8, 0x0861);
    DrawLine(fb, x + 13, y + 7, x + 18, y + 11, color);
    DrawLine(fb, x + 18, y + 11, x + 18, y + 20, color);
    DrawLine(fb, x + 18, y + 20, x + 15, y + 20, color);
}

/* BATTERY ICON */
static void DrawBatteryIcon(uint16_t *fb, int x, int y, uint16_t color)
{
    DrawRect(fb, x, y + 5, 23, 14, color);
    DrawRect(fb, x + 23, y + 9, 3, 6, color);
    DrawRect(fb, x + 3, y + 8, 17, 8, 0x0861);
    DrawLine(fb, x + 8, y + 12, x + 15, y + 12, color);
    DrawLine(fb, x + 11, y + 9, x + 11, y + 15, color);
}

/* GEAR ICON */
static void DrawGearIcon(uint16_t *fb, int x, int y, uint16_t color)
{
    DrawRing(fb, x + 13, y + 13, 10, 3, color);
    DrawRing(fb, x + 13, y + 13, 4, 2, color);
    DrawLine(fb, x + 13, y, x + 13, y + 4, color);
    DrawLine(fb, x + 13, y + 22, x + 13, y + 26, color);
    DrawLine(fb, x, y + 13, x + 4, y + 13, color);
    DrawLine(fb, x + 22, y + 13, x + 26, y + 13, color);
}

/* RANGE ICON */
static void DrawRangeIcon(uint16_t *fb, int x, int y, uint16_t color)
{
    DrawRing(fb, x + 12, y + 10, 9, 2, color);
    DrawRing(fb, x + 12, y + 10, 3, 2, color);
    DrawLine(fb, x + 5, y + 16, x + 12, y + 27, color);
    DrawLine(fb, x + 19, y + 16, x + 12, y + 27, color);
}

void DrawLine(uint16_t *fb, int x0, int y0, int x1, int y1,
              uint16_t color)
{
    int dx = abs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (1)
    {
        DrawPixel(fb, x0, y0, color);

        if (x0 == x1 && y0 == y1) break;

        int e2 = 2 * err;

        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}




static void DrawNavigationArrow(uint16_t *fb,
                                int direction,
                                uint16_t color)
{
    if (direction > 0)
    {
        /* RIGHT TURN: vertical approach */
        DrawRect(fb, 642, 250, 12, 35, color);

        /* Curved corner */
        DrawRect(fb, 642, 238, 12, 12, color);
        DrawRect(fb, 654, 238, 55, 12, color);

        /* Arrowhead */
        DrawLine(fb, 700, 225, 730, 244, color);
        DrawLine(fb, 730, 244, 700, 263, color);
        DrawLine(fb, 700, 225, 700, 263, color);
    }
    else if (direction < 0)
    {
        /* LEFT TURN */
        DrawRect(fb, 726, 250, 12, 35, color);
        DrawRect(fb, 714, 238, 12, 12, color);
        DrawRect(fb, 660, 238, 54, 12, color);

        DrawLine(fb, 670, 225, 640, 244, color);
        DrawLine(fb, 640, 244, 670, 263, color);
        DrawLine(fb, 670, 225, 670, 263, color);
    }
    else
    {
        /* STRAIGHT */
        DrawRect(fb, 685, 245, 12, 35, color);
        DrawLine(fb, 691, 215, 670, 240, color);
        DrawLine(fb, 691, 215, 712, 240, color);
    }
}



/* Draw RGB565 road background */
void DrawRoadBackground(uint16_t *fb)
{
    for (uint32_t y = 0; y < 480; y++)
    {
        uint32_t src_y = (y * 192U) / 480U;

        for (uint32_t x = 0; x < 800; x++)
        {
            uint32_t src_x = (x * 320U) / 800U;

            fb[y * 800U + x] =
                road_background[src_y * 320U + src_x];
        }
    }
}
/* Draw new motorcycle road artwork */
void DrawMotorcycleRoadBackground(uint16_t *fb)
{
    for (uint32_t y = 0; y < 480U; y++)
    {
        uint32_t sourceY =
            (y * MOTO_ROAD_HEIGHT) / 480U;

        for (uint32_t x = 0; x < 800U; x++)
        {
            uint32_t sourceX =
                (x * MOTO_ROAD_WIDTH) / 800U;

            fb[y * 800U + x] =
                moto_road_background[
                    sourceY * MOTO_ROAD_WIDTH + sourceX
                ];
        }
    }
}



static void DrawClusterBackground(uint16_t *fb)
{
    /* PREMIUM DARK BACKGROUND */
    DrawRect(fb, 0, 0, 800, 480, 0x0000);

    /* TOP HEADER */
    DrawRect(fb, 0, 0, 800, 65, 0x0861);
    DrawLine(fb, 20, 65, 780, 65, 0x07FF);

    DrawText(fb, 30, 20, "MOTO", 0xFFFF, 3);
    DrawText(fb, 290, 25, "GPS", 0x07FF, 2);
    DrawText(fb, 390, 25, "BLE", 0x07FF, 2);
    DrawText(fb, 490, 25, "ENGINE", 0x07E0, 2);
    DrawText(fb, 680, 25, "10:24", 0xFFFF, 2);

    /* RPM TACHOMETER TRACK */
    static const int rpmX[24] =
    {
        125,145,165,185,205,225,
        245,265,285,305,325,345,
        365,385,405,425,445,465,
        485,505,525,545,565,585
    };

    static const int rpmY[24] =
    {
        180,158,139,122,108,96,
        87,80,75,71,69,68,
        68,69,71,75,80,87,
        96,108,122,139,158,180
    };


    /* Larger inactive RPM segments */
    for (int i = 0; i < 24; i++)
    {
        DrawRect(fb,
                 rpmX[i] - 4,
                 rpmY[i],
                 8,
                 18,
                 0x2945);
    }

    /* RPM SCALE LABELS */
    DrawText(fb, 115, 195, "0", 0x7BEF, 2);
    DrawText(fb, 195, 160, "2", 0x7BEF, 2);
    DrawText(fb, 280, 130, "4", 0x7BEF, 2);
    DrawText(fb, 360, 120, "6", 0x7BEF, 2);
    DrawText(fb, 440, 130, "8", 0x7BEF, 2);
    DrawText(fb, 510, 160, "10", 0x7BEF, 2);
    DrawText(fb, 565, 195, "12", 0xF800, 2);

    DrawText(fb, 325, 165, "X1000 RPM", 0x7BEF, 2);

    /* PREMIUM CENTRAL SPEED DISPLAY */
    DrawRect(fb, 180, 205, 285, 165, 0x0000);

    /* Subtle cyan top accent */
    DrawLine(fb, 205, 205, 440, 205, 0x07FF);

    /* Speed title */
    DrawText(fb, 285, 220, "SPEED", 0x7BEF, 2);

    /* Unit */
    DrawText(fb, 285, 345, "KM/H", 0x07FF, 2);


    /* TEMPERATURE PANEL */
    DrawRect(fb, 25, 205, 145, 65, 0x0861);
    DrawText(fb, 40, 215, "TEMP", 0x7BEF, 2);
    DrawText(fb, 40, 245, "82 C", 0xFFFF, 2);

    /* FUEL PANEL */
    DrawRect(fb, 25, 290, 145, 85, 0x0861);
    DrawText(fb, 40, 300, "FUEL", 0x7BEF, 2);

    /* GEAR PANEL */
    DrawRect(fb, 485, 255, 105, 105, 0x0861);
    DrawText(fb, 505, 235, "GEAR", 0x7BEF, 2);


    /* NAVIGATION PANEL - TOP RIGHT */
    DrawRect(fb, 610, 190, 170, 165, 0x0861);

    /* Cyan illuminated border */
    DrawLine(fb, 610, 190, 780, 190, 0x07FF);
    DrawLine(fb, 610, 355, 780, 355, 0x07FF);
    DrawLine(fb, 610, 190, 610, 355, 0x07FF);
    DrawLine(fb, 779, 190, 779, 355, 0x07FF);

    /* Navigation heading */
    DrawText(fb, 625, 200, "NAVIGATION", 0x07FF, 2);


    /* PREMIUM DARK BOTTOM INFORMATION STRIP */
    DrawRect(fb, 25, 390, 750, 62, 0x0000);

    DrawLine(fb, 25, 390, 775, 390, 0x07FF);

    DrawLine(fb, 205, 398, 205, 445, 0x3186);
    DrawLine(fb, 390, 398, 390, 445, 0x3186);
    DrawLine(fb, 585, 398, 585, 445, 0x3186);

    DrawText(fb, 65, 397, "TRIP", 0xFFFF, 2);
    DrawText(fb, 245, 397, "RANGE", 0xFFFF, 2);
    DrawText(fb, 430, 397, "BATTERY", 0xFFFF, 2);
    DrawText(fb, 650, 397, "LOCK", 0xFFFF, 2);


}



static void RestoreClusterBackgroundRegion(
    uint16_t *fb, int x, int y, int width, int height)
{
    for (int py = y; py < y + height; py++)
    {
        if (py < 0 || py >= 480)
            continue;

        uint32_t sy =
            ((uint32_t)py * CLUSTER_BG_HEIGHT) / 480U;

        for (int px = x; px < x + width; px++)
        {
            if (px < 0 || px >= 800)
                continue;

            uint32_t sx =
                ((uint32_t)px * CLUSTER_BG_WIDTH) / 800U;

            fb[py * 800U + px] =
                cluster_background[
                    sy * CLUSTER_BG_WIDTH + sx
                ];
        }
    }
}


/* Restore a selected area of the motorcycle background */
static void RestoreMotorcycleBackgroundRegion(
    uint16_t *fb, int x, int y, int width, int height)
{
    for (int py = y; py < y + height; py++)
    {
        uint32_t sy = ((uint32_t)py * MOTO_ROAD_HEIGHT) / 480U;

        for (int px = x; px < x + width; px++)
        {
            uint32_t sx = ((uint32_t)px * MOTO_ROAD_WIDTH) / 800U;

            fb[py * 800 + px] =
                moto_road_background[sy * MOTO_ROAD_WIDTH + sx];
        }
    }
}
void DrawRing(uint16_t *fb, int cx, int cy, int radius,
              int thickness, uint16_t color)
{
    int outer = radius + thickness;
    int inner = radius - thickness;

    for (int y = cy - outer; y <= cy + outer; y++)
    {
        for (int x = cx - outer; x <= cx + outer; x++)
        {
            int dx = x - cx;
            int dy = y - cy;
            int d = dx * dx + dy * dy;

            if (d <= outer * outer && d >= inner * inner)
                DrawPixel(fb, x, y, color);
        }
    }
}

/* PREMIUM MOTORCYCLE TACHOMETER ARC */

static void DrawTachometerArc(uint16_t *fb)
{
    static const int rpmX[9] =
    {
        65, 80, 105, 135, 165, 195, 225, 250, 270
    };

    static const int rpmY[9] =
    {
        265, 225, 190, 165, 150, 165, 190, 225, 265
    };

    /* Outer illuminated tachometer arc */
    for (int i = 0; i < 8; i++)
    {
        uint16_t color = (i >= 6) ? 0xF800 : 0x07FF;

        DrawLine(fb, rpmX[i], rpmY[i],
                 rpmX[i + 1], rpmY[i + 1], color);

        DrawLine(fb, rpmX[i], rpmY[i] + 3,
                 rpmX[i + 1], rpmY[i + 1] + 3, color);
    }

    /* Major RPM tick marks */
    for (int i = 0; i <= 8; i++)
    {
        int dx = rpmX[i] - 165;
        int dy = rpmY[i] - 150;

        DrawLine(fb,
                 rpmX[i], rpmY[i],
                 rpmX[i] + dx / 9,
                 rpmY[i] + dy / 9,
                 (i >= 6) ? 0xF800 : 0xFFFF);

        DrawNumber(fb, rpmX[i] - 5, rpmY[i] - 27,
                   i * 1 + 0, 1, 0xFFFF, 2);
    }

    /* Inner accent */
    for (int i = 0; i < 8; i++)
    {
        DrawLine(fb,
                 rpmX[i] + 4, rpmY[i] + 10,
                 rpmX[i + 1] + 4, rpmY[i + 1] + 10,
                 0x3186);
    }

    DrawText(fb, 105, 315, "X1000 RPM", 0x07FF, 2);
}


static void FillCircle(uint16_t *fb, int cx, int cy,
                       int radius, uint16_t color)
{
    for (int y = -radius; y <= radius; y++)
    {
        for (int x = -radius; x <= radius; x++)
        {
            if ((x * x + y * y) <= (radius * radius))
            {
                DrawPixel(fb, cx + x, cy + y, color);
            }
        }
    }
}
/* Live RPM marker on the existing curved scale */




static void DrawLiveRpmMarker(uint16_t *fb, uint16_t rpm)
{
	static const int rpmX[24] =
	{
	    125,145,165,185,205,225,
	    245,265,285,305,325,345,
	    365,385,405,425,445,465,
	    485,505,525,545,565,585
	};

	static const int rpmY[24] =
	{
	    180,158,139,122,108,96,
	    87,80,75,71,69,68,
	    68,69,71,75,80,87,
	    96,108,122,139,158,180
	};

    static uint16_t displayedRPM = 0U;
    static uint32_t lastUpdate = 0U;

    uint32_t now = HAL_GetTick();

    if (rpm > 12000U)
        rpm = 12000U;

    if (lastUpdate == 0U)
        lastUpdate = now;

    uint32_t elapsed = now - lastUpdate;

    if (elapsed > 50U)
        elapsed = 50U;

    lastUpdate = now;

    /* Smooth RPM movement */
    uint32_t maxStep = elapsed * 3U;

    if (maxStep < 1U)
        maxStep = 1U;

    if (displayedRPM < rpm)
    {
        uint32_t difference = rpm - displayedRPM;
        displayedRPM += (difference > maxStep) ?
                        maxStep : difference;
    }
    else if (displayedRPM > rpm)
    {
        uint32_t difference = displayedRPM - rpm;
        displayedRPM -= (difference > maxStep) ?
                        maxStep : difference;
    }

    uint32_t active =
        ((uint32_t)displayedRPM * 24U) / 12000U;

    if (active > 24U)
        active = 24U;

    /* Draw larger curved RPM segments */
    for (int i = 0; i < 24; i++)
    {
        uint16_t color;

        if ((uint32_t)i < active)
        {
            if (i >= 20)
                color = 0xF800;
            else if (i >= 16)
                color = 0xFFE0;
            else
                color = 0x07FF;
        }
        else
        {
            color = 0x2945;
        }

        DrawRect(fb,
                 rpmX[i] - 4,
                 rpmY[i],
                 8,
                 18,
                 color);
    }
}



static void UpdateGaugeNeedle(uint16_t *fb,
                              int cx, int cy,
                              int needlePosition)
{
    static const int vx[13] =
    {
        -707, -924, -1000, -924, -707, -383, 0,
         383,  707,  924,  1000,  924, 707
    };

    static const int vy[13] =
    {
         707,  383,  0, -383, -707, -924, -1000,
        -924, -707, -383, 0, 383, 707
    };

    if (needlePosition < 0) needlePosition = 0;
    if (needlePosition > 12) needlePosition = 12;

    /* Clear only the inner gauge face */
    FillCircle(fb, cx, cy, 86, 0x08A5);

    /* Redraw inner circle */
    DrawRing(fb, cx, cy, 90, 1, 0x39E7);

    /* Draw new needle */
    int needleX = cx + vx[needlePosition] * 82 / 1000;
    int needleY = cy + vy[needlePosition] * 82 / 1000;

    DrawLine(fb, cx, cy, needleX, needleY, 0xF800);
    DrawLine(fb, cx + 1, cy, needleX + 1, needleY, 0xF800);

    /* Draw centre hub */
    DrawRing(fb, cx, cy, 8, 3, 0xF800);
    DrawRing(fb, cx, cy, 3, 2, 0xFFFF);
}

void DrawGauge(uint16_t *fb, int cx, int cy, int rightGauge)
{
    static const int vx[13] =
    {
        -707,-924,-1000,-924,-707,-383,0,
         383,707,924,1000,924,707
    };

    static const int vy[13] =
    {
         707,383,0,-383,-707,-924,-1000,
        -924,-707,-383,0,383,707
    };

    /* Outer illuminated rings */
    DrawRing(fb, cx, cy, 150, 3, 0x07FF);
    DrawRing(fb, cx, cy, 143, 1, 0xFFFF);

    /* Inner decorative ring */
    DrawRing(fb, cx, cy, 112, 1, 0x39E7);

    /* Gauge tick marks */
    for (int i = 0; i < 12; i++)
    {
        for (int j = 0; j <= 4; j++)
        {
            int ux = vx[i] + (vx[i+1] - vx[i]) * j / 4;
            int uy = vy[i] + (vy[i+1] - vy[i]) * j / 4;

            int outerX = cx + ux * 137 / 1000;
            int outerY = cy + uy * 137 / 1000;

            int innerRadius = (j == 0) ? 119 : 128;

            int innerX = cx + ux * innerRadius / 1000;
            int innerY = cy + uy * innerRadius / 1000;

            uint16_t tickColor =
                (j == 0) ? 0x07FF : 0xFFFF;

            DrawLine(fb, innerX, innerY,
                     outerX, outerY, tickColor);
        }
    }

    /* Static needle for the first visual version */
    DrawLine(fb, cx, cy, cx - 30, cy - 103, 0xF800);
    DrawLine(fb, cx + 1, cy, cx - 29, cy - 103, 0xF800);

    /* Needle centre */
    DrawRing(fb, cx, cy, 10, 3, 0xF800);
    DrawRing(fb, cx, cy, 4, 2, 0xFFFF);

    /* Gauge identification */
    if (rightGauge)
    {
        DrawDigit(fb, cx - 12, cy + 35, 8, 0x07FF, 3);
    }
    else
    {
        DrawDigit(fb, cx - 12, cy + 35, 0, 0x07FF, 3);
    }
}
void DrawDashboardPanels(uint16_t *fb)
{
    /* Top status bar */
    DrawRect(fb, 20, 12, 760, 38, 0x10A3);

    DrawText(fb, 35, 25, "DIGI CLUSTER", 0xFFFF, 1);
    DrawText(fb, 310, 25, "CONNECTED", 0x07E0, 1);
    DrawText(fb, 650, 25, "2W MODE", 0x07FF, 1);

    /* Bottom information panels */
    DrawRect(fb, 20, 405, 235, 62, 0x10A3);
    DrawRect(fb, 282, 405, 235, 62, 0x10A3);
    DrawRect(fb, 544, 405, 236, 62, 0x10A3);

    /* Panel labels */
    DrawText(fb, 35, 414, "FUEL", 0x07FF, 1);
    DrawText(fb, 297, 414, "RANGE", 0x07FF, 1);
    DrawText(fb, 559, 414, "BATTERY", 0x07FF, 1);

    /* Initial simulated values */
    DrawText(fb, 35, 440, "LEVEL OK", 0xFFFF, 1);
    DrawText(fb, 297, 440, "150 KM", 0xFFFF, 1);
    DrawText(fb, 559, 440, "12 VOLT", 0xFFFF, 1);
}

/* =========================================================
 * SMART CLUSTER - VEHICLE SIMULATION AND DASHBOARD
 * ========================================================= */

#define VEHICLE_MODE_2W       2U
#define VEHICLE_MODE_4W       4U

#define SCREEN_VEHICLE_SELECT 0U
#define SCREEN_2W_HOME        1U
#define SCREEN_4W_HOME        2U
#define SCREEN_FUEL           3U
#define SCREEN_NAVIGATION     4U

static uint8_t currentScreen = SCREEN_VEHICLE_SELECT;
static uint8_t dashboardScreen = SCREEN_2W_HOME;

typedef struct
{
    /* Vehicle information */
    uint16_t speed;
    uint16_t rpm;
    uint8_t  fuel;
    uint16_t range;
    uint16_t battery;
    uint8_t  gear;

    /* Safety and warning states */
    uint8_t lowFuelAlert;
    uint8_t lowBatteryAlert;
    uint8_t seatbeltConnected;
    uint8_t seatbeltAlert;

    /* User controls */
    uint8_t touchLocked;
    uint8_t throttleActive;
    uint8_t brakeActive;
    /* Vehicle configuration */
    uint8_t vehicleMode;

} VehicleData;
static void UpdateNavigationPanel(uint16_t *fb,
                                  const VehicleData *v)
{
    static uint32_t lastUpdate = 0U;
    static uint32_t distance = 500U;
    static uint8_t turnState = 0U;

    uint32_t now = HAL_GetTick();

    if (lastUpdate == 0U)
        lastUpdate = now;

    uint32_t elapsed = now - lastUpdate;

    if (elapsed < 1000U)
        return;

    lastUpdate = now;

    /* Simulated distance reduction */
    if (v->speed > 0U)
    {
        uint32_t reduction =
            ((uint32_t)v->speed * elapsed) / 3600U;

        if (reduction < 1U)
            reduction = 1U;

        if (distance > reduction)
            distance -= reduction;
        else
        {
            distance = 500U;
            turnState++;

            if (turnState > 2U)
                turnState = 0U;
        }
    }

    /* Clear navigation panel interior */
    DrawRect(fb, 614, 194, 162, 157, 0x0861);

    DrawText(fb, 625, 200, "NAVIGATION", 0x07FF, 2);

    int direction = 0;
    const char *instruction = "STRAIGHT";

    if (turnState == 1U)
    {
        direction = 1;
        instruction = "TURN RIGHT";
    }
    else if (turnState == 2U)
    {
        direction = -1;
        instruction = "TURN LEFT";
    }

    DrawNavigationArrow(fb, direction, 0x07FF);

    DrawText(fb, 640, 295, instruction, 0xFFFF, 1);
    DrawNumber(fb, 665, 325, distance, 3, 0xFFE0, 2);
    DrawText(fb, 710, 325, "M", 0xFFE0, 2);
}


static void DrawNumber(uint16_t *fb, int x, int y,
                       uint32_t value, int digits,
                       uint16_t color, int scale)
{
    uint32_t divisor = 1;

    for (int i = 1; i < digits; i++)
        divisor *= 10;

    for (int i = 0; i < digits; i++)
    {
        int digit = (value / divisor) % 10;

        DrawDigit(fb, x, y, digit, color, scale);

        x += 6 * scale;
        divisor /= 10;
    }
}






static void UpdateDashboardValues(uint16_t *fb,
                                  const VehicleData *v)
{
	/* CENTRAL DIGITAL SPEED */
	DrawRect(fb, 205, 250, 245, 85, 0x0000);
	DrawNumber(fb, 235, 260, v->speed, 3, 0xFFFF, 10);

    /* LIVE RPM */
    DrawLiveRpmMarker(fb, v->rpm);

    /* GEAR PANEL */
    DrawRect(fb, 485, 255, 105, 105, 0x0000);
    DrawNumber(fb, 515, 270, v->gear, 1, 0xFFFF, 10);

    /* FUEL VALUE */
    DrawRect(fb, 45, 330, 125, 45, 0x0000);
    DrawNumber(fb, 55, 335, v->fuel, 2, 0xFFFF, 5);
    DrawText(fb, 115, 345, "%", 0xFFFF, 2);

    /* RANGE */
    DrawRect(fb, 275, 425, 130, 22, 0x0000);
    DrawNumber(fb, 300, 425, v->range, 3, 0xFFFF, 2);

    /* BATTERY */
    DrawRect(fb, 490, 425, 125, 22, 0x0000);
    DrawNumber(fb, 500, 425, v->battery / 10U, 2, 0xFFFF, 2);
    DrawText(fb, 535, 425, ".", 0xFFFF, 2);
    DrawNumber(fb, 545, 425, v->battery % 10U, 1, 0xFFFF, 2);
    DrawText(fb, 565, 425, "V", 0xFFFF, 2);

    /* LOCK STATUS */
    DrawRect(fb, 680, 425, 90, 22, 0x0000);

    if (v->touchLocked)
        DrawText(fb, 680, 425, "LOCK", 0xF800, 2);
    else
        DrawText(fb, 680, 425, "OPEN", 0x07E0, 2);
}

static void UpdateDashboardValues4W(uint16_t *fb,
                                    const VehicleData *v)
{
    int speedPosition = (v->speed * 12) / 180;
    int rpmPosition = (v->rpm * 12) / 12000;

    if (speedPosition > 12) speedPosition = 12;
    if (rpmPosition > 12) rpmPosition = 12;

    /* SPEED DIAL */
    UpdateGaugeNeedle(fb, 160, 220, speedPosition);
    DrawNumber(fb, 112, 190, v->speed, 3, 0xFFFF, 4);

    /* RPM DIAL */
    UpdateGaugeNeedle(fb, 640, 220, rpmPosition);
    DrawNumber(fb, 580, 190, v->rpm, 4, 0xFFFF, 3);
}


static void DrawGaugeLive(uint16_t *fb, int cx, int cy,
                          int needlePosition)
{
    static const int vx[13] =
    {
        -707, -924, -1000, -924, -707, -383, 0,
         383,  707,   924,  1000,  924, 707
    };

    static const int vy[13] =
    {
         707,  383, 0, -383, -707, -924, -1000,
        -924, -707, -383, 0, 383, 707
    };

    if (needlePosition < 0) needlePosition = 0;
    if (needlePosition > 12) needlePosition = 12;

    /* OUTER METALLIC BEZEL */
    DrawRing(fb, cx, cy, 126, 2, 0x7BEF);
    DrawRing(fb, cx, cy, 122, 2, 0xFFFF);

    /* CYAN ACCENT RING */
    DrawRing(fb, cx, cy, 116, 1, 0x07FF);

    /* INNER DEPTH RING */
    DrawRing(fb, cx, cy, 91, 1, 0x39E7);

    /* MINOR TICK MARKS */
    for (int i = 0; i < 12; i++)
    {
        for (int j = 1; j < 4; j++)
        {
            int ux = vx[i] + (vx[i + 1] - vx[i]) * j / 4;
            int uy = vy[i] + (vy[i + 1] - vy[i]) * j / 4;

            int x1 = cx + ux * 103 / 1000;
            int y1 = cy + uy * 103 / 1000;

            int x2 = cx + ux * 108 / 1000;
            int y2 = cy + uy * 108 / 1000;

            DrawLine(fb, x1, y1, x2, y2, 0x7BEF);
        }
    }

    /* MAJOR TICK MARKS */
    for (int i = 0; i < 13; i++)
    {
        int outerX = cx + vx[i] * 110 / 1000;
        int outerY = cy + vy[i] * 110 / 1000;

        int innerRadius = (i % 3 == 0) ? 94 : 99;

        int innerX = cx + vx[i] * innerRadius / 1000;
        int innerY = cy + vy[i] * innerRadius / 1000;

        uint16_t tickColor =
            (cx > 400 && i >= 10) ? 0xF800 :
            (i % 3 == 0) ? 0x07FF : 0xFFFF;

        DrawLine(fb, innerX, innerY,
                 outerX, outerY, tickColor);

        /* Slightly thicker major marks */
        if (i % 3 == 0)
        {
            DrawLine(fb, innerX + 1, innerY,
                     outerX + 1, outerY, tickColor);
        }
    }

    /* =================================================
       NUMERICAL INSTRUMENT SCALE
       ================================================= */

    static const char *speedLabels[7] =
    {
        "0", "30", "60", "90", "120", "150", "180"
    };

    static const char *rpmLabels[7] =
    {
        "0", "2", "4", "6", "8", "10", "12"
    };

    for (int k = 0; k < 7; k++)
    {
        int i = k * 2;

        const char *label;
        int textWidth;

        if (cx > 400)
        {
            label = rpmLabels[k];
            textWidth = (k >= 5) ? 12 : 6;
        }
        else
        {
            label = speedLabels[k];

            if (k == 0)
                textWidth = 6;
            else if (k <= 3)
                textWidth = 12;
            else
                textWidth = 18;
        }

        int labelX = cx + vx[i] * 132 / 1000
                        - textWidth / 2;

        int labelY = cy + vy[i] * 132 / 1000 - 3;

        DrawText(fb, labelX, labelY, label, 0xFFFF, 1);
    }

    /* NEEDLE POSITION */
    int needleX = cx + vx[needlePosition] * 82 / 1000;
    int needleY = cy + vy[needlePosition] * 82 / 1000;

    /* NEEDLE SHADOW */
    DrawLine(fb, cx + 2, cy + 2,
             needleX + 2, needleY + 2, 0x0000);

    /* MAIN RED NEEDLE */
    DrawLine(fb, cx, cy,
             needleX, needleY, 0xF800);

    DrawLine(fb, cx - 1, cy,
             needleX - 1, needleY, 0xF800);

    /* METALLIC CENTRAL HUB */
    DrawRing(fb, cx, cy, 11, 2, 0xFFFF);
    DrawRing(fb, cx, cy, 7, 2, 0xF800);
    DrawRing(fb, cx, cy, 3, 2, 0xFFFF);
}


static void UpdateVehicleSimulation(VehicleData *v)
{
    static uint32_t lastSpeedUpdate = 0U;
    static uint32_t lastRpmUpdate = 0U;
    static uint32_t lastFuelUpdate = 0U;

    uint32_t now = HAL_GetTick();
    uint16_t targetRPM = 1300U;

    /* AUTOMATIC ACCELERATION TO CRUISING SPEED */
    /* THROTTLE AND BRAKE SPEED CONTROL */
    if (lastSpeedUpdate == 0U)
        lastSpeedUpdate = now;

    if ((now - lastSpeedUpdate) >= 250U)
    {
        lastSpeedUpdate = now;

        if (v->brakeActive)
        {
            if (v->speed > 0U)
                v->speed--;
        }
        else if (v->throttleActive)
        {
            if (v->speed < 160U)
                v->speed++;
        }
        else if (v->speed < 80U)
        {
            /* Keep the existing automatic startup acceleration */
            v->speed++;
        }
    }
    /* GEAR SELECTION */
    if (v->speed < 15U)
        v->gear = 1U;
    else if (v->speed < 30U)
        v->gear = 2U;
    else if (v->speed < 48U)
        v->gear = 3U;
    else if (v->speed < 68U)
        v->gear = 4U;
    else
        v->gear = 5U;

    /* GEAR-DEPENDENT RPM */
    switch (v->gear)
    {
        case 1U:
            targetRPM = 1300U + (v->speed * 250U);
            break;

        case 2U:
            targetRPM = 2200U + ((v->speed - 15U) * 150U);
            break;

        case 3U:
            targetRPM = 2600U + ((v->speed - 30U) * 100U);
            break;

        case 4U:
            targetRPM = 3000U + ((v->speed - 48U) * 75U);
            break;

        default:
            targetRPM = 3200U + ((v->speed - 68U) * 60U);
            break;
    }

    if (targetRPM > 12000U)
        targetRPM = 12000U;

    /* SMOOTH RPM RESPONSE */
    if (lastRpmUpdate == 0U)
        lastRpmUpdate = now;

    if ((now - lastRpmUpdate) >= 40U)
    {
        lastRpmUpdate = now;

        if (v->rpm < targetRPM)
        {
            uint16_t difference = targetRPM - v->rpm;
            uint16_t step = (difference > 50U) ? 50U : difference;
            v->rpm += step;
        }
        else if (v->rpm > targetRPM)
        {
            uint16_t difference = v->rpm - targetRPM;
            uint16_t step = (difference > 50U) ? 50U : difference;
            v->rpm -= step;
        }
    }

    /* SIMULATED FUEL CONSUMPTION */
    if (lastFuelUpdate == 0U)
        lastFuelUpdate = now;

    if ((now - lastFuelUpdate) >= 180000U)
    {
        lastFuelUpdate = now;

        if (v->fuel > 0U)
            v->fuel--;
    }

    /* ESTIMATED RANGE */
    v->range = v->fuel * 2U;
}


static void UpdateSafetyStatus(VehicleData *v)
{
    /* LOW FUEL WARNING */
    if (v->fuel <= 15)
    {
        v->lowFuelAlert = 1;
    }
    else
    {
        v->lowFuelAlert = 0;
    }

    /* LOW BATTERY WARNING */
    if (v->battery < 115)
    {
        v->lowBatteryAlert = 1;
    }
    else
    {
        v->lowBatteryAlert = 0;
    }

    /* FOUR-WHEELER SEATBELT WARNING */
    if (v->vehicleMode == VEHICLE_MODE_4W &&
        v->seatbeltConnected == 0)
    {
        v->seatbeltAlert = 1;
    }
    else
    {
        v->seatbeltAlert = 0;
    }

    /*
     * TOUCH LOCK:
     * Applies to 2W mode only.
     * Actual touch filtering will be implemented later.
     */
    if (v->vehicleMode == VEHICLE_MODE_4W)
    {
        v->touchLocked = 0;
    }
}
static void DrawFuelScreen(uint16_t *fb, const VehicleData *v)
{
    /* Background */
    DrawRect(fb, 0, 0, 800, 480, 0x0861);

    /* Header */
    DrawRect(fb, 20, 12, 760, 48, 0x10A3);
    DrawText(fb, 40, 28, "FUEL DETAILS", 0xFFFF, 2);

    /* Fuel level */
    DrawText(fb, 80, 110, "FUEL LEVEL", 0x07FF, 2);
    DrawNumber(fb, 100, 155, v->fuel, 3, 0xFFFF, 5);
    DrawText(fb, 235, 170, "PERCENT", 0xFFFF, 2);

    /* Fuel bar */
    DrawRect(fb, 100, 235, 600, 24, 0x4208);
    DrawRect(fb, 100, 235, (v->fuel * 600U) / 100U, 24, 0x07E0);

    /* Estimated range */
    DrawText(fb, 100, 300, "ESTIMATED DISTANCE", 0x07FF, 2);
    DrawNumber(fb, 100, 345, v->range, 3, 0xFFFF, 4);
    DrawText(fb, 235, 355, "KM", 0xFFFF, 2);

    /* Fuel status */
    if (v->lowFuelAlert)
        DrawText(fb, 500, 170, "LOW FUEL", 0xF800, 2);
    else
        DrawText(fb, 500, 170, "NORMAL", 0x07E0, 2);

    /* Back button */
    DrawRect(fb, 30, 410, 150, 50, 0x10A3);
    DrawText(fb, 65, 428, "BACK", 0xFFFF, 2);
}
/* FULL-SCREEN NAVIGATION PAGE */
static void DrawNavigationScreen(uint16_t *fb)
{
    /* Background */
    DrawRect(fb, 0, 0, 800, 480, 0x0841);

    /* Header */
    DrawRect(fb, 0, 0, 800, 65, 0x10A3);
    DrawText(fb, 30, 22, "NAVIGATION", 0xFFFF, 3);
    DrawText(fb, 650, 25, "GPS", 0x07FF, 2);

    /* Map area */
    DrawRect(fb, 20, 80, 760, 320, 0x18E3);

    /* Sample road network */
    DrawLine(fb, 80, 330, 250, 250, 0x7BEF);
    DrawLine(fb, 250, 250, 390, 290, 0x7BEF);
    DrawLine(fb, 390, 290, 540, 170, 0x7BEF);
    DrawLine(fb, 540, 170, 720, 220, 0x7BEF);

    /* Highlighted sample route */
    DrawLine(fb, 100, 340, 250, 260, 0x07FF);
    DrawLine(fb, 250, 260, 390, 300, 0x07FF);
    DrawLine(fb, 390, 300, 540, 180, 0x07FF);
    DrawLine(fb, 540, 180, 690, 220, 0x07FF);

    /* Current vehicle position */
    FillCircle(fb, 100, 340, 9, 0x07E0);
    DrawRing(fb, 100, 340, 14, 2, 0xFFFF);

    /* Demo status - actual GPS not connected yet */
    DrawText(fb, 35, 420, "DEMO MAP - GPS NOT CONNECTED",
             0xFFE0, 2);

    /* Back button */
    DrawRect(fb, 650, 410, 130, 50, 0x10A3);
    DrawText(fb, 680, 428, "BACK", 0xFFFF, 2);
}

static void DrawSmartDashboard(uint16_t *fb,
                               const VehicleData *v)
{
	DrawClusterBackground(fb);
	UpdateDashboardValues(fb, v);
}

/* =========================================================
 * STARTUP VEHICLE SELECTION SCREEN
 * ========================================================= */

static void DrawVehicleSelectionScreen(uint16_t *fb)
{
    /* Background */
    DrawRect(fb, 0, 0, 800, 480, 0x0841);

    /* Header */
    DrawRect(fb, 0, 0, 800, 75, 0x10A3);
    DrawText(fb, 35, 22, "VEHICLE SYSTEM", 0xFFFF, 2);
    DrawText(fb, 35, 52, "WELCOME", 0x07FF, 1);

    /* Main heading */
    DrawText(fb, 245, 105, "SELECT VEHICLE", 0xFFFF, 3);

    /* 2W CARD */
    DrawRect(fb, 65, 165, 315, 260, 0x10A3);

    DrawLine(fb, 65, 165, 380, 165, 0x07FF);
    DrawLine(fb, 65, 165, 65, 425, 0x07FF);
    DrawLine(fb, 380, 165, 380, 425, 0x07FF);
    DrawLine(fb, 65, 425, 380, 425, 0x07FF);

    /* Motorcycle wheels */
    DrawRing(fb, 155, 275, 25, 4, 0xFFFF);
    DrawRing(fb, 285, 275, 25, 4, 0xFFFF);

    /* Motorcycle frame */
    DrawLine(fb, 155, 275, 205, 225, 0x07FF);
    DrawLine(fb, 205, 225, 245, 275, 0x07FF);
    DrawLine(fb, 155, 275, 245, 275, 0x07FF);
    DrawLine(fb, 205, 225, 230, 215, 0xFFFF);
    DrawLine(fb, 230, 215, 255, 225, 0xFFFF);

    /* Motorcycle handle and seat */
    DrawLine(fb, 255, 225, 270, 205, 0xFFFF);
    DrawLine(fb, 270, 205, 285, 205, 0xFFFF);
    DrawLine(fb, 180, 225, 205, 215, 0xFFFF);

    /* Motorcycle body */
    DrawLine(fb, 195, 235, 235, 235, 0xF800);
    DrawLine(fb, 195, 235, 185, 250, 0xF800);

    DrawText(fb, 145, 330, "2 WHEELER", 0xFFFF, 2);
    DrawText(fb, 155, 375, "SELECT", 0x07FF, 2);

    /* 4W CARD */
    DrawRect(fb, 420, 165, 315, 260, 0x10A3);

    DrawLine(fb, 420, 165, 735, 165, 0x7BEF);
    DrawLine(fb, 420, 165, 420, 425, 0x7BEF);
    DrawLine(fb, 735, 165, 735, 425, 0x7BEF);
    DrawLine(fb, 420, 425, 735, 425, 0x7BEF);

    /* Car wheels */
    DrawRing(fb, 500, 280, 23, 5, 0xFFFF);
    DrawRing(fb, 650, 280, 23, 5, 0xFFFF);

    /* Car body */
    DrawLine(fb, 475, 270, 490, 230, 0x07FF);
    DrawLine(fb, 490, 230, 545, 210, 0x07FF);
    DrawLine(fb, 545, 210, 615, 210, 0x07FF);
    DrawLine(fb, 615, 210, 650, 250, 0x07FF);
    DrawLine(fb, 650, 250, 675, 270, 0x07FF);
    DrawLine(fb, 475, 270, 675, 270, 0x07FF);

    /* Car windows */
    DrawLine(fb, 505, 235, 545, 218, 0xFFFF);
    DrawLine(fb, 545, 218, 610, 218, 0xFFFF);
    DrawLine(fb, 610, 218, 635, 250, 0xFFFF);
    DrawLine(fb, 505, 235, 505, 250, 0xFFFF);

    DrawText(fb, 500, 330, "4 WHEELER", 0xFFFF, 2);
    DrawText(fb, 525, 375, "SELECT", 0x07FF, 2);

    /* Footer */
    DrawText(fb, 255, 450, "TOUCH TO CONTINUE", 0x7BEF, 1);
}

/* =========================================================
 * 4-WHEELER OEM AUTOMOTIVE DASHBOARD
 * ========================================================= */

static void DrawDashboard4W(uint16_t *fb, const VehicleData *v)
{
    /* AUTOMOTIVE GRAPHITE BACKGROUND */
    DrawRect(fb, 0, 0, 800, 480, 0x0841);

    /* HEADER */
    DrawRect(fb, 15, 10, 770, 48, 0x18E3);
    DrawText(fb, 32, 25, "AUTO DRIVE", 0xFFFF, 2);
    DrawText(fb, 230, 25, "GPS", 0x07E0, 2);
    DrawText(fb, 330, 25, "BLE", 0x07E0, 2);
    DrawText(fb, 430, 25, "4W MODE", 0x07FF, 2);
    DrawText(fb, 650, 25, "HOME", 0xFFFF, 2);

    /* LEFT SPEED INSTRUMENT PANEL */
    DrawRect(fb, 25, 75, 270, 295, 0x10A3);
    DrawRing(fb, 160, 220, 125, 3, 0x7BEF);
    DrawRing(fb, 160, 220, 119, 2, 0xFFFF);

    DrawText(fb, 120, 100, "SPEED", 0x07FF, 2);
    DrawText(fb, 135, 325, "KMH", 0x07FF, 2);

    /* RIGHT RPM INSTRUMENT PANEL */
    DrawRect(fb, 505, 75, 270, 295, 0x10A3);
    DrawRing(fb, 640, 220, 125, 3, 0x7BEF);
    DrawRing(fb, 640, 220, 119, 2, 0xFFFF);

    DrawText(fb, 605, 100, "ENGINE", 0x07FF, 2);
    DrawText(fb, 615, 325, "RPM", 0x07FF, 2);

    /* CENTRAL NAVIGATION AREA */
    DrawRect(fb, 310, 75, 180, 295, 0x0000);
    DrawText(fb, 345, 88, "NAV", 0x07FF, 2);

    /* Perspective road */
    DrawLine(fb, 400, 355, 345, 145, 0x7BEF);
    DrawLine(fb, 400, 355, 455, 145, 0x7BEF);
    DrawLine(fb, 345, 145, 455, 145, 0x7BEF);

    /* Road centre markings */
    DrawRect(fb, 397, 155, 6, 28, 0xFFFF);
    DrawRect(fb, 397, 205, 6, 25, 0xFFFF);
    DrawRect(fb, 397, 250, 6, 20, 0xFFFF);
    DrawRect(fb, 397, 290, 6, 15, 0xFFFF);

    /* VEHICLE INFORMATION STRIP */
    DrawRect(fb, 20, 390, 760, 75, 0x18E3);

    /* FUEL */
    DrawFuelIcon(fb, 38, 407, 0x07FF);
    DrawText(fb, 75, 400, "FUEL", 0x07FF, 1);
    DrawNumber(fb, 75, 425, v->fuel, 2, 0xFFFF, 3);
    DrawText(fb, 115, 432, "%", 0xFFFF, 1);

    /* RANGE */
    DrawRangeIcon(fb, 205, 407, 0x07FF);
    DrawText(fb, 240, 400, "RANGE", 0x07FF, 1);
    DrawNumber(fb, 240, 425, v->range, 3, 0xFFFF, 3);

    /* BATTERY */
    DrawBatteryIcon(fb, 400, 407, 0x07FF);
    DrawText(fb, 435, 400, "BATTERY", 0x07FF, 1);
    DrawNumber(fb, 435, 425, v->battery / 10, 2, 0xFFFF, 3);
    DrawText(fb, 475, 432, "V", 0xFFFF, 1);

    /* SEATBELT STATUS */
    DrawText(fb, 575, 400, "SEATBELT", 0x07FF, 1);

    if (v->seatbeltConnected)
    {
        DrawText(fb, 575, 430, "CONNECTED", 0x07E0, 1);
    }
    else
    {
        DrawText(fb, 575, 430, "WARNING", 0xF800, 1);
    }

    /* LOW FUEL WARNING */
    if (v->lowFuelAlert)
    {
        DrawRect(fb, 330, 60, 140, 20, 0xF800);
        DrawText(fb, 345, 66, "LOW FUEL", 0xFFFF, 1);
    }

    /* SPEED AND RPM INITIAL READINGS */
    DrawNumber(fb, 112, 190, v->speed, 3, 0xFFFF, 4);
    DrawNumber(fb, 580, 190, v->rpm, 4, 0xFFFF, 3);

    /* INITIAL GAUGE NEEDLES */
    DrawGaugeLive(fb, 160, 220, (v->speed * 12) / 180);
    DrawGaugeLive(fb, 640, 220, (v->rpm * 12) / 12000);
}

/* =========================================================
 * SHARED ANIMATED NAVIGATION ROAD
 * ========================================================= */

static void UpdateNavigationAnimation(uint16_t *fb,
                                      const VehicleData *v)
{
    static uint32_t lastUpdate = 0;
    static uint32_t lastTurnChange = 0;
    static uint16_t roadOffset = 0;
    static uint8_t turnState = 0;

    uint32_t now = HAL_GetTick();

    /* Refresh animation approximately every 40 ms */
    if ((now - lastUpdate) < 40U)
        return;

    uint32_t elapsed = now - lastUpdate;
    lastUpdate = now;

    /* Select road viewport according to vehicle */
    int x, y, width, height, center;

    if (v->vehicleMode == VEHICLE_MODE_2W)
    {
        x = 365;
        y = 175;
        width = 205;
        height = 200;
    }
    else
    {
        x = 310;
        y = 75;
        width = 180;
        height = 295;
    }

    center = x + width / 2;

    /* Simulated turn cycle: straight, left, straight, right */
    if ((now - lastTurnChange) >= 5000U)
    {
        lastTurnChange = now;
        turnState++;

        if (turnState > 3U)
            turnState = 0U;
    }

    int turnDirection = 0;

    if (turnState == 1U)
        turnDirection = -1;
    else if (turnState == 3U)
        turnDirection = 1;

    /* Road markings move according to vehicle speed */
    if (v->speed > 0U)
    {
        roadOffset += (uint16_t)
            ((v->speed * elapsed) / 250U + 1U);

        roadOffset %= 60U;
    }

    /* Clear only the navigation viewport */
    /* Preserve the motorcycle background beneath navigation */
    /* Restore the original background in the navigation region */
    if (v->vehicleMode == VEHICLE_MODE_2W)
    {
        for (uint32_t py = y; py < (uint32_t)(y + height); py++)
        {
            uint32_t sy = (py * MOTO_ROAD_HEIGHT) / 480U;

            for (uint32_t px = x; px < (uint32_t)(x + width); px++)
            {
                uint32_t sx = (px * MOTO_ROAD_WIDTH) / 800U;

                fb[py * 800U + px] =
                    moto_road_background[sy * MOTO_ROAD_WIDTH + sx];
            }
        }
    }
    else
    {
        DrawRect(fb, x, y, width, height, 0x0000);
    }
    /* Navigation heading */
    DrawText(fb, x + 12, y + 12, "NAVIGATION", 0x07FF, 1);

    /* Road perspective */
    int topY = y + 65;
    int bottomY = y + height - 15;

    int topCenter = center + (turnDirection * 12);
    int bottomCenter = center - (turnDirection * 28);

    int topHalfWidth = width / 7;
    int bottomHalfWidth = width / 2 - 12;

    int leftTop = topCenter - topHalfWidth;
    int rightTop = topCenter + topHalfWidth;

    int leftBottom = bottomCenter - bottomHalfWidth;
    int rightBottom = bottomCenter + bottomHalfWidth;

    /* Road surface boundaries */
    DrawLine(fb, leftTop, topY,
             leftBottom, bottomY, 0x7BEF);

    DrawLine(fb, rightTop, topY,
             rightBottom, bottomY, 0x7BEF);

    /* Road centre markings */
    for (int i = 0; i < 5; i++)
    {
        int markPosition = (i * 60 + roadOffset) % 300;

        int markY = topY + 15 + markPosition * 2 / 3;

        if (markY < bottomY - 10)
        {
            int progress = markY - topY;
            int markX = topCenter +
                (bottomCenter - topCenter) * progress /
                (bottomY - topY);

            int markLength = 5 + progress / 12;

            DrawRect(fb, markX - 2, markY,
                     4, markLength, 0xFFFF);
        }
    }

    /* Turn indication */
    if (turnDirection < 0)
    {
        DrawText(fb, x + 12, y + 35, "LEFT", 0xF59E, 1);

        DrawLine(fb, center + 20, y + 45,
                 center - 5, y + 45, 0xF59E);

        DrawLine(fb, center - 5, y + 45,
                 center + 5, y + 35, 0xF59E);

        DrawText(fb, x + 12, y + height - 25,
                 "120M", 0xFFFF, 1);
    }
    else if (turnDirection > 0)
    {
        DrawText(fb, x + 12, y + 35, "RIGHT", 0xF59E, 1);

        DrawLine(fb, center - 20, y + 45,
                 center + 5, y + 45, 0xF59E);

        DrawLine(fb, center + 5, y + 45,
                 center - 5, y + 35, 0xF59E);

        DrawText(fb, x + 12, y + height - 25,
                 "120M", 0xFFFF, 1);
    }
    else
    {
        DrawText(fb, x + 12, y + 35, "STRAIGHT", 0x07E0, 1);
    }
}

static void DrawActiveDashboard(uint16_t *fb,
                                const VehicleData *v)
{
    if (v->vehicleMode == VEHICLE_MODE_4W)
    {
        DrawDashboard4W(fb, v);
    }
    else
    {
        DrawSmartDashboard(fb, v);
    }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  volatile int32_t psram_status = -99;
  SystemClock_Config();
  psram_status = BSP_XSPI_RAM_Init(0);
 // int32_t mapped_status = BSP_XSPI_RAM_EnableMemoryMappedMode(0);
  uint8_t tx[4] = {0x11, 0x22, 0x33, 0x44};
  uint8_t rx[4] = {0};
  int32_t write_status;
  int32_t read_status;
  write_status = BSP_XSPI_RAM_Write(0, tx, 0, 4);

  read_status = BSP_XSPI_RAM_Read(0, rx, 0, 4);
  volatile int32_t mapped_status = BSP_XSPI_RAM_EnableMemoryMappedMode(0);
  uint16_t *framebuffer = (uint16_t *)XSPI1_BASE;
  /* Initial simulated vehicle values */
  VehicleData vehicleData =
  {
      .speed = 0,
      .rpm = 900,
      .fuel = 75,
      .range = 150,
      .battery = 126,
      .gear = 1,

      .lowFuelAlert = 0,
      .lowBatteryAlert = 0,
      .seatbeltConnected = 0,
      .seatbeltAlert = 0,
      .touchLocked = 0,
      .throttleActive = 0,
      .brakeActive = 0,
      .vehicleMode = VEHICLE_MODE_2W
  };

  /* Draw initial dashboard */
  /* Show vehicle selection at every startup */
  DrawVehicleSelectionScreen(framebuffer);

  /* Configure the system clock */


  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  	 MX_GPIO_Init();
  	 MX_LTDC_Init();
  	/* TOUCHSCREEN INITIALIZATION */
  	TS_Init_t ts_init = {0};

  	ts_init.Width = 800;
  	ts_init.Height = 480;
  	ts_init.Orientation = TS_SWAP_NONE;
  	ts_init.Accuracy = 5;

  	int32_t touch_status = BSP_TS_Init(0, &ts_init);
  	TS_State_t ts_state = {0};
  	uint8_t touchPrevious = 0;
  	uint32_t touchDebounceTick = 0;
  	uint8_t previousScreen = SCREEN_VEHICLE_SELECT;
  /* USER CODE BEGIN 2 */
  BSP_LED_Init(LED2);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
      BSP_TS_GetState(0, &ts_state);
      /* Release virtual controls when the finger is lifted */
      if (!ts_state.TouchDetected)
      {
          vehicleData.throttleActive = 0U;
          vehicleData.brakeActive = 0U;
      }
      if (ts_state.TouchDetected && !touchPrevious)
      {
          if ((HAL_GetTick() - touchDebounceTick) > 300)
          {
              touchDebounceTick = HAL_GetTick();

              /* STARTUP VEHICLE SELECTION */
              if (currentScreen == SCREEN_VEHICLE_SELECT)
              {
                  /* 2-WHEELER CARD */
                  if ((ts_state.TouchX >= 65U) &&
                      (ts_state.TouchX <= 380U) &&
                      (ts_state.TouchY >= 165U) &&
                      (ts_state.TouchY <= 425U))
                  {
                      vehicleData.vehicleMode = VEHICLE_MODE_2W;
                      dashboardScreen = SCREEN_2W_HOME;
                      currentScreen = SCREEN_2W_HOME;
                  }

                  /* 4-WHEELER CARD */
                  else if ((ts_state.TouchX >= 420U) &&
                           (ts_state.TouchX <= 735U) &&
                           (ts_state.TouchY >= 165U) &&
                           (ts_state.TouchY <= 425U))
                  {
                      vehicleData.vehicleMode = VEHICLE_MODE_4W;
                      dashboardScreen = SCREEN_4W_HOME;
                      currentScreen = SCREEN_4W_HOME;
                  }
              }

              else if ((currentScreen == SCREEN_2W_HOME) ||
                       (currentScreen == SCREEN_4W_HOME))
              {
                  /* 2W LOCK CONTROL */
            	  if (currentScreen == SCREEN_2W_HOME)
            	  {
            	      /* LOCK / UNLOCK */
            	      if ((ts_state.TouchX >= 715U) &&
            	          (ts_state.TouchX <= 780U) &&
            	          (ts_state.TouchY >= 380U) &&
            	          (ts_state.TouchY <= 465U))
            	      {
            	          vehicleData.touchLocked =
            	              !vehicleData.touchLocked;

            	          DrawSmartDashboard(framebuffer, &vehicleData);
            	      }
            	      else if (vehicleData.touchLocked)
            	      {
            	          /* Ignore all other touch input */
            	      }

            	      /* VIRTUAL THROTTLE BUTTON */
            	      else if ((ts_state.TouchX >= 25U) &&
            	               (ts_state.TouchX <= 130U) &&
            	               (ts_state.TouchY >= 85U) &&
            	               (ts_state.TouchY <= 150U))
            	      {
            	          vehicleData.throttleActive = 1U;
            	          vehicleData.brakeActive = 0U;
            	      }

            	      /* VIRTUAL BRAKE BUTTON */
            	      else if ((ts_state.TouchX >= 670U) &&
            	               (ts_state.TouchX <= 775U) &&
            	               (ts_state.TouchY >= 85U) &&
            	               (ts_state.TouchY <= 150U))
            	      {
            	          vehicleData.brakeActive = 1U;
            	          vehicleData.throttleActive = 0U;
            	      }
            	      /* OPEN FULL-SCREEN NAVIGATION */
            	      else if ((ts_state.TouchX >= 610U) &&
            	               (ts_state.TouchX <= 780U) &&
            	               (ts_state.TouchY >= 190U) &&
            	               (ts_state.TouchY <= 355U))
            	      {
            	          currentScreen = SCREEN_NAVIGATION;
            	      }

            	      /* HOME - top right */
            	      else if ((ts_state.TouchX >= 610U) &&
            	               (ts_state.TouchX <= 780U) &&
            	               (ts_state.TouchY >= 10U) &&
            	               (ts_state.TouchY <= 60U))
            	      {
            	          currentScreen = SCREEN_VEHICLE_SELECT;
            	      }
            	      /* FUEL CARD - bottom */
            	      else if ((ts_state.TouchX >= 165U) &&
            	               (ts_state.TouchX <= 355U) &&
            	               (ts_state.TouchY >= 380U) &&
            	               (ts_state.TouchY <= 465U))
            	      {
            	          currentScreen = SCREEN_FUEL;
            	      }
            	  }
                  else
                  {
                      /* 4W HOME control */
                      if ((ts_state.TouchY >= 12U) &&
                          (ts_state.TouchY <= 55U) &&
                          (ts_state.TouchX >= 640U) &&
                          (ts_state.TouchX <= 780U))
                      {
                          currentScreen = SCREEN_VEHICLE_SELECT;
                      }
                      else if ((ts_state.TouchX >= 90U) &&
                               (ts_state.TouchX <= 200U) &&
                               (ts_state.TouchY >= 390U) &&
                               (ts_state.TouchY <= 460U))
                      {
                          currentScreen = SCREEN_FUEL;
                      }
                  }
              }
              /* NAVIGATION SCREEN BACK BUTTON */
              else if (currentScreen == SCREEN_NAVIGATION)
              {
                  if ((ts_state.TouchX >= 650U) &&
                      (ts_state.TouchX <= 780U) &&
                      (ts_state.TouchY >= 410U) &&
                      (ts_state.TouchY <= 460U))
                  {
                      currentScreen = dashboardScreen;
                  }
              }
              /* FUEL SCREEN BACK BUTTON */
              else if (currentScreen == SCREEN_FUEL)
              {
                  if ((ts_state.TouchX >= 30U) &&
                      (ts_state.TouchX <= 180U) &&
                      (ts_state.TouchY >= 410U) &&
                      (ts_state.TouchY <= 460U))
                  {
                      currentScreen = dashboardScreen;
                  }
              }
          }
      }

      touchPrevious = (ts_state.TouchDetected != 0);

      UpdateVehicleSimulation(&vehicleData);
      UpdateSafetyStatus(&vehicleData);

      /* Draw only when the selected screen changes */
      /* Draw only when the selected screen changes */
      if (currentScreen != previousScreen)
      {
          if (currentScreen == SCREEN_VEHICLE_SELECT)
          {
              DrawVehicleSelectionScreen(framebuffer);
          }
          else if (currentScreen == SCREEN_FUEL)
          {
              DrawFuelScreen(framebuffer, &vehicleData);
          }
          else if (currentScreen == SCREEN_NAVIGATION)
          {
              DrawNavigationScreen(framebuffer);
          }
          else if ((currentScreen == SCREEN_2W_HOME) ||
                   (currentScreen == SCREEN_4W_HOME))
          {
        	  DrawActiveDashboard(framebuffer, &vehicleData);
          }

          previousScreen = currentScreen;
      }

      /* Update live gauges according to selected vehicle */
      if (currentScreen == SCREEN_2W_HOME) {
          UpdateDashboardValues(framebuffer, &vehicleData);
          UpdateNavigationPanel(framebuffer, &vehicleData);
      }
      else if (currentScreen == SCREEN_4W_HOME)
      {
          UpdateDashboardValues4W(framebuffer, &vehicleData);
      }
      /* Update animated navigation road */
      /* Navigation animation temporarily disabled
       * until the redesigned dashboard renderer is ready.
       */

      HAL_Delay(20);
  }
  /* USER CODE END 3 */
}
/* USER CODE BEGIN CLK 1 */

/*         The system Clock is configured as follows :
              CPU Clock source               = IC1_CK
              System bus Clock source        = IC2_IC6_IC11_CK
              CPUCLK (sysa_ck) (Hz)          = 600000000
              SYSCLK AXI (sysb_ck) (Hz)      = 400000000
              SYSCLK NPU (sysc_ck) (Hz)      = 300000000
              SYSCLK AXISRAM3/4/5/6 (sysd_ck) (Hz) = 400000000
              HCLKx(Hz)                      = 200000000
              PCLKx(Hz)                      = 200000000
              AHB Prescaler                  = 2
              APB1 Prescaler                 = 1
              APB2 Prescaler                 = 1
              APB4 Prescaler                 = 1
              APB5 Prescaler                 = 1
              PLL1 State                     = ON
              PLL1 clock source              = HSI
              PLL1 M                         = 4
              PLL1 N                         = 75
              PLL1 P1                        = 1
              PLL1 P2                        = 1
              PLL1 FRACN                     = 0
              PLL2 State                     = BYPASS
              PLL2 clock source              = HSI
              PLL3 State                     = BYPASS
              PLL3 clock source              = HSI
              PLL4 State                     = BYPASS
              PLL4 clock source              = HSI
*/
/* USER CODE END CLK 1 */

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the System Power Supply
  */
  if (HAL_PWREx_ConfigSupply(PWR_EXTERNAL_SOURCE_SUPPLY) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /* Enable HSI */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL1.PLLState = RCC_PLL_NONE;
  RCC_OscInitStruct.PLL2.PLLState = RCC_PLL_NONE;
  RCC_OscInitStruct.PLL3.PLLState = RCC_PLL_NONE;
  RCC_OscInitStruct.PLL4.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Get current CPU/System buses clocks configuration and if necessary switch
 to intermediate HSI clock to ensure target clock can be set
  */
  HAL_RCC_GetClockConfig(&RCC_ClkInitStruct);
  if ((RCC_ClkInitStruct.CPUCLKSource == RCC_CPUCLKSOURCE_IC1) ||
     (RCC_ClkInitStruct.SYSCLKSource == RCC_SYSCLKSOURCE_IC2_IC6_IC11))
  {
    RCC_ClkInitStruct.ClockType = (RCC_CLOCKTYPE_CPUCLK | RCC_CLOCKTYPE_SYSCLK);
    RCC_ClkInitStruct.CPUCLKSource = RCC_CPUCLKSOURCE_HSI;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct) != HAL_OK)
    {
      /* Initialization Error */
      Error_Handler();
    }
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_NONE;
  RCC_OscInitStruct.PLL1.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL1.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL1.PLLM = 4;
  RCC_OscInitStruct.PLL1.PLLN = 75;
  RCC_OscInitStruct.PLL1.PLLFractional = 0;
  RCC_OscInitStruct.PLL1.PLLP1 = 1;
  RCC_OscInitStruct.PLL1.PLLP2 = 1;
  RCC_OscInitStruct.PLL2.PLLState = RCC_PLL_NONE;
  RCC_OscInitStruct.PLL3.PLLState = RCC_PLL_NONE;
  RCC_OscInitStruct.PLL4.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL4.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL4.PLLM = 1;
  RCC_OscInitStruct.PLL4.PLLN = 25;
  RCC_OscInitStruct.PLL4.PLLFractional = 0;
  RCC_OscInitStruct.PLL4.PLLP1 = 1;
  RCC_OscInitStruct.PLL4.PLLP2 = 1;

  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_CPUCLK|RCC_CLOCKTYPE_HCLK
                              |RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1
                              |RCC_CLOCKTYPE_PCLK2|RCC_CLOCKTYPE_PCLK5
                              |RCC_CLOCKTYPE_PCLK4;
  RCC_ClkInitStruct.CPUCLKSource = RCC_CPUCLKSOURCE_IC1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_IC2_IC6_IC11;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV1;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV1;
  RCC_ClkInitStruct.APB5CLKDivider = RCC_APB5_DIV1;
  RCC_ClkInitStruct.IC1Selection.ClockSelection = RCC_ICCLKSOURCE_PLL1;
  RCC_ClkInitStruct.IC1Selection.ClockDivider = 2;
  RCC_ClkInitStruct.IC2Selection.ClockSelection = RCC_ICCLKSOURCE_PLL1;
  RCC_ClkInitStruct.IC2Selection.ClockDivider = 3;
  RCC_ClkInitStruct.IC6Selection.ClockSelection = RCC_ICCLKSOURCE_PLL1;
  RCC_ClkInitStruct.IC6Selection.ClockDivider = 4;
  RCC_ClkInitStruct.IC11Selection.ClockSelection = RCC_ICCLKSOURCE_PLL1;
  RCC_ClkInitStruct.IC11Selection.ClockDivider = 3;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief LTDC Initialization Function
  * @param None
  * @retval None
  */
static void MX_LTDC_Init(void)
{

  /* USER CODE BEGIN LTDC_Init 0 */

  /* USER CODE END LTDC_Init 0 */

  LTDC_LayerCfgTypeDef pLayerCfg = {0};

  /* USER CODE BEGIN LTDC_Init 1 */

  /* USER CODE END LTDC_Init 1 */
  hltdc.Instance = LTDC;
  hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
  hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
  hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
  hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
  hltdc.Init.HorizontalSync = 4;
  hltdc.Init.VerticalSync = 4;
  hltdc.Init.AccumulatedHBP = 12;
  hltdc.Init.AccumulatedVBP = 12;
  hltdc.Init.AccumulatedActiveW = 812;
  hltdc.Init.AccumulatedActiveH = 492;
  hltdc.Init.TotalWidth = 820;
  hltdc.Init.TotalHeigh = 500;
  hltdc.Init.Backcolor.Blue = 0;
  hltdc.Init.Backcolor.Green = 0;
  hltdc.Init.Backcolor.Red = 0;
  if (HAL_LTDC_Init(&hltdc) != HAL_OK)
  {
    Error_Handler();
  }
  pLayerCfg.WindowX0 = 0;
  pLayerCfg.WindowX1 = 800;
  pLayerCfg.WindowY0 = 0;
  pLayerCfg.WindowY1 = 480;
  pLayerCfg.PixelFormat = LTDC_PIXEL_FORMAT_RGB565;
  pLayerCfg.Alpha = 255;
  pLayerCfg.Alpha0 = 0;
  pLayerCfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
  pLayerCfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
  pLayerCfg.FBStartAdress = XSPI1_BASE;
  pLayerCfg.ImageWidth = 800;
  pLayerCfg.ImageHeight = 480;
  pLayerCfg.Backcolor.Blue = 255;
  pLayerCfg.Backcolor.Green = 0;
  pLayerCfg.Backcolor.Red = 0;
  if (HAL_LTDC_ConfigLayer(&hltdc, &pLayerCfg, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LTDC_Init 2 */
  RIMC_MasterConfig_t RIMC_master = {0};
  RIMC_master.MasterCID = RIF_CID_1;
  RIMC_master.SecPriv = RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV;
  HAL_RIF_RIMC_ConfigMasterAttributes(RIF_MASTER_INDEX_LTDC1 , &RIMC_master);

  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_LTDCL1 , RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);
  /* USER CODE END LTDC_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOQ_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOQ, LCD_BL_CTRL_Pin|LCD_ONOFF_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : LCD_BL_CTRL_Pin LCD_ONOFF_Pin */
  GPIO_InitStruct.Pin = LCD_BL_CTRL_Pin|LCD_ONOFF_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOQ, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  None
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */

   /* Turn On the Red Led */
   BSP_LED_On(LED2);

  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

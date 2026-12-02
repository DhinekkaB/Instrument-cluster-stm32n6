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
#include "../Assets/vehicle_2w.h"
#include "../Assets/vehicle_4w.h"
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

static uint8_t clusterStatusForceRedraw = 1U;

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

static void FillGradientCircle(uint16_t *fb,
                               int cx, int cy, int radius);

static void DrawGaugeLive(uint16_t *fb,
                          int cx, int cy,
                          int needlePosition);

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
/* Draw RGB565 image into framebuffer */
static void DrawRGB565Image(uint16_t *fb,
                            int x, int y,
                            int width, int height,
                            const uint16_t *image)
{
    for (int iy = 0; iy < height; iy++)
    {
        for (int ix = 0; ix < width; ix++)
        {
            int px = x + ix;
            int py = y + iy;

            if (px >= 0 && px < 800 &&
                py >= 0 && py < 480)
            {
                fb[py * 800 + px] =
                    image[iy * width + ix];
            }
        }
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
static void DrawTemperatureIcon(uint16_t *fb, int x, int y)
{
    uint16_t white = 0xFFFF;

    DrawRect(fb, x + 7, y, 7, 24, white);
    DrawRect(fb, x + 9, y + 3, 3, 16, 0x0000);
    DrawRing(fb, x + 10, y + 25, 7, 3, white);

    DrawLine(fb, x + 19, y + 6, x + 25, y + 6, white);
    DrawLine(fb, x + 19, y + 13, x + 25, y + 13, white);
}

static void DrawFuelPumpIcon(uint16_t *fb, int x, int y)
{
    uint16_t white = 0xFFFF;

    DrawRect(fb, x, y, 17, 25, white);
    DrawRect(fb, x + 3, y + 4, 11, 8, 0x0000);

    DrawLine(fb, x + 17, y + 5, x + 23, y + 11, white);
    DrawLine(fb, x + 23, y + 11, x + 23, y + 23, white);
    DrawLine(fb, x + 23, y + 23, x + 19, y + 23, white);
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
static void DrawThickLine(uint16_t *fb,
                          int x0, int y0,
                          int x1, int y1,
                          uint16_t color,
                          int thickness)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);

    if (dx >= dy)
    {
        for (int i = -thickness / 2; i <= thickness / 2; i++)
            DrawLine(fb, x0, y0 + i, x1, y1 + i, color);
    }
    else
    {
        for (int i = -thickness / 2; i <= thickness / 2; i++)
            DrawLine(fb, x0 + i, y0, x1 + i, y1, color);
    }
}



static void DrawNavigationArrow(uint16_t *fb,
                                int direction,
                                uint16_t color)
{
    /* RIGHT TURN */
    if (direction > 0)
    {
        DrawRect(fb, 650, 248, 13, 38, color);
        DrawRect(fb, 650, 235, 65, 13, color);

        /* Solid arrowhead */
        for (int row = 0; row < 42; row++)
        {
            int half = (row <= 21) ? row : 42 - row;
            DrawRect(fb, 710, 225 + row,
                     half, 1, color);
        }
    }
    /* LEFT TURN */
    else if (direction < 0)
    {
        DrawRect(fb, 725, 248, 13, 38, color);
        DrawRect(fb, 673, 235, 65, 13, color);

        for (int row = 0; row < 42; row++)
        {
            int half = (row <= 21) ? row : 42 - row;
            DrawRect(fb, 668 - half, 225 + row,
                     half, 1, color);
        }
    }
    /* STRAIGHT */
    else
    {
        DrawRect(fb, 685, 245, 13, 42, color);

        for (int row = 0; row < 28; row++)
        {
            int half = row;
            DrawRect(fb, 691 - half, 217 + row,
                     (2 * half) + 1, 1, color);
        }
    }
}

/* =========================================================
 * PREMIUM MOTORCYCLE DASHBOARD FRAME AND STATUS ICONS
 * ========================================================= */


static void DrawClusterFrame(uint16_t *fb)
{
    uint16_t cyan = 0x07FF;
    uint16_t dimCyan = 0x3186;

    /* Inset frame: keep clear of the LCD edges */
    DrawLine(fb, 32, 14, 768, 14, cyan);
    DrawLine(fb, 14, 32, 14, 448, cyan);
    DrawLine(fb, 32, 465, 768, 465, cyan);
    DrawLine(fb, 785, 32, 785, 448, cyan);

    /* Beveled corners */
    DrawLine(fb, 14, 32, 32, 14, cyan);
    DrawLine(fb, 768, 14, 785, 32, cyan);
    DrawLine(fb, 14, 448, 32, 465, cyan);
    DrawLine(fb, 768, 465, 785, 448, cyan);

    /* Inner top accent */
    DrawLine(fb, 28, 76, 772, 76, dimCyan);
}


/* Green turn indicator arrow */

static void DrawTurnArrow(uint16_t *fb, int x, int y,
                          uint8_t right, uint16_t color)
{
    /* Strong horizontal body */
    if (right)
        DrawRect(fb, x + 5, y + 12, 27, 9, color);
    else
        DrawRect(fb, x + 13, y + 12, 27, 9, color);

    /* Solid arrowhead */
    for (int row = 0; row < 33; row++)
    {
        int half = 16 - abs(16 - row);

        if (right)
            DrawRect(fb, x + 30, y + row,
                     half + 1, 1, color);
        else
            DrawRect(fb, x + 14 - half, y + row,
                     half + 1, 1, color);
    }
}

static void DrawHighBeamIcon(uint16_t *fb, int x, int y)
{
    uint16_t blue = 0x001F;

    /* Headlamp body */
    DrawLine(fb, x + 25, y + 3, x + 35, y + 9, blue);
    DrawLine(fb, x + 35, y + 9, x + 35, y + 23, blue);
    DrawLine(fb, x + 35, y + 23, x + 25, y + 29, blue);
    DrawLine(fb, x + 25, y + 29, x + 25, y + 3, blue);

    /* Light rays */
    for (int i = 0; i < 4; i++)
    {
        int yy = y + 5 + i * 7;
        DrawThickLine(fb, x, yy, x + 19, yy, blue, 3);
    }
}

static void DrawEngineWarningIcon(uint16_t *fb, int x, int y)
{
    uint16_t amber = 0xFD20;

    /* Engine outline */
    DrawThickLine(fb, x + 8, y + 8, x + 28, y + 8, amber, 3);
    DrawThickLine(fb, x + 28, y + 8, x + 34, y + 14, amber, 3);
    DrawThickLine(fb, x + 34, y + 14, x + 34, y + 25, amber, 3);
    DrawThickLine(fb, x + 34, y + 25, x + 8, y + 25, amber, 3);
    DrawThickLine(fb, x + 8, y + 25, x + 8, y + 8, amber, 3);

    /* Engine connectors */
    DrawThickLine(fb, x + 13, y + 8, x + 13, y + 2, amber, 3);
    DrawThickLine(fb, x + 24, y + 8, x + 24, y + 2, amber, 3);
    DrawThickLine(fb, x + 8, y + 14, x + 2, y + 14, amber, 3);
    DrawThickLine(fb, x + 34, y + 18, x + 40, y + 18, amber, 3);
}

static void DrawABSIcon(uint16_t *fb, int x, int y)
{
    uint16_t amber = 0xFD20;

    DrawRing(fb, x + 20, y + 16, 16, 2, amber);
    DrawText(fb, x + 9, y + 12, "ABS", amber, 1);
}

/* Dynamic top indicator bar */


static void UpdateClusterStatusBar(uint16_t *fb,
                                   uint8_t left,
                                   uint8_t right,
                                   uint8_t beam,
                                   uint8_t engine,
                                   uint8_t abs)
{
    static uint32_t lastPhase = 0xFFFFFFFFU;
    static uint8_t oldLeft = 255U;
    static uint8_t oldRight = 255U;
    static uint8_t oldBeam = 255U;
    static uint8_t oldEngine = 255U;
    static uint8_t oldABS = 255U;

    uint32_t phase = ((left || right) != 0U)
                   ? ((HAL_GetTick() / 500U) & 1U)
                   : 0U;

    if (clusterStatusForceRedraw == 0U &&
        phase == lastPhase &&
        left == oldLeft &&
        right == oldRight &&
        beam == oldBeam &&
        engine == oldEngine &&
        abs == oldABS)
    {
        return;
    }

    clusterStatusForceRedraw = 0U;

    lastPhase = phase;
    oldLeft = left;
    oldRight = right;
    oldBeam = beam;
    oldEngine = engine;
    oldABS = abs;

    /* Clear complete left and right turn-indicator areas */
    DrawRect(fb, 215, 15, 55, 45, 0x0861);
    DrawRect(fb, 570, 15, 55, 45, 0x0861);
    /* Restore the top frame line */
    DrawLine(fb, 32, 14, 768, 14, 0x07FF);

    /* Turn indicators blink only when activated */
    if (phase == 0U)
    {
        if (left)
            DrawTurnArrow(fb, 220, 18, 0U, 0x07E0);

        if (right)
            DrawTurnArrow(fb, 575, 18, 1U, 0x07E0);
    }

    if (beam)
        DrawHighBeamIcon(fb, 305, 17);

    if (engine)
        DrawEngineWarningIcon(fb, 405, 17);

    if (abs)
        DrawABSIcon(fb, 505, 17);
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

    /* PREMIUM TOP HEADER */
    DrawRect(fb, 0, 0, 800, 65, 0x0861);
    DrawLine(fb, 20, 65, 780, 65, 0x07FF);

    /* HEADER CONTENT - BETTER VERTICAL ALIGNMENT */
    DrawText(fb, 30, 30, "NEXUS-V", 0xFFFF, 3);
    DrawText(fb, 680, 30, "10:24", 0xFFFF, 2);

    /* Outer dashboard frame */
    DrawClusterFrame(fb);

    /* Initial status indicators */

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
        205,183,164,147,133,121,
        112,105,100,96,94,93,
        93,94,96,100,105,112,
        121,133,147,164,183,205
    };
    /* SEPARATED RPM SEGMENTS */
    for (int i = 0; i < 23; i++)
    {
        int dx = rpmX[i + 1] - rpmX[i];
        int dy = rpmY[i + 1] - rpmY[i];

        int x1 = rpmX[i] + dx / 5;
        int y1 = rpmY[i] + dy / 5;

        int x2 = rpmX[i + 1] - dx / 5;
        int y2 = rpmY[i + 1] - dy / 5;

        DrawThickLine(fb, x1, y1, x2, y2, 0x2945, 9);
    }
    /* RPM GRADUATION MARKS */
    for (int i = 0; i < 24; i++)
    {
        int dx = rpmX[i] - 355;
        int dy = rpmY[i] - 270;

        int length = ((i % 2) == 0) ? 12 : 7;

        DrawLine(fb,
                 rpmX[i], rpmY[i],
                 rpmX[i] + (dx * length) / 180,
                 rpmY[i] + (dy * length) / 180,
                 ((i % 2) == 0) ? 0xFFFF : 0x7BEF);
    }

    /* RPM SCALE LABELS */
    DrawText(fb, 115, 220, "0", 0x7BEF, 2);
    DrawText(fb, 195, 185, "2", 0x7BEF, 2);
    DrawText(fb, 280, 155, "4", 0x7BEF, 2);
    DrawText(fb, 360, 145, "6", 0x7BEF, 2);
    DrawText(fb, 440, 155, "8", 0x7BEF, 2);
    DrawText(fb, 510, 185, "10", 0x7BEF, 2);
    DrawText(fb, 565, 220, "12", 0xF800, 2);
    DrawText(fb, 325, 190, "X1000 RPM", 0x7BEF, 2);

    /* PREMIUM CENTRAL SPEED DISPLAY */
    DrawRect(fb, 180, 205, 285, 165, 0x0000);

    /* PREMIUM ANGLED SPEED ACCENTS */
    DrawThickLine(fb, 205, 215, 245, 205, 0x07FF, 2);
    DrawThickLine(fb, 435, 205, 475, 215, 0x07FF, 2);

    /* Speed title */
    DrawText(fb, 285, 220, "SPEED", 0x7BEF, 2);

    /* Unit */
    DrawText(fb, 285, 345, "KM/H", 0x07FF, 2);

    /* TEMP PANEL - MOVED BELOW RPM SCALE */
    DrawRect(fb, 25, 255, 145, 55, 0x0861);

    DrawText(fb, 40, 265, "TEMP", 0x7BEF, 2);
    DrawText(fb, 40, 292, "82 C", 0xFFFF, 2);

    DrawTemperatureIcon(fb, 135, 270);

    /* FUEL PANEL - MOVED BELOW TEMP */
    DrawRect(fb, 25, 320, 145, 60, 0x0861);

    DrawText(fb, 40, 325, "FUEL", 0x7BEF, 2);
    DrawFuelPumpIcon(fb, 135, 342);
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

    /* Equal-height vertical separators */
    DrawLine(fb, 205, 398, 205, 445, 0x07FF);
    DrawLine(fb, 390, 398, 390, 445, 0x07FF);
    DrawLine(fb, 585, 398, 585, 445, 0x07FF);

    /* TRIP ICON - ODOMETER */
    DrawRect(fb, 52, 402, 27, 16, 0x07FF);
    DrawRect(fb, 56, 406, 19, 8, 0x0000);
    DrawLine(fb, 61, 410, 70, 410, 0x07FF);
    DrawLine(fb, 65, 406, 65, 414, 0x07FF);
    DrawText(fb, 85, 400, "TRIP", 0xFFFF, 2);

    /* RANGE ICON - ROAD */
    DrawThickLine(fb, 225, 400, 225, 417, 0x07FF, 3);
    DrawThickLine(fb, 247, 400, 247, 417, 0x07FF, 3);
    DrawLine(fb, 236, 400, 236, 405, 0x07FF);
    DrawLine(fb, 236, 410, 236, 415, 0x07FF);
    DrawText(fb, 255, 400, "RANGE", 0xFFFF, 2);

    /* BATTERY ICON */
    DrawRect(fb, 405, 402, 25, 15, 0x07FF);
    DrawRect(fb, 430, 406, 4, 7, 0x07FF);
    DrawRect(fb, 409, 406, 17, 7, 0x0000);
    DrawThickLine(fb, 417, 407, 417, 414, 0x07FF, 2);
    DrawThickLine(fb, 413, 410, 421, 410, 0x07FF, 2);
    DrawText(fb, 440, 400, "BATTERY", 0xFFFF, 2);

    /* LOCK ICON */
    DrawRing(fb, 644, 406, 8, 2, 0x07FF);
    DrawRect(fb, 635, 407, 19, 13, 0x07FF);
    DrawRect(fb, 639, 411, 11, 6, 0x0000);
    DrawText(fb, 660, 400, "LOCK", 0xFFFF, 2);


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
	    205,183,164,147,133,121,
	    112,105,100,96,94,93,
	    93,94,96,100,105,112,
	    121,133,147,164,183,205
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
        ((uint32_t)displayedRPM * 23U) / 12000U;

    if (active > 23U)
        active = 23U;

    /* Draw larger curved RPM segments */
    /* Angled live RPM segments */
    for (int i = 0; i < 23; i++)
    {
        uint16_t color;

        if ((uint32_t)i < active)
        {
            if (i >= 19)
                color = 0xF800;
            else if (i >= 15)
                color = 0xFFE0;
            else
                color = 0x07FF;
        }
        else
        {
            color = 0x2945;
        }

        int dx = rpmX[i + 1] - rpmX[i];
        int dy = rpmY[i + 1] - rpmY[i];

        DrawThickLine(fb,
                      rpmX[i] + dx / 5,
                      rpmY[i] + dy / 5,
                      rpmX[i + 1] - dx / 5,
                      rpmY[i + 1] - dy / 5,
                      color, 9);
    }
}




static void UpdateGaugeNeedle(uint16_t *fb,
                              int cx, int cy,
                              int needlePosition)
{
    static int lastSpeedPosition = -1;
    static int lastRpmPosition = -1;

    if (needlePosition < 0) needlePosition = 0;
    if (needlePosition > 12) needlePosition = 12;

    int *lastPosition;

    if (cx < 400)
        lastPosition = &lastSpeedPosition;
    else
        lastPosition = &lastRpmPosition;

    /* No redraw if needle has not moved */
    if (*lastPosition == needlePosition)
        return;

    *lastPosition = needlePosition;

    /* Redraw complete gauge only when position changes */
    DrawGaugeLive(fb, cx, cy, needlePosition);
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
static uint8_t dashboardValuesForceRedraw = 1U;
static uint8_t dashboard4WForceRedraw = 1U;

static int last4WSpeedNeedlePosition = -1;
static int last4WRpmNeedlePosition = -1;
typedef struct
{
    /* Vehicle information */
    uint16_t speed;
    uint16_t rpm;
    uint8_t  fuel;
    uint16_t range;
    uint32_t tripDistanceMeters;
    uint16_t battery;
    uint8_t  gear;

    /* Safety and warning states */
    uint8_t lowFuelAlert;
    uint8_t lowBatteryAlert;
    uint8_t seatbeltConnected;
    uint8_t seatbeltAlert;
    uint8_t leftIndicator;
    uint8_t rightIndicator;
    uint8_t highBeam;
    uint8_t engineWarning;
    uint8_t absWarning;

    /* User controls */
    uint8_t touchLocked;
    uint8_t throttleActive;
    uint8_t brakeActive;
    /* Vehicle configuration */
    uint8_t vehicleMode;

} VehicleData;
static void ResetVehicleRunState(VehicleData *v)
{
    /* Restart driving simulation */
    v->speed = 0U;
    v->rpm = 900U;
    v->gear = 1U;

    /* Release virtual controls */
    v->throttleActive = 0U;
    v->brakeActive = 0U;

    /* Force dashboard readings and needles to refresh */
    dashboardValuesForceRedraw = 1U;
    dashboard4WForceRedraw = 1U;

    last4WSpeedNeedlePosition = -1;
    last4WRpmNeedlePosition = -1;
}
static void UpdateNavigationPanel(uint16_t *fb,
                                  VehicleData *v)
{
	static uint32_t lastUpdate = 0U;
	static uint32_t distance = 500U;
	static uint32_t indicatorUntil = 0U;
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

        	/* Keep the turn indicator active for 5 seconds */
        	indicatorUntil = now + 5000U;
        }
    }
    /* Navigation-controlled indicators: 5-second duration */
    uint8_t indicatorActive =
        ((int32_t)(indicatorUntil - now) > 0) ? 1U : 0U;

    v->leftIndicator =
        (indicatorActive && turnState == 2U) ? 1U : 0U;

    v->rightIndicator =
        (indicatorActive && turnState == 1U) ? 1U : 0U;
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
    static uint16_t lastSpeed = 0xFFFFU;
    static uint16_t lastRPM = 0xFFFFU;
    static uint8_t lastGear = 255U;
    static uint8_t lastFuel = 255U;
    static uint32_t lastTripTenths = 0xFFFFFFFFU;
    static uint16_t lastRange = 0xFFFFU;
    static uint16_t lastBattery = 0xFFFFU;
    static uint8_t lastLock = 255U;
    static uint16_t lastMarkerRpm = 0xFFFFU;

    /* Force all readings to redraw after a full dashboard redraw */
    if (dashboardValuesForceRedraw != 0U)
    {
        lastSpeed = 0xFFFFU;
        lastRPM = 0xFFFFU;
        lastGear = 255U;
        lastFuel = 255U;
        lastTripTenths = 0xFFFFFFFFU;
        lastRange = 0xFFFFU;
        lastBattery = 0xFFFFU;
        lastLock = 255U;
        lastMarkerRpm = 0xFFFFU;

        dashboardValuesForceRedraw = 0U;
    }
    /* SPEED: redraw only when changed */
    if (v->speed != lastSpeed)
    {
        lastSpeed = v->speed;
        DrawRect(fb, 205, 250, 245, 85, 0x0000);
        DrawNumber(fb, 235, 260, v->speed, 3, 0xFFFF, 10);
    }

    /* RPM: retain smooth marker animation */
    if (v->rpm != lastRPM)
    {
        lastRPM = v->rpm;
    }

    if (v->rpm != lastMarkerRpm)
    {
        lastMarkerRpm = v->rpm;
        DrawLiveRpmMarker(fb, v->rpm);
    }

    /* GEAR */
    if (v->gear != lastGear)
    {
        lastGear = v->gear;
        DrawRect(fb, 485, 255, 105, 105, 0x0000);
        DrawNumber(fb, 515, 270, v->gear, 1, 0xFFFF, 10);
    }

    /* FUEL */
    if (v->fuel != lastFuel)
    {
        lastFuel = v->fuel;

        DrawRect(fb, 40, 345, 85, 30, 0x0861);

        DrawNumber(fb, 48, 348, v->fuel, 2, 0xFFFF, 4);
        DrawText(fb, 100, 353, "%", 0xFFFF, 2);
    }

    /* TRIP A: update only when displayed 0.1 KM changes */
    uint32_t tripTenths = v->tripDistanceMeters / 100U;

    if (tripTenths != lastTripTenths)
    {
        lastTripTenths = tripTenths;

        DrawRect(fb, 40, 420, 150, 28, 0x0000);

        DrawNumber(fb, 48, 425,
                   (tripTenths / 10U) % 1000U,
                   3, 0xFFFF, 2);

        DrawText(fb, 105, 425, ".", 0xFFFF, 2);

        DrawNumber(fb, 115, 425,
                   tripTenths % 10U, 1, 0xFFFF, 2);

        DrawText(fb, 135, 425, "KM", 0x7BEF, 1);
    }

    /* RANGE */
    if (v->range != lastRange)
    {
        lastRange = v->range;
        DrawRect(fb, 280, 425, 100, 22, 0x0000);
        DrawNumber(fb, 300, 425, v->range, 3, 0xFFFF, 2);
    }

    /* BATTERY */
    if (v->battery != lastBattery)
    {
        lastBattery = v->battery;
        DrawRect(fb, 490, 425, 90, 22, 0x0000);
        DrawNumber(fb, 500, 425, v->battery / 10U, 2, 0xFFFF, 2);
        DrawText(fb, 535, 425, ".", 0xFFFF, 2);
        DrawNumber(fb, 545, 425, v->battery % 10U, 1, 0xFFFF, 2);
        DrawText(fb, 565, 425, "V", 0xFFFF, 2);
    }

    /* LOCK STATUS */
    if (v->touchLocked != lastLock)
    {
        lastLock = v->touchLocked;
        DrawRect(fb, 680, 425, 90, 22, 0x0000);

        if (v->touchLocked)
            DrawText(fb, 680, 425, "LOCK", 0xF800, 2);
        else
            DrawText(fb, 680, 425, "OPEN", 0x07E0, 2);
    }
}





static uint16_t GaugeFaceColor(int x, int y, int cx, int cy)
{
    int dx = x - cx;
    int dy = y - cy;
    int dist2 = dx * dx + dy * dy;
    int radius = 90;

    if (dist2 > radius * radius)
        return 0x0000;

    int blend = (radius * radius - dist2) * 255 /
                (radius * radius);

    int r = (2 * blend) / 255;
    int g = (3 * (255 - blend) + 14 * blend) / 255;
    int b = (12 * (255 - blend) + 28 * blend) / 255;

    return ((r & 0x1F) << 11) |
           ((g & 0x3F) << 5) |
           (b & 0x1F);
}

static void RestoreGaugeLine(uint16_t *fb,
                             int x0, int y0,
                             int x1, int y1,
                             int cx, int cy)
{
    int dx = abs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (1)
    {
        for (int oy = -1; oy <= 1; oy++)
        {
            for (int ox = -1; ox <= 1; ox++)
            {
                int px = x0 + ox;
                int py = y0 + oy;

                if (px >= 0 && px < 800 &&
                    py >= 0 && py < 480)
                {
                    fb[py * 800 + px] =
                        GaugeFaceColor(px, py, cx, cy);
                }
            }
        }

        if (x0 == x1 && y0 == y1)
            break;

        int e2 = 2 * err;

        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}


static void GetGaugeNeedlePoint(int position,
                                int cx, int cy,
                                int *nx, int *ny)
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

    if (position < 0) position = 0;
    if (position > 1200) position = 1200;

    int index = position / 100;
    int fraction = position % 100;

    int xValue;
    int yValue;

    if (index >= 12)
    {
        xValue = vx[12];
        yValue = vy[12];
    }
    else
    {
        xValue = vx[index] +
            ((vx[index + 1] - vx[index]) * fraction) / 100;

        yValue = vy[index] +
            ((vy[index + 1] - vy[index]) * fraction) / 100;
    }

    *nx = cx + xValue * 82 / 1000;
    *ny = cy + yValue * 82 / 1000;
}

static void DrawGaugeNeedleOnly(uint16_t *fb,
                                int cx, int cy,
                                int position)
{
    int nx, ny;

    GetGaugeNeedlePoint(position, cx, cy, &nx, &ny);

    /* Needle shadow */
    DrawLine(fb, cx + 2, cy + 2,
             nx + 2, ny + 2, 0x0000);

    /* Red needle */
    DrawLine(fb, cx, cy, nx, ny, 0xF800);
    DrawLine(fb, cx - 1, cy, nx - 1, ny, 0xF800);

    /* Centre hub */
    DrawRing(fb, cx, cy, 11, 2, 0xFFFF);
    DrawRing(fb, cx, cy, 7, 2, 0xF800);
    DrawRing(fb, cx, cy, 3, 2, 0xFFFF);
}


static void UpdateGaugeNeedleSmooth(uint16_t *fb,
                                    int cx, int cy,
                                    int position,
                                    int *lastPosition)
{
    if (position < 0) position = 0;
    if (position > 1200) position = 1200;

    /* The initial gauge already has a needle.
       Remember its position instead of drawing a second one. */
    /* Match the initial 13-position needle drawn by DrawGaugeLive */
    if (*lastPosition < 0)
    {
        *lastPosition = (position / 100) * 100;
    }

    if (*lastPosition == position)
        return;

    {
        int oldX, oldY;

        GetGaugeNeedlePoint(*lastPosition,
                            cx, cy, &oldX, &oldY);

        /* Erase old needle shadow */
        RestoreGaugeLine(fb, cx + 2, cy + 2,
                         oldX + 2, oldY + 2, cx, cy);

        /* Erase old red needle */
        RestoreGaugeLine(fb, cx, cy,
                         oldX, oldY, cx, cy);

        RestoreGaugeLine(fb, cx - 1, cy,
                         oldX - 1, oldY, cx, cy);
    }

    *lastPosition = position;

    DrawGaugeNeedleOnly(fb, cx, cy, position);
}


static void ClearGaugeNumberArea(uint16_t *fb,
                                 int x, int y,
                                 int width, int height,
                                 int cx, int cy)
{
    for (int py = y; py < y + height; py++)
    {
        for (int px = x; px < x + width; px++)
        {
            if (px >= 0 && px < 800 &&
                py >= 0 && py < 480)
            {
                fb[py * 800 + px] =
                    GaugeFaceColor(px, py, cx, cy);
            }
        }
    }
}



static void UpdateDashboardValues4W(uint16_t *fb,
                                    const VehicleData *v)
{
    static uint32_t lastSpeed = 0xFFFFFFFFU;
    static uint32_t lastRpm = 0xFFFFFFFFU;
    static uint32_t lastFuel = 0xFFFFFFFFU;
    static uint32_t lastRange = 0xFFFFFFFFU;
    static uint32_t lastBattery = 0xFFFFFFFFU;
    static int lastSeatbelt = -1;
    if (dashboard4WForceRedraw != 0U)
    {
        lastSpeed = 0xFFFFFFFFU;
        lastRpm = 0xFFFFFFFFU;
        lastFuel = 0xFFFFFFFFU;
        lastRange = 0xFFFFFFFFU;
        lastBattery = 0xFFFFFFFFU;
        lastSeatbelt = -1;

        last4WSpeedNeedlePosition = -1;
        last4WRpmNeedlePosition = -1;

        dashboard4WForceRedraw = 0U;
    }

    int speedPosition =
        (v->speed >= 180U) ? 1200 :
        ((v->speed * 1200U) / 180U);

    int rpmPosition =
        (v->rpm >= 12000U) ? 1200 :
        ((v->rpm * 1200U) / 12000U);

    UpdateGaugeNeedleSmooth(fb, 157, 215,
                            speedPosition,
                            &last4WSpeedNeedlePosition);

    UpdateGaugeNeedleSmooth(fb, 643, 215,
                            rpmPosition,
                            &last4WRpmNeedlePosition);
    /* SPEED - clear old digits using the original gauge gradient */
    if (lastSpeed != v->speed)
    {
        lastSpeed = v->speed;

        ClearGaugeNumberArea(fb, 130, 250, 54, 21, 157, 215);

        DrawNumber(fb, 130, 250,
                   v->speed, 3, 0xFFFF, 3);
    }

    /* RPM - clear old digits using the original gauge gradient */
    if (lastRpm != v->rpm)
    {
        lastRpm = v->rpm;
        ClearGaugeNumberArea(fb, 607, 250, 72, 21, 643, 215);

        DrawNumber(fb, 607, 250,
                   v->rpm, 4, 0xFFFF, 3);
    }

    /* FUEL */
    if (lastFuel != v->fuel)
    {
        lastFuel = v->fuel;
        DrawRect(fb, 68, 416, 125, 35, 0x0861);
        DrawNumber(fb, 72, 419, v->fuel, 2, 0xFFFF, 3);
        DrawText(fb, 115, 426, "%", 0x07FF, 1);
    }

    /* RANGE */
    if (lastRange != v->range)
    {
        lastRange = v->range;
        DrawRect(fb, 255, 416, 130, 35, 0x0861);
        DrawNumber(fb, 258, 419, v->range, 3, 0xFFFF, 3);
        DrawText(fb, 315, 426, "KM", 0x07FF, 1);
    }

    /* BATTERY */
    if (lastBattery != v->battery)
    {
        lastBattery = v->battery;
        DrawRect(fb, 445, 416, 130, 35, 0x0861);
        DrawNumber(fb, 449, 419, v->battery / 10U,
                   2, 0xFFFF, 3);
        DrawText(fb, 490, 426, "V", 0x07FF, 1);
    }

    /* SEATBELT */
    if (lastSeatbelt != (int)v->seatbeltAlert)
    {
        lastSeatbelt = (int)v->seatbeltAlert;
        DrawRect(fb, 600, 416, 165, 35, 0x0861);

        if (v->seatbeltAlert)
            DrawText(fb, 604, 420, "WARNING", 0xF800, 2);
        else
            DrawText(fb, 604, 420, "NORMAL", 0x07E0, 2);
    }
}



static void FillGradientCircle(uint16_t *fb,
                               int cx, int cy, int radius)
{
    for (int y = -radius; y <= radius; y++)
    {
        for (int x = -radius; x <= radius; x++)
        {
            int dist2 = x * x + y * y;

            if (dist2 <= radius * radius)
            {
                int px = cx + x;
                int py = cy + y;

                if (px < 0 || px >= 800 ||
                    py < 0 || py >= 480)
                    continue;

                /* Radial blend: dark outer edge, blue centre */
                int blend = (radius * radius - dist2) * 255 /
                            (radius * radius);

                int r = (0 * (255 - blend) + 2 * blend) / 255;
                int g = (3 * (255 - blend) + 14 * blend) / 255;
                int b = (12 * (255 - blend) + 28 * blend) / 255;

                uint16_t color =
                    ((r & 0x1F) << 11) |
                    ((g & 0x3F) << 5) |
                    (b & 0x1F);

                fb[py * 800 + px] = color;
            }
        }
    }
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
    /* PREMIUM BLENDED GAUGE FACE */
    FillGradientCircle(fb, cx, cy, 90);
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

            DrawLine(fb, x1, y1, x2, y2, 0x8410);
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
    static uint32_t lastTripUpdate = 0U;
    static uint32_t tripRemainder = 0U;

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
    /* TRIP DISTANCE CALCULATION */
    if (lastTripUpdate == 0U)
    {
        lastTripUpdate = now;
    }
    else
    {
        uint32_t tripElapsed = now - lastTripUpdate;
        lastTripUpdate = now;

        /* Avoid a large distance jump after a pause */
        if (tripElapsed > 1000U)
            tripElapsed = 1000U;

        /* Speed in km/h converted to distance in metres */
        uint32_t tripNumerator =
            ((uint32_t)v->speed * tripElapsed) + tripRemainder;

        v->tripDistanceMeters += tripNumerator / 3600U;

        tripRemainder = tripNumerator % 3600U;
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


static void UpdateVehicleSimulation4W(VehicleData *v)
{
    static uint32_t lastUpdate = 0U;
    static uint32_t lastRpmUpdate = 0U;

    uint32_t now = HAL_GetTick();

    /* SPEED CONTROL */
    if (lastUpdate == 0U)
        lastUpdate = now;

    if ((now - lastUpdate) >= 100U)
    {
        lastUpdate = now;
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
        else
        {
            /* Automatic cruising stops at 80 km/h */
            if (v->speed < 80U)
                v->speed++;
        }
    }

    /* 5-SPEED AUTOMATIC GEAR SELECTION */
    if (v->speed < 20U)
        v->gear = 1U;
    else if (v->speed < 40U)
        v->gear = 2U;
    else if (v->speed < 60U)
        v->gear = 3U;
    else if (v->speed < 85U)
        v->gear = 4U;
    else
        v->gear = 5U;

    /* CONTINUOUS RPM TARGET */
    uint32_t targetRPM;

    switch (v->gear)
    {
        case 1U:
            targetRPM = 1200U + (v->speed * 180U);
            break;

        case 2U:
            targetRPM = 2200U + (v->speed - 20U) * 65U;
            break;

        case 3U:
            targetRPM = 2500U + (v->speed - 40U) * 55U;
            break;

        case 4U:
            targetRPM = 2800U + (v->speed - 60U) * 45U;
            break;

        default:
            targetRPM = 3925U + (v->speed - 85U) * 35U;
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
            uint32_t difference = targetRPM - v->rpm;
            uint32_t step = (difference > 35U) ? 35U : difference;
            v->rpm += step;
        }
        else if (v->rpm > targetRPM)
        {
            uint32_t difference = v->rpm - targetRPM;
            uint32_t step = (difference > 35U) ? 35U : difference;
            v->rpm -= step;
        }
    }

    /* RANGE */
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
    dashboardValuesForceRedraw = 1U;
    clusterStatusForceRedraw = 1U;

    DrawClusterBackground(fb);
    UpdateDashboardValues(fb, v);
}

/* =========================================================
 * STARTUP VEHICLE SELECTION SCREEN
 * ========================================================= */



static void DrawVehicleSelectionScreen(uint16_t *fb)
{
    uint16_t cyan = 0x07FF;
    uint16_t white = 0xFFFF;
    uint16_t navy = 0x010A;
    uint16_t panel = 0x0862;
    uint16_t dimCyan = 0x03B0;
    /* NEXUS-V PREMIUM DARK BACKGROUND */
    DrawRect(fb, 0, 0, 800, 480, 0x0000);

    /* Subtle dark teal sections */
    DrawRect(fb, 0, 0, 800, 105, 0x0020);
    DrawRect(fb, 0, 105, 800, 375, 0x0000);

    /* Cyan edge illumination */
    DrawRect(fb, 0, 0, 800, 4, 0x07FF);
    DrawRect(fb, 0, 465, 800, 4, 0x07FF);
    /* TOP NEON ACCENT */
    DrawRect(fb, 0, 0, 800, 5, cyan);
    DrawLine(fb, 30, 105, 770, 105, dimCyan);

    /* BRAND TITLE */
    /* Subtle title shadow */
    DrawText(fb, 312, 24, "NEXUS-V", 0x3186, 4);

    /* Main title */
    DrawText(fb, 310, 22, "NEXUS-V", white, 4);
    DrawLine(fb, 290, 68, 510, 68, cyan);

    DrawText(fb, 310, 78,
             "VEHICLE DASHBOARD SYSTEM", cyan, 1);

    /* MAIN HEADING */
    DrawLine(fb, 105, 145, 250, 145, dimCyan);
    DrawLine(fb, 550, 145, 695, 145, dimCyan);

    DrawText(fb, 280, 130,
             "SELECT YOUR VEHICLE", white, 2);

    /* LEFT CARD - 2 WHEELER */
    DrawRect(fb, 65, 185, 315, 250, panel);

    /* Outer glowing border */
    DrawLine(fb, 65, 185, 380, 185, cyan);
    DrawLine(fb, 65, 185, 65, 435, cyan);
    DrawLine(fb, 380, 185, 380, 435, cyan);
    DrawLine(fb, 65, 435, 380, 435, cyan);

    /* Inner accent */
    DrawLine(fb, 80, 225, 365, 225, dimCyan);

    DrawText(fb, 145, 198, "2 WHEELER", white, 2);

    /* RIGHT CARD - 4 WHEELER */
    DrawRect(fb, 420, 185, 315, 250, panel);

    DrawLine(fb, 420, 185, 735, 185, cyan);
    DrawLine(fb, 420, 185, 420, 435, cyan);
    DrawLine(fb, 735, 185, 735, 435, cyan);
    DrawLine(fb, 420, 435, 735, 435, cyan);

    DrawLine(fb, 435, 225, 720, 225, dimCyan);

    DrawText(fb, 500, 198, "4 WHEELER", white, 2);

    /* VEHICLE IMAGES */
    DrawRGB565Image(fb, 102, 245,
                    VEHICLE_2W_WIDTH,
                    VEHICLE_2W_HEIGHT,
                    vehicle_2w_image);

    DrawRGB565Image(fb, 457, 245,
                    VEHICLE_4W_WIDTH,
                    VEHICLE_4W_HEIGHT,
                    vehicle_4w_image);

    /* LEFT SELECT BUTTON */
    DrawRect(fb, 125, 390, 235, 32, 0x012F);

    DrawLine(fb, 125, 390, 360, 390, cyan);
    DrawLine(fb, 125, 421, 360, 421, cyan);
    DrawLine(fb, 125, 390, 125, 422, cyan);
    DrawLine(fb, 360, 390, 360, 422, cyan);

    DrawText(fb, 190, 399, "SELECT", white, 2);

    /* RIGHT SELECT BUTTON */
    DrawRect(fb, 480, 390, 235, 32, 0x012F);

    DrawLine(fb, 480, 390, 715, 390, cyan);
    DrawLine(fb, 480, 421, 715, 421, cyan);
    DrawLine(fb, 480, 390, 480, 422, cyan);
    DrawLine(fb, 715, 390, 715, 422, cyan);

    DrawText(fb, 545, 399, "SELECT", white, 2);

    /* BOTTOM NEON ACCENT */
    DrawRect(fb, 0, 465, 800, 4, cyan);
    DrawLine(fb, 200, 455, 600, 455, dimCyan);
}


/* =========================================================
 * 4-WHEELER OEM AUTOMOTIVE DASHBOARD
 * ========================================================= */


static void Update4WTopPanel(uint16_t *fb, VehicleData *v)
{
    static uint32_t lastRefresh = 0U;
    static uint32_t lastTurnChange = 0U;
    static uint32_t indicatorUntil = 0U;
    static uint8_t turnState = 0U;
    static uint8_t previousTurnState = 255U;

    uint32_t now = HAL_GetTick();

    /* Change navigation instruction every 8 seconds */
    if (lastTurnChange == 0U)
        lastTurnChange = now;

    if ((now - lastTurnChange) >= 8000U)
    {
        lastTurnChange = now;

        turnState++;

        if (turnState > 3U)
            turnState = 0U;

        if (turnState == 1U || turnState == 3U)
            indicatorUntil = now + 5000U;
        else
            indicatorUntil = 0U;
    }

    /* Activate the appropriate turn indicator */
    uint8_t indicatorActive =
        ((int32_t)(indicatorUntil - now) > 0) ? 1U : 0U;

    v->leftIndicator =
        (indicatorActive && turnState == 1U) ? 1U : 0U;

    v->rightIndicator =
        (indicatorActive && turnState == 3U) ? 1U : 0U;

    /* Refresh the top panel twice per second */
    if ((now - lastRefresh) < 500U)
        return;

    lastRefresh = now;

    /* Clear dynamic top-panel area */
    DrawRect(fb, 185, 14, 510, 42, 0x0861);

    /* TIME */
    uint32_t totalMinutes = now / 60000U;
    uint32_t hours = (totalMinutes / 60U) % 24U;
    uint32_t minutes = totalMinutes % 60U;

    DrawText(fb, 190, 27, "TIME", 0xBDF7, 1);
    DrawNumber(fb, 232, 25, hours, 2, 0xFFFF, 2);
    DrawText(fb, 256, 27, ":", 0xFFFF, 2);
    DrawNumber(fb, 268, 25, minutes, 2, 0xFFFF, 2);

    /* TEMPERATURE */
    DrawTemperatureIcon(fb, 310, 22);
    DrawNumber(fb, 340, 26, 28, 2, 0xFFFF, 2);
    DrawText(fb, 364, 29, "C", 0x07FF, 1);

    /* LEFT TURN INDICATOR */
    if (v->leftIndicator)
        DrawTurnArrow(fb, 390, 19, 0U, 0x07E0);

    /* RIGHT TURN INDICATOR */
    if (v->rightIndicator)
        DrawTurnArrow(fb, 435, 19, 1U, 0x07E0);

    /* HIGH BEAM */
    if (v->highBeam)
        DrawHighBeamIcon(fb, 485, 20);

    /* ENGINE WARNING */
    if (v->engineWarning)
        DrawEngineWarningIcon(fb, 540, 20);

    /* ABS WARNING */
    if (v->absWarning)
        DrawABSIcon(fb, 605, 20);

    /* Update the central navigation display only when direction changes */
    if (turnState != previousTurnState)
    {
        previousTurnState = turnState;

        DrawRect(fb, 315, 125, 170, 185, 0x0000);

        if (turnState == 1U)
        {
            /* LEFT TURN */
            DrawThickLine(fb, 400, 210, 355, 210, 0x07FF, 8);
            DrawThickLine(fb, 355, 210, 385, 180, 0xFFFF, 8);
            DrawThickLine(fb, 355, 210, 385, 240, 0xFFFF, 8);

            DrawText(fb, 355, 280, "TURN LEFT", 0xFFFF, 2);
        }
        else if (turnState == 3U)
        {
            /* RIGHT TURN */
            DrawThickLine(fb, 400, 210, 445, 210, 0x07FF, 8);
            DrawThickLine(fb, 445, 210, 415, 180, 0xFFFF, 8);
            DrawThickLine(fb, 445, 210, 415, 240, 0xFFFF, 8);

            DrawText(fb, 345, 280, "TURN RIGHT", 0xFFFF, 2);
        }
        else
        {
            /* STRAIGHT */
            DrawThickLine(fb, 400, 165, 400, 265, 0x07FF, 8);
            DrawThickLine(fb, 400, 165, 365, 205, 0xFFFF, 8);
            DrawThickLine(fb, 400, 165, 435, 205, 0xFFFF, 8);

            DrawText(fb, 340, 280, "GO STRAIGHT", 0xFFFF, 2);
        }

        DrawText(fb, 335, 91, "NEXT TURN", 0x07FF, 1);

        /* Restore the map button */
        DrawRect(fb, 326, 325, 148, 25, 0x1082);
        DrawText(fb, 351, 333, "OPEN MAP", 0x07FF, 1);
    }
}

static void DrawDashboard4W(uint16_t *fb, const VehicleData *v)
{
    const uint16_t black  = 0x0000;
    const uint16_t body   = 0x0861;
    const uint16_t card   = 0x1082;
    const uint16_t cyan   = 0x07FF;
    const uint16_t white  = 0xFFFF;
    const uint16_t silver = 0xBDF7;
    const uint16_t dim    = 0x4208;
    const uint16_t red    = 0xF800;
    const uint16_t green  = 0x07E0;

    /* BACKGROUND */
    DrawRect(fb, 0, 0, 800, 480, black);

    /* PREMIUM AUTOMOTIVE TOP BAR */
    DrawRect(fb, 18, 10, 764, 50, body);

    DrawLine(fb, 18, 10, 782, 10, cyan);
    DrawLine(fb, 18, 60, 782, 60, dim);

    /* BRAND */
    DrawText(fb, 32, 24, "NEXUS-V", white, 2);

    /* HOME BUTTON - top right */
    DrawRect(fb, 710, 17, 60, 34, card);
    DrawLine(fb, 710, 17, 770, 17, cyan);
    DrawLine(fb, 710, 50, 770, 50, cyan);
    DrawLine(fb, 710, 17, 710, 50, cyan);
    DrawLine(fb, 770, 17, 770, 50, cyan);
    DrawText(fb, 723, 28, "HOME", white, 1);

    /* Dynamic time, temperature and vehicle indicators */
    Update4WTopPanel(fb, v);

    /* Reset live gauge state whenever this dashboard is drawn */
    dashboard4WForceRedraw = 1U;
    last4WSpeedNeedlePosition = -1;
    last4WRpmNeedlePosition = -1;


    /* LEFT GAUGE HOUSING */
    DrawRect(fb, 18, 72, 278, 290, body);
    DrawLine(fb, 18, 72, 296, 72, dim);
    DrawLine(fb, 18, 72, 18, 362, dim);
    DrawLine(fb, 296, 72, 296, 362, dim);
    DrawLine(fb, 18, 362, 296, 362, dim);

    /* RIGHT GAUGE HOUSING */
    DrawRect(fb, 504, 72, 278, 290, body);
    DrawLine(fb, 504, 72, 782, 72, dim);
    DrawLine(fb, 504, 72, 504, 362, dim);
    DrawLine(fb, 782, 72, 782, 362, dim);
    DrawLine(fb, 504, 362, 782, 362, dim);

    /* LEFT SPEEDOMETER */
    DrawGaugeLive(fb, 157, 215,
        (v->speed >= 180U) ? 12 :
        ((v->speed * 12U) / 180U));

    /* RIGHT RPM GAUGE */
    DrawGaugeLive(fb, 643, 215,
        (v->rpm >= 12000U) ? 12 :
        ((v->rpm * 12U) / 12000U));

    /* GAUGE LABELS */
    DrawText(fb, 130, 345, "KM/H", cyan, 1);
    DrawText(fb, 615, 345, "X1000 RPM", cyan, 1);

    /* CENTRAL NAVIGATION PANEL */
    DrawRect(fb, 306, 72, 188, 290, black);
    DrawLine(fb, 306, 72, 494, 72, cyan);
    DrawLine(fb, 306, 72, 306, 362, dim);
    DrawLine(fb, 494, 72, 494, 362, dim);
    DrawLine(fb, 306, 362, 494, 362, cyan);

    DrawText(fb, 335, 91, "NEXT TURN", cyan, 1);

    /* BOLDER NAVIGATION ARROW */
    DrawThickLine(fb, 400, 165, 400, 265, cyan, 8);
    DrawThickLine(fb, 400, 165, 365, 205, white, 8);
    DrawThickLine(fb, 400, 165, 435, 205, white, 8);

    /* NAVIGATION TEXT */
    DrawText(fb, 340, 280, "GO STRAIGHT", white, 2);

    /* OPEN MAP TOUCH TARGET */
    DrawRect(fb, 326, 325, 148, 25, card);
    DrawText(fb, 351, 333, "OPEN MAP", cyan, 1);

    /* BOTTOM INFORMATION STRIP */
    DrawRect(fb, 18, 378, 764, 90, body);
    DrawLine(fb, 18, 378, 782, 378, cyan);
    DrawLine(fb, 18, 468, 782, 468, dim);

    DrawLine(fb, 205, 390, 205, 455, dim);
    DrawLine(fb, 395, 390, 395, 455, dim);
    DrawLine(fb, 585, 390, 585, 455, dim);

    /* FUEL */
    DrawFuelIcon(fb, 35, 405, cyan);
    DrawText(fb, 72, 394, "FUEL", silver, 1);
    DrawNumber(fb, 72, 419, v->fuel, 2, white, 3);
    DrawText(fb, 119, 426, "%", cyan, 1);

    /* RANGE */
    DrawRangeIcon(fb, 222, 405, cyan);
    DrawText(fb, 258, 394, "RANGE", silver, 1);
    DrawNumber(fb, 258, 419, v->range, 3, white, 3);
    DrawText(fb, 315, 426, "KM", cyan, 1);

    /* BATTERY */
    DrawBatteryIcon(fb, 412, 405, cyan);
    DrawText(fb, 449, 394, "BATTERY", silver, 1);
    DrawNumber(fb, 449, 419, v->battery / 10U, 2, white, 3);
    DrawText(fb, 490, 426, "V", cyan, 1);

    /* SEATBELT */
    DrawText(fb, 604, 394, "SEAT BELT", silver, 1);

    if (v->seatbeltAlert)
        DrawText(fb, 604, 420, "WARNING", red, 2);
    else
        DrawText(fb, 604, 420, "NORMAL", green, 2);

    /* LOW FUEL INDICATOR */
    if (v->lowFuelAlert)
    {
        DrawRect(fb, 600, 12, 90, 24, red);
        DrawText(fb, 608, 20, "LOW FUEL", white, 1);
    }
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
	  .tripDistanceMeters = 0U,
      .lowFuelAlert = 0,
      .lowBatteryAlert = 0,
      .seatbeltConnected = 0,
      .seatbeltAlert = 0,
      .touchLocked = 0,
      .throttleActive = 0,
      .brakeActive = 0,
	  .leftIndicator = 0U,
	  .rightIndicator = 0U,
	  .highBeam = 1U,
	  .engineWarning = 1U,
	  .absWarning = 1U,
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
                	  ResetVehicleRunState(&vehicleData);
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
                	  ResetVehicleRunState(&vehicleData);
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
                	      (ts_state.TouchX >= 700U) &&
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

      /* VEHICLE-SPECIFIC SIMULATION */
      if (vehicleData.vehicleMode == VEHICLE_MODE_4W)
      {
          UpdateVehicleSimulation4W(&vehicleData);
      }
      else
      {
          UpdateVehicleSimulation(&vehicleData);
      }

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
      if (currentScreen == SCREEN_2W_HOME)
      {
          UpdateDashboardValues(framebuffer, &vehicleData);
          UpdateNavigationPanel(framebuffer, &vehicleData);
          UpdateClusterStatusBar(framebuffer,
                                 vehicleData.leftIndicator,
                                 vehicleData.rightIndicator,
                                 vehicleData.highBeam,
                                 vehicleData.engineWarning,
                                 vehicleData.absWarning);
      }
      else if (currentScreen == SCREEN_4W_HOME)
      {
          Update4WTopPanel(framebuffer, &vehicleData);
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

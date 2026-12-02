/*
 * main_working_backup_half.c
 *
 *  Created on: 12-Nov-2026
 *      Author: DHINEKKA
 */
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
#include "stm32n6570_discovery_xspi.h"
#include "stm32n6570_discovery_xspi.h"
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
void DrawText(uint16_t *fb, int x, int y,
              const char *text, uint16_t color, int scale)
{
    static const uint8_t font[26][5] =
    {
        {31,5,5,5,31}, {31,21,21,21,10},
        {14,17,17,17,10}, {31,17,17,10,4},
        {31,21,21,21,17}, {31,5,5,5,1},
        {14,17,21,21,29}, {31,4,4,4,31},
        {17,17,31,17,17}, {8,16,16,16,15},
        {31,4,10,17,0}, {31,16,16,16,16},
        {31,2,4,2,31}, {31,2,4,8,31},
        {14,17,17,17,14}, {31,5,5,5,2},
        {14,17,25,9,22}, {31,5,13,21,2},
        {18,21,21,21,9}, {1,1,31,1,1},
        {15,16,16,16,15}, {7,8,16,8,7},
        {31,8,4,8,31}, {17,10,4,10,17},
        {3,4,24,4,3}, {17,25,21,19,17}
    };

    while (*text)
    {
        char c = *text++;

        if (c >= 'A' && c <= 'Z')
        {
            const uint8_t *glyph = font[c - 'A'];

            for (int col = 0; col < 5; col++)
            {
                for (int row = 0; row < 5; row++)
                {
                    if (glyph[col] & (1 << row))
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
        }

        x += 6 * scale;
    }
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
    FillCircle(fb, cx, cy, 108, 0x08A5);

    /* Redraw inner circle */
    DrawRing(fb, cx, cy, 112, 1, 0x39E7);

    /* Draw new needle */
    int needleX = cx + vx[needlePosition] * 105 / 1000;
    int needleY = cy + vy[needlePosition] * 105 / 1000;

    DrawLine(fb, cx, cy, needleX, needleY, 0xF800);
    DrawLine(fb, cx + 1, cy, needleX + 1, needleY, 0xF800);

    /* Draw centre hub */
    DrawRing(fb, cx, cy, 10, 3, 0xF800);
    DrawRing(fb, cx, cy, 4, 2, 0xFFFF);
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

    DrawText(fb, 35, 25, "SMART CLUSTER", 0xFFFF, 1);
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

typedef struct
{
    uint16_t speed;
    uint16_t rpm;
    uint8_t  fuel;
    uint16_t range;
    uint16_t battery;
    uint8_t  gear;
} VehicleData;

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
    int speedPosition = (v->speed * 12) / 180;
    int rpmPosition = (v->rpm * 12) / 12000;

    /* Update speedometer */
    UpdateGaugeNeedle(fb, 190, 235, speedPosition);

    DrawNumber(fb, 154, 190, v->speed, 3, 0xFFFF, 4);
    DrawText(fb, 174, 260, "KMH", 0x07FF, 2);

    /* Update tachometer */
    UpdateGaugeNeedle(fb, 610, 235, rpmPosition);

    DrawNumber(fb, 574, 190, v->rpm, 4, 0xFFFF, 3);
    DrawText(fb, 580, 260, "RPM", 0x07FF, 2);
}

static void DrawGaugeLive(uint16_t *fb, int cx, int cy,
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

    DrawRing(fb, cx, cy, 150, 3, 0x07FF);
    DrawRing(fb, cx, cy, 143, 1, 0xFFFF);
    DrawRing(fb, cx, cy, 112, 1, 0x39E7);

    for (int i = 0; i < 12; i++)
    {
        for (int j = 0; j <= 4; j++)
        {
            int ux = vx[i] + (vx[i + 1] - vx[i]) * j / 4;
            int uy = vy[i] + (vy[i + 1] - vy[i]) * j / 4;

            int outerX = cx + ux * 137 / 1000;
            int outerY = cy + uy * 137 / 1000;

            int innerRadius = (j == 0) ? 119 : 128;

            int innerX = cx + ux * innerRadius / 1000;
            int innerY = cy + uy * innerRadius / 1000;

            DrawLine(fb, innerX, innerY, outerX, outerY,
                     (j == 0) ? 0x07FF : 0xFFFF);
        }
    }

    /* Animated needle */
    int needleX = cx + vx[needlePosition] * 105 / 1000;
    int needleY = cy + vy[needlePosition] * 105 / 1000;

    DrawLine(fb, cx, cy, needleX, needleY, 0xF800);
    DrawLine(fb, cx + 1, cy, needleX + 1, needleY, 0xF800);

    DrawRing(fb, cx, cy, 10, 3, 0xF800);
    DrawRing(fb, cx, cy, 4, 2, 0xFFFF);
}

static void UpdateVehicleSimulation(VehicleData *v)
{
    static uint32_t lastSpeedUpdate = 0;
    static uint32_t lastFuelUpdate = 0;
    static int direction = 1;

    uint32_t now = HAL_GetTick();

    /* Simulate acceleration and deceleration */
    if ((now - lastSpeedUpdate) >= 200)
    {
        lastSpeedUpdate = now;

        if (direction > 0)
            v->speed += 2;
        else
            v->speed -= 2;

        if (v->speed >= 120)
            direction = -1;

        if (v->speed == 0)
            direction = 1;

        v->rpm = 900 + (v->speed * 75);

        v->gear = (v->speed / 25) + 1;

        if (v->gear > 5)
            v->gear = 5;
    }

    /* Simulate gradual fuel consumption */
    if ((now - lastFuelUpdate) >= 60000)
    {
        lastFuelUpdate = now;

        if (v->fuel > 0)
            v->fuel--;
    }

    v->range = v->fuel * 2;

    /* Simulated battery: 12.6 volts */
    v->battery = 126;
}

static void DrawSmartDashboard(uint16_t *fb,
                               const VehicleData *v)
{
    /* Background */
    for (uint32_t i = 0; i < 800U * 480U; i++)
        fb[i] = 0x08A5;

    /* Top status bar */
    DrawRect(fb, 20, 12, 760, 38, 0x10A3);

    DrawText(fb, 35, 25, "SMART CLUSTER", 0xFFFF, 1);
    DrawText(fb, 320, 25, "SIMULATION", 0x07E0, 1);
    DrawText(fb, 665, 25, "2W MODE", 0x07FF, 1);

    /* Low fuel warning */
    if (v->fuel <= 15)
    {
        DrawRect(fb, 335, 60, 130, 25, 0xF800);
        DrawText(fb, 350, 68, "LOW FUEL", 0xFFFF, 1);
    }

    /* Speed and RPM gauge positions */
    int speedPosition = (v->speed * 12) / 180;
    int rpmPosition = (v->rpm * 12) / 12000;

    DrawGaugeLive(fb, 190, 235, speedPosition);
    DrawGaugeLive(fb, 610, 235, rpmPosition);

    /* Digital speed */
    DrawNumber(fb, 154, 190, v->speed, 3, 0xFFFF, 4);
    DrawText(fb, 174, 260, "KMH", 0x07FF, 2);

    /* Digital RPM */
    DrawNumber(fb, 574, 190, v->rpm, 4, 0xFFFF, 3);
    DrawText(fb, 580, 260, "RPM", 0x07FF, 2);

    /* Central navigation road */
    DrawText(fb, 375, 100, "NAV", 0x07FF, 1);

    DrawLine(fb, 350, 125, 375, 380, 0x07FF);
    DrawLine(fb, 450, 125, 425, 380, 0x07FF);

    DrawLine(fb, 400, 135, 400, 170, 0xFFFF);
    DrawLine(fb, 400, 195, 400, 230, 0xFFFF);
    DrawLine(fb, 400, 255, 400, 290, 0xFFFF);
    DrawLine(fb, 400, 315, 400, 350, 0xFFFF);

    /* Gear indicator */
    DrawRect(fb, 370, 180, 60, 90, 0x10A3);
    DrawText(fb, 382, 190, "GEAR", 0x07FF, 1);
    DrawDigit(fb, 392, 215, v->gear, 0xFFFF, 5);

    /* Bottom information panels */
    DrawRect(fb, 20, 405, 235, 62, 0x10A3);
    DrawRect(fb, 282, 405, 235, 62, 0x10A3);
    DrawRect(fb, 544, 405, 236, 62, 0x10A3);

    DrawText(fb, 35, 414, "FUEL", 0x07FF, 1);
    DrawText(fb, 297, 414, "RANGE", 0x07FF, 1);
    DrawText(fb, 559, 414, "BATTERY", 0x07FF, 1);

    DrawNumber(fb, 35, 438, v->fuel, 2, 0xFFFF, 3);
    DrawText(fb, 75, 444, "PCT", 0xFFFF, 1);

    DrawNumber(fb, 297, 438, v->range, 3, 0xFFFF, 3);
    DrawText(fb, 355, 444, "KM", 0xFFFF, 1);

    DrawNumber(fb, 559, 438, v->battery / 10, 2, 0xFFFF, 3);
    DrawText(fb, 600, 444, "V", 0xFFFF, 1);

    /* Fuel level bar */
    DrawRect(fb, 35, 458, 195, 4, 0x39E7);

    if (v->fuel > 0)
    {
        DrawRect(fb, 35, 458,
                 (195 * v->fuel) / 100, 4,
                 (v->fuel <= 15) ? 0xF800 : 0x07E0);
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
      .fuel = 65,
      .range = 130,
      .battery = 126,
      .gear = 1
  };

  /* Draw initial dashboard */
  DrawSmartDashboard(framebuffer, &vehicleData);

  /* Configure the system clock */


  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  	 MX_GPIO_Init();
  	 MX_LTDC_Init();
  /* USER CODE BEGIN 2 */
  BSP_LED_Init(LED2);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
      UpdateVehicleSimulation(&vehicleData);
      UpdateDashboardValues(framebuffer, &vehicleData);

      /* Update gear and other changing information later */

      HAL_Delay(100);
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



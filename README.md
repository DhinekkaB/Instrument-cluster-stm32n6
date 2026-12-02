<div align="center">

# 🚗 NEXUS-V · Smart Digital Instrument Cluster

### Dual-mode (2W / 4W) vehicle dashboard on the **STM32N6570-DK**

![Platform](https://img.shields.io/badge/Board-STM32N6570--DK-03234B?style=for-the-badge&logo=stmicroelectronics&logoColor=white)
![MCU](https://img.shields.io/badge/MCU-STM32N657X0H3Q-0A66C2?style=for-the-badge)
![Core](https://img.shields.io/badge/Core-Arm%20Cortex--M55-00A3E0?style=for-the-badge&logo=arm&logoColor=white)
![Language](https://img.shields.io/badge/Language-Embedded%20C-A8B9CC?style=for-the-badge&logo=c&logoColor=black)
![IDE](https://img.shields.io/badge/IDE-STM32CubeIDE-39B6E6?style=for-the-badge)
![Display](https://img.shields.io/badge/Display-800%C3%97480%20RGB565-14B8A6?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-UI%20%2B%20Simulation%20Done-22C55E?style=for-the-badge)

**Embedded Systems · Automotive Electronics · Digital Instrument Clusters**

[Overview](#-overview) · [Demo](#-demo) · [Features](#-features) · [Architecture](#-system-architecture) · [Structure](#-project-structure) · [Build](#-build--run) · [Achievements](#-what-we-achieved)

</div>

---

## 📖 Overview

**NEXUS-V** is a smart digital instrument cluster built in **embedded C** on the **STM32N6** platform. At start-up the user picks a vehicle type, and the firmware loads one of two dedicated dashboards:

- 🏍️ **Two-wheeler (2W):** a compact, information-dense cluster with an arc tachometer, large digital speed and gear display
- 🚘 **Four-wheeler (4W):** a dual circular-gauge cluster with animated needles, navigation panel and warning telltales

All vehicle data (speed, RPM, gear, fuel, battery, range, status flags) is **simulated in firmware**, which makes the project a self-contained UI and rendering platform that can later be fed from real vehicle signals such as CAN.

---

## 🎬 Demo

<table>
  <tr>
    <td align="center" width="33%"><b>1 · Vehicle Selection</b></td>
    <td align="center" width="33%"><b>2 · Two-Wheeler Dashboard</b></td>
    <td align="center" width="33%"><b>3 · Four-Wheeler Dashboard</b></td>
  </tr>
  <tr>
    <td><img src="docs/images/vehicle-selection.jpg" alt="Vehicle selection screen"/></td>
    <td><img src="docs/images/2w-dashboard.jpg" alt="Two-wheeler dashboard"/></td>
    <td><img src="docs/images/4w-dashboard.jpg" alt="Four-wheeler dashboard"/></td>
  </tr>
  <tr>
    <td align="center"><sub>Touch-select 2W or 4W mode</sub></td>
    <td align="center"><sub>Arc tachometer, speed, gear, navigation</sub></td>
    <td align="center"><sub>Dual gauges, telltales, seat-belt warning</sub></td>
  </tr>
</table>

> 📸 Photos taken on the actual STM32N6570-DK running the firmware.

---

## ✨ Features

<details open>
<summary><b>1️⃣ Vehicle Selection Interface</b></summary>

- Dedicated start-up screen with **2 WHEELER** and **4 WHEELER** options
- Touch-driven selection with interactive transitions into each dashboard
- Separate UI layouts and logic per vehicle mode

</details>

<details open>
<summary><b>2️⃣ Two-Wheeler Dashboard (2W)</b></summary>

- Digital speedometer and arc-style tachometer (x1000 RPM)
- Gear indication
- Engine temperature, fuel level and battery voltage
- Estimated range and trip distance
- Navigation panel with turn direction and distance
- Lock status indicator
- Turn indicators with blinking animation
- High-beam, engine and ABS warning indicators

</details>

<details open>
<summary><b>3️⃣ Four-Wheeler Dashboard (4W)</b></summary>

- Dual circular **speedometer** and **RPM** gauges
- Smooth animated needles with digital speed and RPM read-outs
- Fuel, range, battery and ambient temperature panels
- Navigation "next turn" panel
- Seat-belt status warning
- Telltales: high beam, engine, ABS and more
- Clock and Home button

</details>

<details>
<summary><b>4️⃣ Vehicle Data Simulation</b></summary>

- Dynamic speed variation
- RPM simulation
- Throttle and braking response
- Gear updates
- Simulated fuel, battery and range values
- Vehicle status and warning flag simulation

</details>

<details>
<summary><b>5️⃣ Graphics & Display Rendering</b></summary>

- Custom **800 × 480 RGB565** framebuffer rendering
- **LTDC**-based display output
- Custom dashboard graphics and instrument layouts
- Smooth gauge-needle animation
- **Partial screen updates** to avoid unnecessary full-frame redraws
- Dynamic status-indicator rendering

</details>

---

## 🧰 Hardware & Software

| Hardware | Details |
|---|---|
| Development board | **STM32N6570-DK** |
| Microcontroller | **STM32N657X0H3Q** |
| Processor | **Arm Cortex-M55** |
| Display | 800 × 480, **RGB565** |
| Display controller | **LTDC** |

| Software | Details |
|---|---|
| Language | Embedded C |
| IDE | STM32CubeIDE |
| Firmware package | STM32CubeN6 |
| Drivers | STM32 HAL |
| Graphics | LTDC + framebuffer-based rendering |

---

## 🏗️ System Architecture

```text
              STM32N6570-DK
                    │
             Embedded C Firmware
                    │
             LTDC Display Driver
                    │
            RGB565 Framebuffer
                    │
           800 × 480 TFT Display
                    │
          ┌─────────┴─────────┐
          │                   │
     2W Dashboard        4W Dashboard
          │                   │
    Digital Gauges        Dual Gauges
    Vehicle Status        Vehicle Status
    Indicators            Information
          │                   │
          └─────────┬─────────┘
                    │
          Vehicle Data Simulation
```

### 🔄 Application Flow

```mermaid
flowchart TD
    A([Power ON / Reset]) --> B[HAL + Clock + Peripheral Init]
    B --> C[LTDC + Framebuffer Init]
    C --> D[/Vehicle Selection Screen/]
    D -->|Touch: 2 Wheeler| E[2W Dashboard]
    D -->|Touch: 4 Wheeler| F[4W Dashboard]
    G[Vehicle Data Simulation<br/>speed · RPM · gear · fuel · battery · range] --> E
    G --> F
    E --> H[Partial Redraw<br/>gauges · digits · indicators]
    F --> H
    H --> I[(RGB565 Framebuffer)]
    I --> J[LTDC Scan-out to 800×480 TFT]
    J --> G
```

### 🧱 Layered Design

```mermaid
flowchart LR
    subgraph HW[Hardware]
        A1[STM32N657 · Cortex-M55] --- A2[LTDC] --- A3[800×480 TFT + Touch]
    end
    subgraph DRV[Drivers]
        B1[STM32 HAL]
        B2[Display / LTDC Driver]
    end
    subgraph APP[Application]
        C1[Vehicle Selection]
        C2[2W Dashboard]
        C3[4W Dashboard]
        C4[Data Simulation]
    end
    HW --> DRV --> APP
```

---

## 📂 Project Structure

```text
Smart_Instrument_Cluster_FSBL/
├── Application/                         # Dashboard UI, vehicle simulation, app logic
├── Drivers/                             # STM32 HAL / BSP drivers
├── Inc/                                 # Header files
├── Doc/                                 # Project documentation
├── docs/images/                         # README screenshots
├── STM32N657X0HXQ_AXISRAM2_fsbl.ld      # Linker script (FSBL, AXISRAM2)
├── .cproject                            # STM32CubeIDE project configuration
├── .project                             # Eclipse project descriptor
├── *.launch                             # Debug launch configurations
├── .gitignore
└── README.md
```

> The project is built as an **FSBL (First Stage Boot Loader)** application using the AXISRAM2 linker script for the STM32N6.

---

## 🚀 Build & Run

### Requirements

- STM32N6570-DK board with USB-C cable
- [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) (version with STM32N6 support)
- [STM32CubeN6 Firmware Package](https://www.st.com/en/embedded-software/stm32cuben6.html)

### Steps

```bash
# 1. Clone the repository
git clone https://github.com/<your-username>/<your-repo-name>.git
```

1. Open **STM32CubeIDE** → `File` → `Open Projects from File System…` → select the cloned folder.
2. Make sure the STM32CubeN6 package is installed and the board is connected.
3. **Build** the project (`Ctrl + B`).
4. Select the provided `.launch` debug configuration and click **Debug / Run**.
5. Pick **2 Wheeler** or **4 Wheeler** on the touch screen.

> ⚠️ Boot-mode and flashing settings for the N6 (FSBL execution) depend on your board's switch configuration. Check the STM32N6570-DK user manual if the application does not start.

---

## 🏆 What We Achieved

- ✅ Built a **dual-mode** instrument cluster with separate 2W and 4W interfaces
- ✅ Designed a **touch-based vehicle selection** start-up screen
- ✅ Implemented **graphical speed and RPM gauges** with smooth needle animation
- ✅ Added animated indicators, telltales and warning icons
- ✅ Created a **vehicle data simulation** engine (speed, RPM, gear, fuel, battery, range, status)
- ✅ Implemented efficient **framebuffer rendering over LTDC** at 800 × 480 RGB565 with partial updates
- ✅ Validated everything on real hardware (STM32N6570-DK)

---

## 🛣️ Roadmap

- [ ] Replace simulated data with real signals over **CAN / LIN**
- [ ] Hardware-accelerated rendering (Chrom-ART / GPU) for smoother, lower-CPU updates
- [ ] Live map or navigation data integration
- [ ] Day / night themes and user-configurable layouts
- [ ] Functional-safety-oriented warning handling

---

## 📚 References

- [STMicroelectronics – STM32N6 Series](https://www.st.com/en/microcontrollers-microprocessors/stm32n6-series.html)
- [STM32CubeN6 Firmware Package](https://www.st.com/en/embedded-software/stm32cuben6.html)

---

## 📄 License

Application code: released under the **MIT License** (add a `LICENSE` file).
STM32 HAL / BSP drivers in `Drivers/` remain under their original **STMicroelectronics licenses**.

---

<div align="center">

**Project Status:** Dashboard UI and vehicle simulation implemented ✔️
**Platform:** STM32N6570-DK  |  **Domain:** Embedded Systems · Automotive Electronics

Made with ❤️ and Embedded C · ⭐ Star this repo if you found it useful!

</div>

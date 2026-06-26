# STM32 Smart Energy Monitoring & Control System


### Embedded real-time energy monitoring system using STM32, SCT013-030, ZMPT101B, and ESP8266.

![Final Prototype Hero Image](IMAGES/final_prototype.jpg)

---
![STM32](https://img.shields.io/badge/STM32-Blue%20Pill-03234B.svg)
![Embedded C](https://img.shields.io/badge/Embedded%20C-Firmware-blue.svg)
![ESP8266](https://img.shields.io/badge/ESP8266-UART%20Communication-red.svg)
![ADC](https://img.shields.io/badge/ADC-12bit-orange.svg)
![RMS](https://img.shields.io/badge/RMS-Calculation-success.svg)
![Voltage](https://img.shields.io/badge/Voltage-220VAC-yellow.svg)
![Current](https://img.shields.io/badge/Current-Up%20to%2030A-blueviolet.svg)
![Relay](https://img.shields.io/badge/Relay-10A%20Load%20Control-critical.svg)
![PCB Design](https://img.shields.io/badge/PCB-Altium%20Designer-A5915F.svg)
![Status](https://img.shields.io/badge/status-completed-brightgreen.svg)
![License](https://img.shields.io/badge/license-MIT-green.svg)

## Project Overview

This repository houses the complete hardware and firmware files for an **STM32-based Smart Energy Monitoring & Control System**. The system is engineered to perform high-accuracy AC mains monitoring, real-time Root Mean Square (RMS) calculation of voltage and current waveforms, active power estimation, and automated/remote load switching. 

Developed as part of the **ECE346: Embedded Real-Time Systems** curriculum, the project emphasizes a rigorous, industry-grade approach to embedded firmware development. The firmware is written entirely in **Embedded C** utilizing a strict, decoupled **layered software architecture** implemented from scratch. 

The system features real-world hardware integration including:
- High-fidelity analog signal conditioning.
- Non-intrusive current sensing.
- Isolated voltage transformers.
- Deterministic signal acquisition.
- Cloud telemetry streaming via an ESP8266 co-processor.

---

## Features

- **High-Frequency Waveform Sampling**: Continuous analog sensing using the STM32's internal 12-bit ADC running at a stable sample rate.
- **Root Mean Square (RMS) Computation**: On-the-fly calculation of $V_{RMS}$ and $I_{RMS}$ over a deterministic sampling window to eliminate spectral leakage.
- **Active & Apparent Power Estimation**: Single-pass correlation computations of active power ($P$), apparent power ($S$), and Power Factor ($PF$).
- **Local Visualization**: 20x4 character LCD interface driven via I2C for local, real-time diagnostic reporting.
- **Automated/Remote Relay Control**: Cloud-connected relay load control system for remote switching and overload protection.
- **Robust Telemetry Protocol**: Lightweight UART serial protocol to stream real-time data to the ESP8266.
- **Cloud Blynk Integration**: NodeMCU-based Blynk firmware to publish energy telemetry and receive remote relay commands.
- **Self-Calibration & Noise Suppression**: Automatic startup DC offset calibration routines to compensate for component tolerances and bias drift.
- **Software Watchdog Recovery**: Independent Watchdog (IWDG) integration ensuring continuous system uptime and automatic crash recovery.

---

## Technical Specifications

- **Mains Operating Voltage**: 220V AC
- **AC Sensor Capability**: Up to 30A AC using the SCT013-030 non-invasive current transformer.
- **Theoretical Measurable Power**: 
  $$P_{max\_theoretical} = V_{RMS} \times I_{RMS\_sensor} = 220\text{V} \times 30\text{A} = 6600\text{W}$$
- **Controllable Power Boundary**: The current physical prototyping relay board is limited to a maximum switching capability of **10A**, meaning safe controllable load power is capped at:
  $$P_{max\_controllable} = 220\text{V} \times 10\text{A} = 2200\text{W}$$

---

## Hardware Used

| Component | Part / Package | Purpose / Description |
|---|---|---|
| **MCU** | STM32F103C8T6 (Blue Pill) | Main controller handling high-speed ADC sampling, calculations, and local UI. |
| **Current Sensor** | SCT013-030 | Non-invasive current transformer (0-30A range) providing galvanic isolation. |
| **Voltage Sensor** | ZMPT101B | Active single-phase AC voltage transformer module for isolated mains voltage sensing. |
| **WiFi Co-Processor** | ESP8266 DevKit (NodeMCU) | Handles cloud communication (Blynk IoT platform) and relays commands to the main board. |
| **Relay Module** | 2-Channel Relay Board (10A) | Switches the high-voltage AC mains line. Active-Low configured for safety. |
| **Local Display** | 20x4 LCD with PCF8574 | Character display showing live V, I, P, and accumulated energy (kWh) over I2C. |
| **Power Supply** | 5V SMPS | Main high-efficiency DC power supply feeding the system. |
| **Voltage Regulator** | AMS1117-3.3V | Steps down the 5V rail to a clean 3.3V analog and digital domain supply for the STM32. |

---

## System Architecture

The project is structured with strict hardware-software separation. The software layers isolate the high-level application logic from low-level register manipulations.

### 1. Embedded Software Architecture

The custom firmware is built upon a modular, layered stack that abstracts the hardware layers away from the application loops:

```
               +----------------------------------------+
               |        APP (EnergyApp, LCD_UI)         |
               +-------------------+--------------------+
                                   |
                                   v
               +----------------------------------------+
               |       SERVICES (RMS, Power, Delay)     |
               +-------------------+--------------------+
                                   |
                                   v
               +----------------------------------------+
               |   HAL DEVICES (SCT013, ZMPT, ESP, LCD) |
               +-------------------+--------------------+
                                   |
                                   v
               +----------------------------------------+
               |       MCAL (ADC, I2C, UART, GPIO)      |
               +-------------------+--------------------+
                                   |
                                   v
               +----------------------------------------+
               |          STM32 HAL / Hardware          |
               +----------------------------------------+
```

* **APP Layer**: Coordinates system execution. Orchestrates the super-loop, schedules display updates, and handles user actions (e.g., energy accum reset).
* **SERVICES Layer**: Handles the signal math, keeping 64-bit float cumulative structures to prevent rounding/truncation errors.
* **HAL DEVICES Layer**: Formats data for components, encapsulates hardware-specific gains, and handles device calibration.
* **MCAL Layer**: Direct interface to STM32 peripherals, isolating register configuration and polling/interrupt logic.

### 2. Hardware Block Diagram

```
                              +--------------------+
                              |  220V AC Mains In  |
                              +---+------------+---+
                                  |            |
                                  v            v
                           +------------+ +------------+
                           |  ZMPT101B  | | SCT013-030 |
                           |  Voltage   | |  Current   |
                           +-----+------+ +-----+------+
                                 |              |
                       Analog V  |              | Analog I
                       (0-3.3V)  v              v (0-3.3V)
                           +---------------------------+
                           |           PA0/PA1         |      I2C (PB6/PB7)
                           |        STM32 MCU          +-------------------> LCD 20x4
                           |      (Main Compute)       |
                           +-------------+-------------+
                                         |
                                         | UART (PA9/PA10)
                                         v
                           +---------------------------+      GPIO Output
                           |      ESP8266 NodeMCU      +-------------------> Relay Board
                           |     (WiFi Telemetry)      |                     (Load Control)
                           +---------------------------+
```

---

## Pin Configuration Table

Below is the complete peripheral mapping for the STM32F103C8T6 and ESP8266:

| Function | STM32 Pin | ESP8266 Pin | Pin Type | Protocol / Configuration |
|---|---|---|---|---|
| **Voltage Analog Input** | PA0 | - | Analog Input | ADC1 Channel 0 |
| **Current Analog Input** | PA1 | - | Analog Input | ADC1 Channel 1 |
| **Telemetry UART TX** | PA9 | RX (GPIO3) | Digital Output/Input | UART1 (115200 Baud, 8N1) |
| **Telemetry UART RX** | PA10 | TX (GPIO1) | Digital Input/Output | UART1 (115200 Baud, 8N1) |
| **LCD Data Line (SDA)** | PB7 | - | Open-Drain | I2C1 (100kHz Standard Mode) |
| **LCD Clock Line (SCL)** | PB6 | - | Open-Drain | I2C1 (100kHz Standard Mode) |
| **Energy Reset Button** | PB15 | - | Digital Input | Input Pull-Up (Active-Low) |
| **Relay Control Signal** | - | D1 (GPIO5) | Digital Output | Push-Pull (Active-Low Module) |

---

# ADC / RMS / Power Computation

The STM32 ADC operates with a unipolar input range of 0V–3.3V and therefore cannot directly sample bipolar AC waveforms. To solve this, both voltage and current sensing circuits are biased around a virtual midpoint:

```math
V_{bias} \approx \frac{V_{DDA}}{2} \approx 1.65V
```

This DC offset shifts the AC waveform into the measurable ADC range while preserving waveform shape for digital processing.

---

## 1. ADC Conversion & Signal Scaling

The STM32 uses a 12-bit ADC with a digital output range of:

```math
0 \le ADC \le 4095
```

Each sampled ADC value is converted into the equivalent instantaneous voltage present at the MCU pin:

```math
v_{pin}(t)=\frac{ADC_{value}}{4095}\times V_{DDA}
```

The sensor signals are then reconstructed by removing the DC bias offset and applying calibration scaling factors.

### Instantaneous Voltage

```math
v_{inst}(t)=\left(v_{pin\_V}(t)-v_{offset\_V}\right)\times K_V
```

### Instantaneous Current

```math
i_{inst}(t)=\left(v_{pin\_I}(t)-v_{offset\_I}\right)\times K_I
```

Where:

- \(K_V\) = voltage calibration coefficient derived from the ZMPT101B sensing stage
- \(K_I\) = current calibration coefficient derived from the SCT013-030 current transformer and burden resistor network

---

## 2. RMS Computation

Root Mean Square (RMS) values are calculated numerically using discrete sampled waveform data.

### Voltage RMS

```math
V_{RMS}=
\sqrt{
\frac{1}{N}
\sum_{k=1}^{N}
(v_{inst}[k])^2
}
```

### Current RMS

```math
I_{RMS}=
\sqrt{
\frac{1}{N}
\sum_{k=1}^{N}
(i_{inst}[k])^2
}
```

The firmware samples the analog channels at approximately:

```math
f_s = 2kHz
```

To improve accuracy and reduce spectral leakage, the acquisition window spans:

```math
100ms = 5 \text{ complete cycles at } 50Hz
```

with approximately:

```math
N = 200 \text{ samples}
```

per processing window.

---

## 3. Power Computation

### Active Power

Active (real) power is computed from the average instantaneous power product:

```math
P_{Active}=
\frac{1}{N}
\sum_{k=1}^{N}
(v_{inst}[k]\times i_{inst}[k])
```

### Apparent Power

```math
S_{Apparent}=V_{RMS}\times I_{RMS}
```

### Power Factor

```math
PF=\frac{P_{Active}}{S_{Apparent}}
```

---

## 4. Energy Accumulation

Energy consumption is accumulated over time using discrete integration:

```math
E[n]=E[n-1]+\frac{P_{Active}\times \Delta t}{3.6\times10^6}
```

Where:

- \(E\) is measured in kWh
- \(P_{Active}\) is measured in Watts
- \(\Delta t\) is measured in milliseconds

64-bit accumulation variables are used to improve long-term numerical stability and prevent overflow during extended operation.

---

## 5. Measurement Limits

The sensing stage currently supports:

- Up to **220V AC mains measurement**
- Up to **30A current sensing** using the SCT013-030 current transformer

The relay switching stage is currently limited to:

```math
10A @ 220V
```

resulting in a practical controllable load limit of approximately:

```math
P_{max}=220V\times10A=2200W
```

Although the sensing circuitry can monitor currents beyond 10A, relay-controlled operation is intentionally constrained by relay safety ratings.

---

## Engineering Challenges Faced

### 1. ACS712 Hall-Effect Sensor Instability
Initially, an ACS712 hall-effect sensor was chosen for current monitoring. However, bench tests revealed extreme sensitivity to nearby electromagnetic fields (SMPS and relay coils), causing fluctuating zero-load readings. The sensor also suffered from heat-induced drift.
* **Resolution**: Switched to a non-invasive split-core **SCT013-030 current transformer**. By measuring the alternating magnetic field around the conductor, it provided absolute galvanic isolation, eliminated thermal offset drift, and significantly improved the signal-to-noise ratio.

### 2. Breadboard Noise and Power Rail Isolation
High-speed digital operations of the STM32 and high-current TX bursts from the ESP8266 introduced substantial voltage ripple on the 3.3V analog rail, corrupting the ADC reference. This resulted in "ghost" current readings of up to $150\text{mA}$ at zero load.
* **Resolution**: Separated digital and analog grounds on the breadboard, introduced a bulk $470\mu\text{F}$ filter capacitor at the ESP8266 power rail, and placed $100\text{nF}$ decoupling caps directly across the STM32 $V_{DDA}$ pin. We also implemented an automatic startup calibration routine that samples the idle sensor lines 1,024 times at boot to dynamic-zero the offset bias.

### 3. ESP8266 Co-Processor Communication
The initial concept utilized an ESP-01 module running stock AT firmware commanded by the STM32. In practice, the AT parser was prone to lockups during high-frequency telemetry streaming and was sensitive to UART transmission timing.
* **Resolution**: Deployed a dedicated NodeMCU board. We wrote a custom, lightweight asynchronous parser in C++ for the ESP8266. The ESP8266 runs in a non-blocking configuration, reading UART telemetry frames from the STM32, updating its local cache, and pushing them to the Blynk cloud at a rate of 1Hz to avoid cloud rate-limiting.

### 4. Relay Switching Limitations
The sensors are rated for up to 30A ($6600\text{W}$). However, standard hobbyist relay modules are rated for a maximum resistive load of 10A at 220V AC.
* **Resolution**: Documented a firm software current limit in the firmware. If the calculated RMS current exceeds 9.5A, the STM32 initiates a safety relay shutdown, sending an emergency interrupt frame to the ESP8266.

---

## Project Photos

### 1. System Integration & Hardware Validation
| Final System Prototype | Internal Wiring & Chassis Assembly |
|---|---|
| ![Final Prototype](IMAGES/final_prototype.jpg) | ![Internal Assembly](IMAGES/internal_assembly.jpg) |
| *Fully integrated prototype displaying telemetry values.* | *Secure wiring showing isolated AC mains terminal blocks.* |

### 2. Prototype Development Stages
| Breadboard Validation Stage | Firmware Flashing & IDE Debugging |
|---|---|
| ![Breadboard Stage](IMAGES/breadboard_stage.jpg) | ![Firmware Debugging](IMAGES/firmware_debugging.jpg) |
| *Early signal validation and sensor bias verification.* | *System debugging using STM32CubeIDE and ST-Link V2.* |

### 3. Display Outputs & PCB Design
| LCD Live Telemetry Display | Altium PCB Design 3D Render |
|---|---|
| ![LCD Measurements](IMAGES/lcd_measurements.jpg) | ![PCB Render](IMAGES/pcb_render.png) |
| *Real-time voltage, current, power, and energy measurements.* | *3D model of the planned custom energy meter PCB.* |

### 4. PCB Layout Details
| 2D PCB Layout (Front) | 2D PCB Layout (Back) | PCB Routing (Editing Stage) |
|---|---|---|
| ![PCB Layout Front](IMAGES/pcb_front.png) | ![PCB Layout Back](IMAGES/pcb_back.png) | ![PCB Editing](IMAGES/pcb_editing.png) |
| *Top layer routing and silk screen overlay.* | *Bottom layer ground planes and power routing.* | *Altium routing trace layout and board dimensions.* |

---

## Repository Structure

```text
Digital_Energy_Meter/
├── APP/                      # High-level application & UI logic
│   ├── EnergyApp.c/.h        # Orchestrates sampling and state transitions
│   └── LCD_UI.c/.h           # UI screens, menu navigation, and cache
├── MCAL/                     # Microcontroller Abstraction Layer
│   └── ADC/                  # Polling ADC driver & waveform sampler
│       ├── ADC.c/.h
│       └── adc_utils.c/.h
├── HAL_DEVICES/              # Hardware Abstraction Layer for external components
│   ├── ACS712/               # Current sensor driver (legacy/reference)
│   ├── ZMPT101B/             # Voltage transformer sensor driver
│   ├── ESP8266/              # Telemetry communication interface
│   ├── LCD/                  # Character display driver (HD44780 I2C)
│   └── BUTTON/               # Debounced input button driver
├── SERVICES/                 # Shared calculation & configuration services
│   ├── rms.c/.h              # Numerical RMS accumulator
│   ├── power.c/.h            # Active/Apparent Power and PF calculator
│   ├── delay.c/.h            # Microsecond delay utilities
│   ├── StdTypes.h            # Standard types & return code definitions
│   └── system_config.h       # Single source of truth for constants and calibrations
├── ESP8266_Blynk/            # NodeMCU (ESP8266) firmware Blynk client
│   └── ESP8266_Blynk.ino
├── PCB_Design/               # Altium Designer schematics & board files
├── datasheets/               # Technical documentation for sensors & ICs
├── IMAGES/                   # Rendered repository assets
├── Core/                     # CubeMX auto-generated initialization files
├── Drivers/                  # STM32 HAL Library
├── Debug/                    # Local STM32CubeIDE project build directory
├── README.md                 # Project presentation file
└── .gitignore                # Git exclusion configuration
```

---

## Future Improvements

- **Fabricated PCB Assembly**: Migrate from breadboard validation to a dual-layer fabricated PCB (Altium design files are available in `PCB_Design/`).
- **DMA-based ADC Sampling**: Transition from polling-mode ADC reads to Timer-triggered DMA transfers to decrease CPU overhead and achieve sample frequencies up to $10\text{kHz}$.
- **Isolated Power Stage**: Integrate optical isolation (optocouplers) for the relay control line and isolated SMPS modules to improve high-voltage user safety.
- **EEPROM/Flash Energy Storage**: Log accumulated energy consumption (kWh) to the STM32's internal flash to persist data across power cycles.
- **Local Waveform Capture**: Stream raw voltage/current waveform buffers over UART to a custom PC GUI for harmonic analysis.

---

## Lessons Learned

- **Decoupled Hardware/Software Design**: The use of a strict layered architecture made troubleshooting easy. MCAL and HAL layers could be validated independently before integration with the math services.
- **Mains Voltage Safety**: Working directly with 220V mains requires extensive use of galvanic isolation. Active transformers (ZMPT) and current transformers (SCT) are critical for protection of low-voltage microcontrollers.
- **Precision Loss in Accumulators**: 32-bit floats (`float`) lose precision over long durations at high sampling rates. Implementing calculation services using 64-bit doubles (`double`) was a requirement to ensure stability of accumulated energy readings.
- **Signal Integrity in Mixed-Signal Layouts**: Placing high-frequency RF components (ESP8266) close to high-impedance analog sensor traces introduces notable EMI, which must be solved by robust filtering and structural separation.

---

## Tools & Technologies

- **IDE**: STM32CubeIDE (v1.12+), Arduino IDE (for ESP8266 co-processor)
- **Programming Language**: Embedded C (C99), C++ (ESP8266 co-processor)
- **Framework/SDK**: STM32 HAL (Hardware Abstraction Layer)
- **Hardware Design**: Altium Designer (Schematics & PCB Layout)
- **Debugging Tools**: ST-Link V2, Tektronix Oscilloscope, Digital Multimeter
- **Cloud Platform**: Blynk IoT Cloud

---

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

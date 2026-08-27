# ⚡ Precision Voltage and Current Meter

![Status](https://img.shields.io/badge/status-prototype-f4a261?style=flat-square)
![STM32](https://img.shields.io/badge/STM32F411-03234B?style=flat-square&logo=stmicroelectronics&logoColor=white)
![C](https://img.shields.io/badge/C-00599C?style=flat-square&logo=c&logoColor=white)
![STM32CubeIDE](https://img.shields.io/badge/STM32CubeIDE-03234B?style=flat-square&logo=stmicroelectronics&logoColor=white)
![SolidWorks](https://img.shields.io/badge/SolidWorks-E2231A?style=flat-square&logo=dassaultsystemes&logoColor=white)

## 📌 Project Overview

This project is an STM32-based precision voltage and current meter designed to measure low current and DC voltage without using dedicated current or voltage sensor modules. It uses an INA333 precision instrumentation amplifier, carefully selected resistor networks, and the STM32's internal ADC for signal acquisition and measurement processing.

The system is designed to cover a current range of **1 µA–100 mA** with **0.1 mA resolution** and a voltage range of **1–12 V** with **0.1 V resolution**.

> **Note:** This is an engineering prototype. Its performance depends on calibration, component tolerances, noise, and the measurement conditions, and it is not certified test equipment.

## ✨ Main Features

- Measures current across a designed range of 1 µA–100 mA
- Measures DC voltage across a designed range of 1–12 V
- Uses an INA333 precision instrumentation amplifier
- Uses resistor networks instead of dedicated measurement-sensor modules
- Performs signal acquisition using the STM32 internal ADC
- Processes measurement data using embedded C firmware
- Includes a custom enclosure designed in SolidWorks

## ⚙️ Hardware

| Component | Purpose |
|---|---|
| STM32F411CEU6 Black Pill | Main controller, ADC acquisition, and measurement processing |
| INA333 instrumentation amplifier | Amplifies low-level differential measurement signals |
| Precision resistor networks | Provide signal scaling and current/voltage measurement paths |
| Analog conditioning circuit | Prepares the input signal for the STM32 ADC |
| Custom enclosure | Protects and organizes the measurement hardware |

## 💻 Software & Tools

- Embedded C
- STM32CubeIDE
- STM32CubeMX configuration
- SolidWorks for enclosure design
- Git and GitHub for version control

## 🔄 Measurement Process

1. The input current or voltage passes through the appropriate resistor network.
2. The analog circuit scales and conditions the resulting measurement signal.
3. The INA333 amplifies low-level differential signals where required.
4. The STM32 ADC samples the conditioned analog voltage.
5. The firmware converts the ADC reading into the corresponding current or voltage value.
6. Calibration factors are applied to reduce measurement error.

## 📏 Designed Measurement Specifications

| Quantity | Designed Range | Resolution |
|---|---:|---:|
| Current | 1 µA–100 mA | 0.1 mA |
| Voltage | 1–12 V | 0.1 V |

## 🚧 Development Progress

| Task | Status |
|---|---|
| Analog measurement circuit | Developed |
| STM32 firmware | Developed |
| ADC measurement processing | Developed |
| Calibration and accuracy testing | Ongoing |
| SolidWorks enclosure | Designed |

## 🎥 Media

Circuit images, enclosure renders, prototype photographs, and demonstration videos will be added as documentation progresses.

## 🚀 Future Work

- Perform detailed calibration across the full measurement ranges
- Quantify accuracy, linearity, repeatability, and noise performance
- Improve input protection and measurement stability
- Refine the enclosure and connector arrangement
- Develop a compact custom PCB for the complete measurement system

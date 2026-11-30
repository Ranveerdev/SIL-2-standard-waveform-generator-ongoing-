# SIL-2-standard-waveform-generator-ongoing-

# SIL 2-Grade Waveform Generator (Functional Safety Architecture)

## 📌 Project Overview
This repository contains the hardware and bare-metal firmware for a safety-critical industrial waveform generator. Designed for high-reliability environments (process control, medical devices, aerospace test benches), the system targets **IEC 61508 Safety Integrity Level 2 (SIL 2)**.

Unlike hobbyist signal generators, this system is built on the principle that **failure must be predictable and safe**. It implements a dual-channel architecture, hardware-level fault detection, and a diagnostic coverage system.

## 🛡️ Functional Safety & Reliability Features
To meet the strict diagnostic coverage (DC) required for SIL 2, the following fault-tolerant architectures have been implemented:

*   **External Watchdog (IWDG):** Independent hardware watchdog (e.g., TPS3431) that resets the MCU if the main loop hangs or misses a heartbeat window.
*   **Brown-Out Detection (BOD):** Prevents corrupted flash memory writes and undefined logic states during power supply sags.
*   **Clock Security System (CSS):** Monitors the primary HSE (High-Speed External) crystal. If the clock fails, the hardware automatically fails over to the internal HSI oscillator and triggers a safe-state shutdown.
*   **Redundant I2C Heartbeats:** Continuous CRC-checked communication between the main control MCU and the signal generator DAC.
*   **Op-Amp Hysteresis & Filtering:** Analog output stage includes hardware low-pass filtering to prevent transient spikes, ensuring the output stays within safe voltage/current limits.

## ⚙️ System Architecture
*   **Microcontroller:** STM32 (ARM Cortex-M) running bare-metal C. No RTOS, to ensure deterministic timing.
*   **Output Stage:** 16-bit DAC with an analog reconstruction filter and current-limiting buffer.
*   **User Interface:** Minimalist control interface with an emergency stop (E-Stop) line directly wired to the hardware shut-off relay (bypassing the MCU for ultimate fail-safe).

## 🧪 Fault Injection Testing (FIT)
*Status: In Progress*
To prove SIL 2 compliance, the firmware is subjected to hardware fault injection:
1.  **Clock Failure:** Physical disconnection of the HSE crystal. Expected result: Safe-state activation < 10ms.
2.  **Memory Corruption:** Injecting bit-flips into the SRAM to test the stack-canary and MPU (Memory Protection Unit) responses.
3.  **Voltage Sag:** Dropping VDD below 2.8V to verify BOD resets the MCU safely without outputting garbage signals.

## 📐 Standards & Compliance (Target)
*   **IEC 61508:** Functional Safety of E/E/PE Safety-related Systems.
*   **IEC 61000-4:** EMC/ESD transient immunity (pending physical board testing).


## ⚠️ Disclaimer
This is an ongoing R&D project. The architecture is designed to *meet* SIL 2 requirements, but formal TÜV/Exida certification requires third-party audit and physical validation.

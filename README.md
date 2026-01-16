# Kitchen Timer Project (FRDM-KL05Z)

A simple, embedded kitchen timer implementation based on the **NXP MKL05Z4** microcontroller (FRDM-KL05Z board). This project demonstrates the use of GPIO interrupts, PWM for sound generation, and PIT timer for precise timekeeping.

## 📋 Features

* **Time Setting:** Increment time by 60-second intervals using a dedicated button.
* **Countdown:** Precise second-by-second countdown on an LCD 1602 display.
* **Audio Alarm:** Plays a melodic arpeggio (C Major) using PWM when the timer reaches zero.
* **Visual Feedback:** LED blinks when the alarm is active.
* **Controls:** Start/Pause and Reset functionality.

## 🛠 Hardware Requirements

* **Microcontroller:** NXP MKL05Z4 (FRDM-KL05Z)
* **Display:** LCD 16x2 (HD44780 controller)
* **Actuators:** Passive Buzzer (Speaker), Red LED
* **Input:** 3x Tactile Switches (Push buttons)

## 🔌 Pin Configuration

Based on the `main.c` definitions:

| Component | Function | Pin / Port | Notes |
| :--- | :--- | :--- | :--- |
| **Button 1** | SET (+1 min) | `PTB1` | Pull-up enabled |
| **Button 2** | RESET | `PTB2` | Pull-up enabled |
| **Button 3** | START/PAUSE | `PTB5` | Pull-up enabled |
| **Buzzer** | Audio Output | `PTB7` | TPM0 Channel 2 (PWM) |
| **LED** | Alarm Indicator | `PTB8` | Active High |
| **LCD** | Display | *Defined in lib* | See `lcd1602.h` |

## ⚙️ Technical Details

The project is written in **C** using CMSIS register-level programming (no high-level HAL, ensuring low overhead).

* **PWM (Pulse Width Modulation):** Used on `PTB7` to generate square waves of specific frequencies for musical notes.
* **PIT (Periodic Interrupt Timer):** Configured to trigger an interrupt every 1 second for the countdown logic.
* **State Machine:** The main loop handles the logic states: `IDLE`, `SET`, `RUN`, and `DONE`.

## 🚀 How to Use

1.  **Power on:** The LCD shows "IDLE 00:00".
2.  **Set Time:** Press **SET** (PTB1) to add minutes (e.g., 01:00, 02:00).
3.  **Start:** Press **START** (PTB5) to begin the countdown. Press again to **PAUSE**.
4.  **Alarm:** When the timer hits 00:00, the melody plays and the LED blinks.
5.  **Reset:** Press **RESET** (PTB2) at any time to return to IDLE and silence the alarm.

## 📂 Project Structure

* `main.c`: Core logic, state machine, and hardware initialization.
* `lcd1602.h/c`: Driver for the LCD display.
* `timer.h/c`: PIT timer configuration.
* `MKL05Z4.h`: Device header file.

## 🔌 Connections

The system is designed for the **FRDM-KL05Z** microcontroller. Below is the wiring pinout for all connected peripherals.

### 🔊 Speaker (Waveshare)
| FRDM-KL05Z | Speaker |
| :--- | :--- |
| GND | GND |
| 5V | 5V |
| **PTB7** | Audio In |

### 📺 LCD Display (I2C)
| FRDM-KL05Z | I2C Adapter |
| :--- | :--- |
| GND | GND |
| 5V | VCC |
| **PTB3** | SCL |
| **PTB4** | SDA |

### ⌨️ 4x4 Matrix Keypad
| FRDM-KL05Z | Keypad |
| :--- | :--- |
| GND | R1 |
| **PTB1** | C1 |
| **PTB5** | C2 |
| **PTB2** | C3 |

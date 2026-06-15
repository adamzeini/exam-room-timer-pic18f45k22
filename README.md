# Exam Room Timer using PIC18F45K22

A microcontroller-based **Exam Room Timer** built using the **PIC18F45K22**.
The system manages a **1 hour and 30 minute countdown** with pause/resume control, warning alerts, extra time, reset functionality, LCD messages, buzzer feedback, and EEPROM-based power-cut recovery.

---

## Overview

The timer starts from **90:00 minutes** and counts down once the Start button is pressed.
The remaining time is displayed using a BCD 7-segment display, while the LCD shows the current system status.

The project is implemented as a finite state machine with the following states:

* **Idle**
* **Running**
* **Paused**
* **Warning**
* **Finished**
* **Extra Time**

---

## Features

* 90-minute countdown timer
* BCD 7-segment display output
* LCD status messages
* Start, Reset, and Extra Time push buttons
* Pause/Resume switch
* Green, yellow, and red LED indicators
* Buzzer alerts for different timer events
* Last 5 minutes warning mode
* Extra time mode that adds 5 minutes
* EEPROM saving and restoring after power cut
* Timer0 interrupt-based timing

---

## Hardware Components

* PIC18F45K22 microcontroller
* BCD 7-segment display
* LCD display
* Start push button
* Reset push button
* Extra Time push button
* Pause switch
* Green LED
* Yellow LED
* Red LED
* Buzzer

---

## Pin Mapping

| Signal         | PIC Port Bit     | Description                       |
| -------------- | ---------------- | --------------------------------- |
| StartPB        | RB0              | Active-low Start push button      |
| ExtraPB        | RB1              | Active-low Extra Time push button |
| ResetPB        | RB2              | Active-low Reset push button      |
| PauseSW        | RB3              | Active-low Pause switch           |
| Green LED      | RC0              | Running indicator                 |
| Yellow LED     | RC1              | Paused indicator                  |
| Red LED        | RC2              | Warning / Finished indicator      |
| Buzzer         | RE0              | Audio output                      |
| Digit Select   | RA0–RA3          | 7-segment digit selection         |
| Minutes Output | PORTD            | BCD minute digits                 |
| Seconds Output | RB7–RB4, RC7–RC4 | BCD seconds digits                |

---

## State Description

| State      | Function                                  |
| ---------- | ----------------------------------------- |
| Idle       | Timer is set to 90:00 and waits for Start |
| Running    | Countdown is active and green LED is ON   |
| Paused     | Countdown stops and yellow LED is ON      |
| Warning    | Last 5 minutes, red LED flashes           |
| Finished   | Countdown reaches 00:00, red LED stays ON |
| Extra Time | Adds 5 minutes and resumes countdown      |

---

## Timing

Timer0 is configured to generate a **5 ms interrupt**.
The software counts 200 Timer0 interrupts to generate a **1 second time base**:

```text
200 × 5 ms = 1 second
```

This one-second flag is then used to decrement the remaining exam time.

---

## EEPROM Recovery

EEPROM is used to save:

* Current state
* Remaining time
* Power-cut status

If power is interrupted during operation, the system restores the saved countdown state after power returns.

---

## How to Run

1. Open the project in MPLAB X IDE.
2. Select the PIC18F45K22 microcontroller.
3. Add the source code and required header files.
4. Build the project.
5. Load the generated HEX file into Proteus.
6. Run the simulation.

---

## Author

**Adam Zeini**

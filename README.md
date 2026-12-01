# Warehouse conveyor station controller

An 8-bit AVR simulation of a queued single sorting station. A photoeye queues a package classification; one queued item is serviced per second. Rejected packages move a servo to 90 degrees for 350ms. This is a station scheduling model, not a spatially accurate model of multiple packages moving on a physical belt.

## Run and demonstrate

Use the root README's Wokwi instructions. Serial monitor: 115200 baud, commands may include a newline.

1. Send `S`: state 1 (RUN), motor-demand LED PWM 180/255; green status light.
2. Set the classification potentiometer to its lower half. Press and release blue PHOTOEYE for about 100ms. After one second, completed increases by one; servo stays at 0 degrees.
3. Set classification above the midpoint. Press and release PHOTOEYE. The next serviced package actuates the servo to 90 degrees for 350ms.
4. Hold PHOTOEYE for more than 1.5 seconds: state 2, JAM, PWM zero, red status. Release it and send `R`: state 0. Send `S` to restart.
5. While running, press red ESTOP: a latched fault stops output without debounce delay. Release ESTOP: fault remains. Press green RESET or send `R`, then send `S`.
6. Send `X`: immediate software stop, pending queue cleared. `R` does not start a stopped machine.

Queue capacity is 16 classifications; overflow faults and clears the queue instead of silently losing package order. Classification is sampled at the debounced photoeye rising edge. Commands are case sensitive.

## Pin map / virtual BOM

| Device | AVR pin |
|---|---|
| Photoeye button (active low with internal pull-up) | D2 |
| PWM demand LED through 330 ohm | D3 |
| Emergency input, active low | D4 |
| Reset button, active low | D5 |
| Servo PWM | D6 |
| 74HC595 STCP / DS / SHCP | D10 / D11 / D13 |
| LCD SDA / SCL | A4 / A5 |
| Classification potentiometer SIG | A0 |
| UART RX / TX | D0 / D1 (serial monitor) |

Uno, servo, LCD, one 74HC595, 4 LEDs, 4 x 330 ohm, 3 buttons, one potentiometer, one logic analyzer. All supplies in the virtual circuit are 5V. Status Q0 idle, Q1 running, Q2 fault. Servo and PWM demand are independent outputs. Do not power a real servo or motor from an MCU pin.

## Architecture

Inputs -> debounce / immediate ESTOP -> controller state machine -> fixed FIFO -> timed service -> PWM + servo + I2C LCD + SPI status + UART.

No dynamic allocation in the control core. All timer comparisons use unsigned subtraction to tolerate millis() rollover. The control loop avoids delay(); the LCD adapter uses bounded HD44780 enable/setup waits. LCD/serial activity still consumes loop time: response latency must be measured in the MCU simulator and on eventual hardware.

Known limitations: ESTOP is a software demonstration, not a safety-rated circuit; no independent hardware cutoff, watchdog supervisor, encoder, motor model, product tracking or persistence. Jam time and transport time are demo constants.

This is an IoT meteostation built with an Arduino Nano. It collects environmental data and displays the following parameters: CO2 level, temperature (T), humididty (H), pressure (P), rain chance (RC), and graphs of CO2 levels for the past 1 hour and 1 day.

Components used:
Arduino Nano
BME280 (P, T and H sensor)
SCD40 (CO2, T and H sensor)
2 * 220Ohm resistors
Red and Yellow LEDs
Tactile Button (sensor button)
LCD1602 display with I2C module

The station has 4 modes that can be cycled by clicking the button:
Mode 0 displays CO2, T and H.
Mode 1 displays P and RC.
Mode 2 displays a 1-hour CO₂ graph and its average.
Mode 3 displays a 1-day CO₂ graph and its average.

The CO₂ graphs are represented as bar charts with 16 columns. The 1-hour graph updates every 3.75 minutes (60/16), and the 1-day graph updates every 1.5 hours (24/16).

The RC is estimated based on the pressure values.

LED Behavior (CO2 Levels):
900–1500 ppm: Yellow LED blinks every 1000 ms.
1500–2500 ppm: Red LED blinks every 1000 ms.
Above 2500 ppm: Red LED blinks every 100 ms.

Note: The LEDs were removed when the circuit was mounted in a box, but the code still includes their logic.


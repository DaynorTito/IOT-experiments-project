# NTC Temperature Display with LCD (I2C)

### Description

This project measures ambient temperature using an NTC thermistor connected to an Arduino and displays the result on a 16x2 I2C LCD screen. The temperature is also printed to the Serial Monitor for debugging or monitoring purposes.
The conversion from analog sensor data to degrees Celsius is performed using the Beta parameter equation, which is specific to the NTC thermistor used.

The system updates the temperature reading every 2 seconds.

### Project Structure

- diagram.json – Circuit wiring diagram for the Wokwi simulator.

- libraries.txt – List of required Arduino libraries.

- sketch.ino – Main Arduino source code.

- wokwi-project.txt – Wokwi simulation project reference file.

### Required Components

- Arduino Uno (or compatible board)

- 10kΩ NTC thermistor

- 10kΩ resistor (voltage divider)

- I2C 16x2 LCD display (address 0x27)

- Breadboard and jumper wires

### Required Libraries

List these libraries in libraries.txt:

- Wire
- LiquidCrystal_I2C

### How It Works

1. The analog signal from the NTC thermistor is read through pin A0.

2. The Arduino calculates the temperature in Celsius using the thermistor’s Beta value (typically 3950).

3. The temperature is displayed on the LCD and printed to the Serial Monitor.

4. The reading updates every 2 seconds.

### Simulation

This project is compatible with Wokwi, an online Arduino simulator.
To test it, open the wokwi-project.txt file or import the project directly into Wokwi.
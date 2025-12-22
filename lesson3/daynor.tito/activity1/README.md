

# ESP32 Temperature and Humidity Monitor (DHT22)

## Description

This project reads **temperature** and **humidity** data from a **DHT22 sensor** connected to an **ESP32** board. The data is displayed in the **Serial Monitor** for real-time observation.
The program periodically collects sensor readings and prints them in a clear format. It also includes error handling in case the DHT22 sensor fails to respond.

---

## Project Structure

* **diagram.json** – Circuit wiring diagram for the Wokwi simulator.
* **libraries.txt** – List of required Arduino libraries.
* **sketch.ino** – Main Arduino source code.
* **wokwi-project.txt** – Wokwi simulation project reference file.

---

## Required Components

* ESP32 development board
* DHT22 temperature and humidity sensor
* 10kΩ pull-up resistor (optional, depending on module)
* Breadboard and jumper wires

---

## Required Libraries

List these libraries in `libraries.txt`:

```
DHT sensor library
Adafruit Unified Sensor
```

---

## How It Works

1. The DHT22 sensor is connected to **GPIO 4** on the ESP32.
2. The program initializes the sensor and serial communication at **115200 baud**.
3. Every **2 seconds**, it reads temperature (°C) and humidity (%).
4. If the sensor reading fails, an error message is printed to the Serial Monitor.
5. Valid readings are displayed in the format:

   ```
   Temp: 25.3 °C   Hum: 60.4 %
   ```

---

## Simulation

This project is compatible with **Wokwi**, an online simulator for microcontroller projects.
To simulate, open the `wokwi-project.txt` file or import the project directly into the Wokwi interface.

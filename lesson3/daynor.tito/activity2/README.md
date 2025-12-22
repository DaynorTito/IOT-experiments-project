

# IoT Temperature Monitoring System using ESP32, DHT22, and ThingSpeak

This project demonstrates a complete IoT data flow: reading a temperature value from a DHT22 sensor, connecting an ESP32 microcontroller to the internet, sending the sensor data to a cloud platform (ThingSpeak) using an HTTP GET request, and visualizing the temperature in real time through an online graph. The system was developed and tested using the Wokwi simulator, which provides a virtual ESP32 and DHT22 without requiring physical components.

---

## Project Overview

The main goal of this project is to show how an IoT device collects data locally and sends it to a cloud service for remote monitoring.
The ESP32 performs the following tasks:

1. **Connect to a WiFi network**
   The device uses the built-in WiFi module to join a network. In the simulator, the network is Wokwi-GUEST.

2. **Read temperature using a DHT22 sensor**
   The DHT22 is a digital temperature and humidity sensor. In this project, only the temperature value is used.

3. **Send the temperature to ThingSpeak**
   ThingSpeak is a cloud IoT platform that stores data in channels.
   The ESP32 sends data by making an **HTTP GET request** to the ThingSpeak API URL.

4. **Receive and display the server response**
   The serial monitor shows the HTTP status code from ThingSpeak.
   A “200 OK” response confirms that the data was successfully uploaded.

5. **Update the reading every 15 seconds**
   ThingSpeak requires a minimum delay of 15 seconds between uploads.

---

## Components Used

### **ESP32**

A WiFi-enabled microcontroller. It is responsible for:

* Managing WiFi connection
* Running the program logic
* Sending HTTP requests
* Reading sensor data

### **DHT22 Sensor**

A digital sensor used to measure:

* Temperature
* Humidity
  This project only uses the temperature output.

### **ThingSpeak**

A cloud platform designed for IoT data storage and visualization.
The project uses:

* A **Channel ID** to identify the storage channel
* A **Write API Key** to authorize the incoming data
* The "Field1" graph to display the temperature values

---

## What the Code Does (Step-by-Step)

1. **Includes libraries** for WiFi and the DHT sensor.
2. **Defines WiFi credentials**, the ThingSpeak server address, and API Key.
3. **Initializes the DHT22** on pin 15.
4. **Starts the serial monitor** for debugging.
5. **Connects to WiFi**, printing dots until the connection is successful.
6. **Reads the temperature** value from the DHT22 sensor.
7. **Builds the ThingSpeak URL**, adding the API key and the temperature value.
8. **Sends an HTTP GET request** to the ThingSpeak API.
9. **Prints the HTTP response** to confirm if the data was accepted.
10. **Waits 15 seconds**, then repeats the entire cycle.

---

## How the Data Flow Works

```
DHT22 Sensor → ESP32 → WiFi Network → ThingSpeak Cloud → Real-Time Graph
```

* The sensor measures the temperature.
* The ESP32 reads the sensor output.
* The ESP32 uses WiFi to send the data to the internet.
* ThingSpeak receives, stores, and plots the data.
* The user can check the graph from any device.

---

## Files Included

* Full source code for ESP32 (C++)
* Flowchart describing the system logic
* Screenshots of serial output and ThingSpeak graph
* Short explanation and reflection for the assignment

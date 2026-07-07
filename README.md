# Smart IoT Security & Hybrid Cloud Automation System

An advanced, multi-sensor Internet of Things (IoT) firmware developed in **C++** using the **ESP32** microcontroller. The system features a local state-driven security interface via a matrix keypad and coordinates a parallel data pipeline syncing environmental telemetry to both **Firebase Realtime Database** and **ThingSpeak** via HTTP REST architecture.

## 🔗 Live Simulation
Experience the live hardware architecture and interact with the firmware controls directly in your browser:
👉 **[Run the Live Interactive Simulation on Wokwi](https://wokwi.com/projects/448626217099519629)**

---

## ⚙️ Firmware Architecture & Logic Breakdown

### 1. State-Driven Security Authentication
The system manages local security access through a dynamic keypad authentication layer:
*   **Default Secret Key:** Protected by a local string variable (`"1234"`).
*   **Access States:** Transitions seamlessly between `Locked`, `Authorized`, and `Denied`.
*   **Control Keys:** 
    *   `#` acts as the submission key to validate the typed sequence.
    *   `*` triggers an immediate system lockdown, clearing current memory buffers.
*   **Visual Feedback:** Real-time updates of the authentication state and obfuscated entries are printed dynamically onto a local **16x2 LCD Panel via the I2C protocol (Address: `0x27`)**.

### 2. Environmental Automation Loops (Non-blocking Tasks)
The main execution loop checks environmental factors concurrently and executes local actuator overrides:
*   **Smart Dark-Boundary Lighting:** Reads lighting values via an **Analog Photoresistor (LDR)** on Pin 34 and physical movement via a **PIR Motion Sensor** on Pin 15. The system triggers the ambient LED (Pin 2) to turn **ON** *only* if the room is dark (Value < 2000) **AND** human motion is high.
*   **Automated Smoke/Gas Defense:** Continuously parses environmental gas particles using the **MQ-2 Sensor (Pin 32)**. If toxic particles exceed a calibrated threshold of **900**, the firmware immediately takes an interrupt-like defensive action: overrides the LCD screen to flash `!!! GAS ALERT !!!` and illuminates a high-visibility Red Alarm LED (Pin 4).
*   **Ultrasonic Boundary Distance Calculations:** Measures physical proximity using the **HC-SR04 Sonic Sensor** via precise microsecond trigger pulses (Pins 5 & 18). Proximity is computed inside the loop using the acoustic speed constant:
    $$\text{Distance (cm)} = \frac{\text{Pulse Duration} \times 0.034}{2}$$

---

## ☁️ Dual-Cloud Synchronous Data Pipeline

The system runs a dual-cloud upload routine every **15,000ms (15 seconds)** to preserve network bandwidth while providing robust redundancy:

### A. ThingSpeak Data Structuring
Telemetry data is systematically mapped into standard fields via direct API URL generation and pushed through a non-blocking `HTTP GET` request:
*   `field1`: Light Intensity (LDR)
*   `field2`: Human Motion Binary (PIR)
*   `field3`: Precise Distance in cm (Ultrasonic)
*   `field4`: Gas Particle Density (MQ-2)
*   `field5`: Binary Security Status (`1` for Authorized, `0` for Locked/Denied)

### B. Firebase Realtime Database Pushes
Concurrently, the firmware serializes a JSON payload containing raw technical metrics along with automated backend metadata. It executes an `HTTP POST` request containing:
*   Structured keys: `lightValue`, `motionDetected`, `distance`, `gasLevel`, `authStatus`, and `ledStatus`.
*   An injected automated Firebase server-side timestamp metadata property (`{".sv": "timestamp"}`) for strict timeline auditing.

---

## 🛠️ Hardware Hardware Manifest & Wire Map
*   **ESP32 NodeMCU Development Board** (WiFi Core handles network stack handshakes)
*   **HC-SR04** Ultrasonic Proximity Transceiver
*   **PIR (HC-SR501)** Infrared Motion Sensor
*   **MQ-2** Electrochemical Gas/Smoke Sensor
*   **LDR** Photoresistor Circuit (Analog Telemetry Input)
*   **4x4 Matrix Keypad** (Mapped through Pins 13, 12, 14, 27 for rows and 26, 25, 33, 19 for columns)
*   **16x2 LCD Display Grid** (Interfaced via I2C `Wire` protocol)
*   Dual Independent Diagnostic LEDs (Pins 2 & 4)
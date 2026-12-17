# Ergonomic Posture & Distance Monitor (ESP32-CAM)

A standalone, non-intrusive physical workspace companion built with an **AI-Thinker ESP32-CAM** to help computer users maintain healthy sitting posture and screen distance—without requiring desktop software, mobile apps, or intrusive screen pop-ups.

Developed as part of the **TICT 2153 — Human Computer Interaction (HCI)** Mini Group Project (Group No. 05).

---

## 🎯 Problem Statement

University students, software developers, and office workers often sit in front of screens for more than 4 hours a day. Subconscious slouching and leaning forward lead to neck, back, and spinal strain. While desktop and mobile reminder apps exist, they cause **notification fatigue** and are easily dismissed, muted, or ignored.

## 💡 Solution

This device acts as an **ambient physical desk companion**. Using the built-in **OV2640 camera** on the ESP32-CAM, it performs lightweight, edge-based **center-frame grayscale pixel intensity analysis** to detect proximity changes in real time—preserving user privacy and requiring zero host CPU resources.

### Key Features
- **Standalone Edge Processing:** Runs natively on the ESP32-CAM (no PC software or cloud connection required).
- **Privacy-First Vision:** Processes low-resolution (`QQVGA`) grayscale brightness locally in RAM; no images are saved or transmitted.
- **Auto-Baseline Calibration & Dynamic Thresholding:** Automatically adapts to your desk height, monitor position, and room lighting upon power-on.
- **Parallax-Aware Enclosure:** Features a built-in **12° upward tilt** to naturally align with the user's upper torso.
- **3-Tier Progressive Feedback System:** Prevents alert fatigue by escalating warnings gradually.

---

## 🚦 3-Tier Progressive Alert System

| Tier | User State | Visual Feedback (RGB LED) | Audio Feedback (Buzzer) | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| **Tier 1** | Good posture / Safe distance | **Green** | Off | Passive reassurance |
| **Tier 2** | Leaning too close / Poor posture | **Blue** | Off | Immediate soft visual nudge |
| **Tier 3** | Persistent poor posture (> 3 min) | **Red** | Brief beep | Escalated alert to break prolonged static posture |

---

## 🛠️ Hardware Components

- **ESP32-CAM** (AI-Thinker module with OV2640 camera)
- **Common Cathode RGB LED** (with current-limiting resistors)
- **Active Buzzer**
- **Breadboard & Jumper Wires**
- **USB-C / Micro-USB** power supply (5V)
- **Compact Desktop Enclosure** (with 12° camera tilt)

---

## 🔌 Circuit Connections (Pin Mapping)

| Component | ESP32-CAM Pin | Notes |
| :--- | :--- | :--- |
| RGB LED — **Red** | `GPIO 12` | Connect via resistor |
| RGB LED — **Green** | `GPIO 13` | Connect via resistor |
| RGB LED — **Blue** | `GPIO 14` | Connect via resistor |
| RGB LED — **Cathode** | `GND` | Common ground |
| Active Buzzer — **Positive (+)** | `GPIO 15` | Control signal |
| Active Buzzer — **Negative (-)** | `GND` | Common ground |

---

## 🚀 Getting Started

### Prerequisites
- [Arduino IDE](https://www.arduino.cc/en/software)
- **ESP32 Board Package** installed in Arduino IDE (`esp32` by Espressif Systems)
- USB-to-TTL programmer (FTDI) or ESP32-CAM-MB shield for uploading code

### Setup Instructions
1. Clone or download this repository:
   ```bash
   git clone https://github.com/DilharaMadusanka/ergonomic-posture-monitor.git
   ```
2. Open the `.ino` sketch file in the Arduino IDE.
3. Go to **Tools → Board → ESP32 Arduino** and select **AI Thinker ESP32-CAM**.
4. Select the correct **COM Port** and click **Upload**.
5. Once uploaded, disconnect `IO0` from `GND` (if using an FTDI adapter) and press the **Reset** button.

### Calibration
1. Power on the device while seated at your desk.
2. When the **Blue LED** turns on, sit in your normal, comfortable, upright ergonomic posture for **5 seconds**.
3. The device captures your baseline brightness and switches to **Green**, indicating it is calibrated and actively monitoring.

---

## ⚙️ Customization

You can easily adjust the sensitivity and timer values at the top of the sketch:

```cpp
const unsigned long CALIBRATION_DELAY_MS = 5000;   // Startup calibration window (5 seconds)
const unsigned long ALERT_THRESHOLD_MS   = 180000; // Tier 3 buzzer delay (3 minutes)
const float DARKENING_DROP_RATIO         = 0.18f;  // 18% brightness drop threshold
```

---

## 👥 Team Members (Group No. 05)

- **I.D.T. Chathubhashana** (`2023/ICTS/38`) — Hardware Design
- **H.D.H. Erandaka** (`2023/ICTS/39`) — Team Leader
- **T.M.D. Madhusanka** (`2023/ICTS/40`) — Circuit Designer
- **G.G.S. Chanuka** (`2023/ICTS/43`) — Testing
- **A.T. Dilhari** (`2023/ICTS/44`) — Presentation
- **F.M.F. Faara** (`2023/ICTS/45`) — Documentation
- **W.A.D.M. Weerasinghe** (`2023/ICTS/46`) — Prototype Builder

---

## 🔮 Future Improvements
- **Posture Analytics Dashboard:** Leverage ESP32 Wi-Fi/Bluetooth to log daily posture trends to a mobile app or web dashboard.
- **TinyML / Edge-AI:** Upgrade from pixel-intensity analysis to lightweight head-tilt and posture-angle classification.

---

## 📄 License
This project is created for educational purposes as part of the TICT 2153 HCI Mini Group Project.
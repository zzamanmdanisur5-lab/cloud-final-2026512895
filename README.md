# Scenario S08: Bakery Proofing Room — Cloud & IoT Final Project

## 1. Student & Project Information
- **Student Name:** Zaman MD Anisur
- **Student ID:** 2026512895
- **Scenario:** S08 — Bakery Proofing Room
- **Device ID:** `s08-2026512895`
- **Wokwi Simulation Link:** [View Live Circuit on Wokwi](https://wokwi.com/projects/483028431669424129)
- **Live Demo Video (Unlisted):** [Watch Project Demo Video](https://drive.google.com/file/d/1Q4xA9CHh4Xt23ttOOFN2Pllsh4M0hauy/view?usp=sharing)

---

## 2. System Architecture & Data Flow
1. **IoT Edge Firmware (`firmware/`):** An ESP32-S3 paired with a DHT22 temperature and humidity sensor simulated in Wokwi. It maintains a persistent TLS-secured **MQTT** connection (Port `8883`) to Azure IoT Hub and publishes JSON telemetry every **30 seconds**, reconnecting only if the connection drops.
2. **Cloud Ingestion & Message Routing (Azure IoT Hub):**
   - Routes raw telemetry messages to **Azure Blob Storage** (`archive-storage` / JSON format) for cold archiving.
   - Routes telemetry to **Azure Functions** via the built-in Event Hub-compatible endpoint.
   - Forwards telemetry events to **Azure Event Grid** for real-time alerting.
3. **Serverless Processing & API (`functions/`):**
   - **`ProcessTelemetry`:** Triggered by incoming IoT Hub events, computes **Absolute Humidity (`absHumidity`)** in g/m³ rounded to 2 decimal places:
     \[\text{absHumidity} = \frac{6.112 \times e^{\frac{17.67 \times T}{T + 243.5}} \times RH \times 2.1674}{273.15 + T}\]
   - Classifies proofing conditions into three bands:
     - `UNDER-HUMID`: `< 20 g/m³`
     - `PROOFING`: `20 – 32 g/m³`
     - `OVER-HUMID`: `>= 32 g/m³`
   - Persists enriched telemetry documents into **Azure Cosmos DB** (`BakeryDB` / `Telemetry`, partitioned by `/deviceId`).
   - **`GetLatestReadings`:** HTTP GET REST endpoint returning the 15 most recent telemetry records.
   - **`getHistory`:** HTTP GET REST endpoint filtering historical records by `from` and `to` timestamps.
4. **Automated Alerting (`logicapp/` & Azure Monitor):**
   - **Temperature Alert:** Event Grid + Azure Logic App monitors incoming telemetry and sends an email alert whenever `temperature < 24 °C`.
   - **Silent-Device Alert:** Azure Monitor metric alert triggers an email notification if telemetry message count drops to `0` over a 10-minute window.
5. **Live Dashboard & Extension Feature (`dashboard/`):**
   - Displays the latest 15 readings with color-coded status badges (`UNDER-HUMID` in blue, `PROOFING` in green, `OVER-HUMID` in red) and client-side calculated **Minimum** and **Maximum** `absHumidity`.
   - **Extension C3 (History API & Chart):** Interactive time-range selector (`From` / `To`) querying `/api/getHistory` to plot historical `absHumidity` trends using Chart.js.

---

## 3. Repository Structure
```text
cloud-final-2026512895/
├── firmware/
│   ├── sketch.ino
│   ├── diagram.json
│   └── libraries.txt
├── functions/
│   ├── ProcessTelemetry/
│   │   ├── index.js
│   │   └── function.json
│   ├── GetLatestReadings/
│   │   ├── index.js
│   │   └── function.json
│   └── getHistory/
│       ├── index.js
│       └── function.json
├── dashboard/
│   └── index.html
├── logicapp/
│   └── workflow.json
├── docs/
│   └── evidence/
├── .gitignore
└── README.md
# System Architecture

## ESP32 Smart Home IoT Control & Security Platform

The system is designed as an ESP32-based embedded IoT platform
that integrates environmental sensing, appliance control,
automation, security monitoring, MQTT communication, and a
web-based dashboard.

## Architecture Flow

```text
                    ┌──────────────────────┐
                    │    WEB DASHBOARD     │
                    │                      │
                    │ Monitoring            │
                    │ Remote Control        │
                    │ Security              │
                    │ Energy                │
                    └──────────┬───────────┘
                               │
                           Wi-Fi / MQTT
                               │
                               ▼
                    ┌──────────────────────┐
                    │        ESP32         │
                    │                      │
                    │ Sensor Processing     │
                    │ Automation Logic      │
                    │ Security Logic        │
                    │ Actuator Control      │
                    └──────────┬───────────┘
                               │
             ┌─────────────────┼─────────────────┐
             │                 │                 │
             ▼                 ▼                 ▼
        ┌─────────┐       ┌─────────┐      ┌─────────┐
        │  DHT22  │       │   PIR   │      │   LDR   │
        │Temp/Hum │       │ Motion  │      │  Light  │
        └─────────┘       └─────────┘      └─────────┘
                               │
                               ▼
                    ┌──────────────────────┐
                    │   Actuator Layer     │
                    │                      │
                    │ Light Relay          │
                    │ Fan Relay            │
                    │ Buzzer               │
                    │ LEDs                 │
                    │ OLED                 │
                    └──────────────────────┘
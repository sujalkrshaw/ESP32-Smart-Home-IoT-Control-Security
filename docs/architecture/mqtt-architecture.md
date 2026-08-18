# MQTT Communication Architecture

## Overview

MQTT is used as the communication protocol between the ESP32
controller and the web dashboard.

The architecture follows the MQTT publish/subscribe model.

## Communication Flow

```text
             ┌─────────────────────┐
             │    WEB DASHBOARD    │
             └──────────┬──────────┘
                        │
                 MQTT COMMANDS
                        │
                        ▼
             ┌─────────────────────┐
             │    MQTT BROKER      │
             │                     │
             │ broker.hivemq.com   │
             └──────────┬──────────┘
                        │
                 MQTT TELEMETRY
                        │
                        ▼
             ┌─────────────────────┐
             │       ESP32         │
             └─────────────────────┘
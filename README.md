# Smart Home IoT Dashboard

A recruiter-facing web dashboard for the ESP32 Smart Home Controller.

## Architecture

ESP32 → MQTT/TCP → HiveMQ Broker ← MQTT/WebSocket ← Browser Dashboard

The ESP32 uses MQTT TCP on port 1883. The browser uses MQTT over secure WebSockets on port 8884.

## Features

- Live temperature and humidity
- Ambient light monitoring
- PIR motion status
- Light relay remote control
- Fan relay remote control
- AUTO / MANUAL mode
- Security ARM / DISARM
- Intrusion event display
- Estimated power
- Estimated energy
- Real-time sensor trend chart
- MQTT message diagnostics
- Responsive mobile layout
- Automatic MQTT reconnect

## Run locally

From this folder:

```bash
python -m http.server 5500
```

Then open:

```text
http://localhost:5500
```

You can also use VS Code Live Server.

## MQTT broker

The demo is configured for:

```text
Host: broker.hivemq.com
WebSocket TLS: 8884
URL: wss://broker.hivemq.com:8884/mqtt
```

The ESP32 firmware uses:

```text
Host: broker.hivemq.com
MQTT TCP: 1883
```

Both connections communicate with the same broker.

## Important security note

The public HiveMQ broker is intended for learning/testing. Topics are publicly accessible, so do not use this setup for real appliances, credentials, or sensitive data.

For a production-oriented deployment, move to an authenticated TLS MQTT service such as a private HiveMQ Cloud cluster and use unique topic namespaces.

## Main MQTT topics

### Telemetry

```text
smart-home/telemetry/temperature
smart-home/telemetry/humidity
smart-home/telemetry/light
smart-home/telemetry/motion
```

### State

```text
smart-home/state/light
smart-home/state/fan
smart-home/state/security
smart-home/state/mode
smart-home/state/wifi
smart-home/state/mqtt
```

### Commands

```text
smart-home/cmd/light
smart-home/cmd/fan
smart-home/cmd/security
smart-home/cmd/mode
```

### Energy

```text
smart-home/energy/power
smart-home/energy/wh
```

### Events

```text
smart-home/event/security
smart-home/event/system
smart-home/event/fault
```

## Energy limitation

Energy is currently estimated using configured appliance power ratings and runtime. It is not a measurement from a current/voltage sensor.

For a hardware-grade energy monitoring implementation, add a suitable electrical measurement IC/module and calibrate it against a known load.

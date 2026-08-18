# Hardware Wiring Diagram

## Component Connections

The following connections are used by the ESP32 Smart Home
IoT Control & Security Platform.

### Sensors

| Component | ESP32 Connection |
|---|---|
| DHT22 DATA | GPIO4 |
| PIR OUT | GPIO27 |
| LDR Analog Output | GPIO34 |

### Actuators

| Component | ESP32 Connection |
|---|---|
| Light Relay | GPIO26 |
| Fan Relay | GPIO25 |
| Buzzer | GPIO13 |
| Red LED | GPIO14 |
| Green LED | GPIO23 |

### User Controls

| Component | ESP32 Connection |
|---|---|
| Light Push Button | GPIO32 |
| Fan Push Button | GPIO33 |

### OLED

| OLED Pin | ESP32 |
|---|---|
| SDA | GPIO21 |
| SCL | GPIO22 |
| VCC | 3.3V |
| GND | GND |

## Connection Architecture

```text
                         ESP32
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
        ▼                  ▼                  ▼
      DHT22               PIR                LDR
     GPIO4              GPIO27             GPIO34
        │                  │                  │
        └──────────────────┼──────────────────┘
                           │
                     Control Logic
                           │
             ┌─────────────┼─────────────┐
             │             │             │
             ▼             ▼             ▼
        Light Relay    Fan Relay       OLED
         GPIO26         GPIO25       SDA/SCL
             │             │
             ▼             ▼
           Light           Fan

        GPIO13 → Buzzer
        GPIO14 → Red LED
        GPIO23 → Green LED

        GPIO32 → Light Button
        GPIO33 → Fan Button
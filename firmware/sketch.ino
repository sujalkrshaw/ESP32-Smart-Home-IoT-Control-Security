/*
 * ============================================================
 * SMART HOME CONTROLLER
 * ESP32 IoT AUTOMATION & SECURITY PLATFORM
 * ============================================================
 *
 * FINAL SIMULATION VERSION
 *
 * FEATURES
 * ------------------------------------------------------------
 * - ESP32
 * - PIR motion detection
 * - LDR analog light sensing
 * - DHT22 temperature/humidity
 * - Automatic lighting
 * - Temperature-based fan control
 * - Fan hysteresis
 * - Manual appliance control
 * - Security ARM/DISARM
 * - Intrusion detection
 * - Buzzer alarm
 * - Red/Green status LEDs
 * - SSD1306 OLED
 * - Wi-Fi connectivity
 * - MQTT cloud connectivity
 * - MQTT remote control
 * - MQTT telemetry
 * - Wi-Fi reconnect
 * - MQTT reconnect
 * - Estimated energy monitoring
 * - Sensor fault detection
 * - Non-blocking control architecture
 *
 * SIMULATION:
 * Wokwi
 *
 * MQTT:
 * broker.hivemq.com:1883
 *
 * IMPORTANT:
 * Energy is ESTIMATED from appliance runtime.
 * It is NOT physical electrical measurement.
 *
 * ============================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// ============================================================
// 1. WIFI CONFIGURATION
// ============================================================

// Wokwi virtual Wi-Fi
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// ============================================================
// 2. MQTT CONFIGURATION
// ============================================================

// Public MQTT broker for simulation/testing
const char* MQTT_BROKER = "broker.hivemq.com";
const uint16_t MQTT_PORT = 1883;

// Public broker does not require credentials on port 1883
const char* MQTT_USERNAME = "";
const char* MQTT_PASSWORD = "";

// Unique device ID
const char* DEVICE_ID = "esp32-smart-home-01";

// ============================================================
// 3. GPIO PIN CONFIGURATION
// ============================================================

#define LDR_PIN             34
#define PIR_PIN             27
#define DHT_PIN             4

#define LIGHT_RELAY_PIN     26
#define FAN_RELAY_PIN       25

#define BUZZER_PIN          13
#define RED_LED_PIN         14
#define GREEN_LED_PIN       23

#define LIGHT_BUTTON_PIN    32
#define FAN_BUTTON_PIN      33

#define OLED_SDA_PIN        21
#define OLED_SCL_PIN        22

// ============================================================
// 4. DHT22
// ============================================================

#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);

// ============================================================
// 5. OLED
// ============================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    -1
);

// ============================================================
// 6. NETWORK CLIENT
// ============================================================

WiFiClient espClient;

PubSubClient mqttClient(espClient);

// ============================================================
// 7. RELAY LOGIC
// ============================================================
//
// Wokwi relay modules commonly behave as active LOW.
//
// If your physical relay behaves in the opposite direction,
// change these two constants.
//
// ============================================================

const uint8_t RELAY_ON = LOW;
const uint8_t RELAY_OFF = HIGH;

// ============================================================
// 8. AUTOMATION PARAMETERS
// ============================================================

// LDR darkness threshold
const int DARK_THRESHOLD_PERCENT = 30;

// Fan hysteresis
const float FAN_ON_TEMP = 30.0;
const float FAN_OFF_TEMP = 28.0;

// Light turns OFF after this much time without motion
const unsigned long LIGHT_TIMEOUT_MS = 15000;

// Sensor sampling
const unsigned long SENSOR_INTERVAL_MS = 2000;

// OLED refresh
const unsigned long DISPLAY_INTERVAL_MS = 500;

// MQTT telemetry
const unsigned long TELEMETRY_INTERVAL_MS = 5000;

// Wi-Fi reconnect
const unsigned long WIFI_RECONNECT_INTERVAL_MS = 10000;

// MQTT reconnect
const unsigned long MQTT_RECONNECT_INTERVAL_MS = 5000;

// Button debounce
const unsigned long BUTTON_DEBOUNCE_MS = 300;

// Serial status
const unsigned long SERIAL_INTERVAL_MS = 5000;

// ============================================================
// 9. ESTIMATED ENERGY MODEL
// ============================================================
//
// These are simulated appliance power ratings.
//
// Light = 10 W
// Fan   = 60 W
//
// This is NOT physical energy measurement.
// ============================================================

const float LIGHT_POWER_W = 10.0;
const float FAN_POWER_W = 60.0;

// ============================================================
// 10. CONTROL MODES
// ============================================================

enum ControlMode
{
    MODE_AUTO,
    MODE_MANUAL
};

ControlMode controlMode = MODE_AUTO;

// ============================================================
// 11. SENSOR VARIABLES
// ============================================================

int ldrRaw = 0;

int lightLevelPercent = 0;

bool motionDetected = false;

float temperature = NAN;

float humidity = NAN;

// ============================================================
// 12. SYSTEM STATE
// ============================================================

bool lightState = false;

bool fanState = false;

bool securityArmed = false;

bool intrusionDetected = false;

bool sensorFault = false;

// ============================================================
// 13. TIMERS
// ============================================================

unsigned long lastSensorRead = 0;

unsigned long lastDisplayUpdate = 0;

unsigned long lastTelemetryPublish = 0;

unsigned long lastSerialUpdate = 0;

unsigned long lastWiFiAttempt = 0;

unsigned long lastMQTTAttempt = 0;

unsigned long lastMotionTime = 0;

// ============================================================
// 14. BUTTON STATE
// ============================================================

bool previousLightButtonState = HIGH;

bool previousFanButtonState = HIGH;

unsigned long lastLightButtonPress = 0;

unsigned long lastFanButtonPress = 0;

// ============================================================
// 15. ENERGY TIMERS
// ============================================================

unsigned long lightStartTime = 0;

unsigned long fanStartTime = 0;

unsigned long totalLightRuntimeMs = 0;

unsigned long totalFanRuntimeMs = 0;

// ============================================================
// 16. MQTT TOPICS
// ============================================================

// ---------------- TELEMETRY ----------------

const char* TOPIC_TEMPERATURE =
    "smart-home/telemetry/temperature";

const char* TOPIC_HUMIDITY =
    "smart-home/telemetry/humidity";

const char* TOPIC_LIGHT_LEVEL =
    "smart-home/telemetry/light";

const char* TOPIC_MOTION =
    "smart-home/telemetry/motion";

// ---------------- DEVICE STATE ----------------

const char* TOPIC_LIGHT_STATE =
    "smart-home/state/light";

const char* TOPIC_FAN_STATE =
    "smart-home/state/fan";

const char* TOPIC_SECURITY_STATE =
    "smart-home/state/security";

const char* TOPIC_MODE_STATE =
    "smart-home/state/mode";

const char* TOPIC_WIFI_STATE =
    "smart-home/state/wifi";

const char* TOPIC_MQTT_STATE =
    "smart-home/state/mqtt";

// ---------------- COMMANDS ----------------

const char* TOPIC_LIGHT_COMMAND =
    "smart-home/cmd/light";

const char* TOPIC_FAN_COMMAND =
    "smart-home/cmd/fan";

const char* TOPIC_SECURITY_COMMAND =
    "smart-home/cmd/security";

const char* TOPIC_MODE_COMMAND =
    "smart-home/cmd/mode";

// ---------------- EVENTS ----------------

const char* TOPIC_SECURITY_EVENT =
    "smart-home/event/security";

const char* TOPIC_SYSTEM_EVENT =
    "smart-home/event/system";

const char* TOPIC_FAULT_EVENT =
    "smart-home/event/fault";

// ---------------- ENERGY ----------------

const char* TOPIC_POWER =
    "smart-home/energy/power";

const char* TOPIC_ENERGY =
    "smart-home/energy/wh";

// ============================================================
// 17. FUNCTION DECLARATIONS
// ============================================================

void connectWiFi();

void connectMQTT();

void mqttCallback(
    char* topic,
    byte* payload,
    unsigned int length
);

void processMQTTCommand(
    String topic,
    String message
);

void readSensors();

void updateAutomation();

void updateLightAutomation();

void updateFanAutomation();

void updateSecurity();

void handleButtons();

void setLight(bool state);

void setFan(bool state);

void setSecurity(bool armed);

void setMode(ControlMode mode);

void publishTelemetry();

void publishState();

void publishEvent(
    const char* topic,
    const char* message
);

void updateEnergy();

float getEstimatedPower();

float getEstimatedEnergyWh();

void updateOLED();

void updateSystemLED();

void printSystemStatus();

bool isRoomDark();

String getModeString();

String getSecurityString();

void showStartupScreen();

// ============================================================
// 18. SETUP
// ============================================================

void setup()
{
    Serial.begin(115200);

    delay(500);

    Serial.println();
    Serial.println("==========================================");
    Serial.println(" SMART HOME CONTROLLER");
    Serial.println(" ESP32 IoT PLATFORM");
    Serial.println(" Wi-Fi + MQTT");
    Serial.println("==========================================");
    Serial.println();

    // --------------------------------------------------------
    // GPIO CONFIGURATION
    // --------------------------------------------------------

    pinMode(LDR_PIN, INPUT);

    pinMode(PIR_PIN, INPUT);

    pinMode(LIGHT_RELAY_PIN, OUTPUT);

    pinMode(FAN_RELAY_PIN, OUTPUT);

    pinMode(BUZZER_PIN, OUTPUT);

    pinMode(RED_LED_PIN, OUTPUT);

    pinMode(GREEN_LED_PIN, OUTPUT);

    pinMode(
        LIGHT_BUTTON_PIN,
        INPUT_PULLUP
    );

    pinMode(
        FAN_BUTTON_PIN,
        INPUT_PULLUP
    );

    // --------------------------------------------------------
    // SAFE OUTPUT STATE
    // --------------------------------------------------------

    digitalWrite(
        LIGHT_RELAY_PIN,
        RELAY_OFF
    );

    digitalWrite(
        FAN_RELAY_PIN,
        RELAY_OFF
    );

    digitalWrite(
        BUZZER_PIN,
        LOW
    );

    digitalWrite(
        RED_LED_PIN,
        LOW
    );

    digitalWrite(
        GREEN_LED_PIN,
        LOW
    );

    // --------------------------------------------------------
    // DHT22
    // --------------------------------------------------------

    dht.begin();

    // --------------------------------------------------------
    // OLED
    // --------------------------------------------------------

    Wire.begin(
        OLED_SDA_PIN,
        OLED_SCL_PIN
    );

    if (
        display.begin(
            SSD1306_SWITCHCAPVCC,
            OLED_ADDRESS
        )
    )
    {
        showStartupScreen();
    }
    else
    {
        Serial.println(
            "[OLED] Initialization failed."
        );
    }

    // --------------------------------------------------------
    // MQTT CONFIGURATION
    // --------------------------------------------------------

    mqttClient.setServer(
        MQTT_BROKER,
        MQTT_PORT
    );

    mqttClient.setCallback(
        mqttCallback
    );

    mqttClient.setBufferSize(512);

    // --------------------------------------------------------
    // WIFI
    // --------------------------------------------------------

    WiFi.mode(WIFI_STA);

    connectWiFi();

    Serial.println();
    Serial.println(
        "[SYSTEM] Initialization complete."
    );

    Serial.println(
        "[SYSTEM] Control Mode: AUTO"
    );

    Serial.println();
}

// ============================================================
// 19. MAIN LOOP
// ============================================================

void loop()
{
    unsigned long now = millis();

    // --------------------------------------------------------
    // WIFI CONNECTION
    // --------------------------------------------------------

    if (
        WiFi.status() != WL_CONNECTED
    )
    {
        if (
            now - lastWiFiAttempt >=
            WIFI_RECONNECT_INTERVAL_MS
        )
        {
            lastWiFiAttempt = now;

            connectWiFi();
        }
    }

    // --------------------------------------------------------
    // MQTT CONNECTION
    // --------------------------------------------------------

    if (
        WiFi.status() == WL_CONNECTED &&
        !mqttClient.connected()
    )
    {
        if (
            now - lastMQTTAttempt >=
            MQTT_RECONNECT_INTERVAL_MS
        )
        {
            lastMQTTAttempt = now;

            connectMQTT();
        }
    }

    // --------------------------------------------------------
    // MQTT LOOP
    // --------------------------------------------------------

    if (
        mqttClient.connected()
    )
    {
        mqttClient.loop();
    }

    // --------------------------------------------------------
    // SENSOR PROCESSING
    // --------------------------------------------------------

    if (
        now - lastSensorRead >=
        SENSOR_INTERVAL_MS
    )
    {
        lastSensorRead = now;

        readSensors();

        updateAutomation();

        updateSecurity();

        updateEnergy();

        updateSystemLED();
    }

    // --------------------------------------------------------
    // BUTTONS
    // --------------------------------------------------------

    handleButtons();

    // --------------------------------------------------------
    // OLED
    // --------------------------------------------------------

    if (
        now - lastDisplayUpdate >=
        DISPLAY_INTERVAL_MS
    )
    {
        lastDisplayUpdate = now;

        updateOLED();
    }

    // --------------------------------------------------------
    // MQTT TELEMETRY
    // --------------------------------------------------------

    if (
        mqttClient.connected() &&
        now - lastTelemetryPublish >=
        TELEMETRY_INTERVAL_MS
    )
    {
        lastTelemetryPublish = now;

        publishTelemetry();
    }

    // --------------------------------------------------------
    // SERIAL MONITOR
    // --------------------------------------------------------

    if (
        now - lastSerialUpdate >=
        SERIAL_INTERVAL_MS
    )
    {
        lastSerialUpdate = now;

        printSystemStatus();
    }
}

// ============================================================
// 20. WIFI CONNECTION
// ============================================================

void connectWiFi()
{
    if (
        WiFi.status() == WL_CONNECTED
    )
    {
        return;
    }

    Serial.println();
    Serial.println(
        "[WiFi] Connecting to Wokwi-GUEST..."
    );

    /*
     * IMPORTANT:
     *
     * Wokwi uses:
     *
     * SSID     = Wokwi-GUEST
     * Password = empty
     * Channel  = 6
     *
     * Specifying channel 6 avoids the Wi-Fi
     * scanning process in the simulation.
     */

    WiFi.mode(WIFI_STA);

    WiFi.begin(
        "Wokwi-GUEST",
        "",
        6
    );

    unsigned long startTime =
        millis();

    while (
        WiFi.status() != WL_CONNECTED &&
        millis() - startTime < 15000
    )
    {
        delay(250);

        Serial.print(".");
    }

    Serial.println();

    if (
        WiFi.status() == WL_CONNECTED
    )
    {
        Serial.println(
            "[WiFi] CONNECTED!"
        );

        Serial.print(
            "[WiFi] SSID: "
        );

        Serial.println(
            WiFi.SSID()
        );

        Serial.print(
            "[WiFi] IP: "
        );

        Serial.println(
            WiFi.localIP()
        );

        Serial.print(
            "[WiFi] RSSI: "
        );

        Serial.println(
            WiFi.RSSI()
        );

        if (
            mqttClient.connected()
        )
        {
            mqttClient.publish(
                TOPIC_WIFI_STATE,
                "ONLINE",
                true
            );
        }
    }
    else
    {
        Serial.println(
            "[WiFi] CONNECTION FAILED"
        );

        Serial.print(
            "[WiFi] Status: "
        );

        Serial.println(
            WiFi.status()
        );
    }
}

// ============================================================
// 21. MQTT CONNECTION
// ============================================================

void connectMQTT()
{
    if (
        WiFi.status() != WL_CONNECTED
    )
    {
        return;
    }

    if (
        mqttClient.connected()
    )
    {
        return;
    }

    Serial.println(
        "[MQTT] Connecting..."
    );

    /*
     * Generate a unique MQTT client ID.
     */

    uint64_t chipId =
        ESP.getEfuseMac();

    String clientId =
        String(DEVICE_ID) +
        "-" +
        String(
            (uint32_t)(chipId & 0xFFFFFFFF),
            HEX
        );

    bool connected = false;

    if (
        strlen(MQTT_USERNAME) > 0
    )
    {
        connected =
            mqttClient.connect(
                clientId.c_str(),
                MQTT_USERNAME,
                MQTT_PASSWORD
            );
    }
    else
    {
        connected =
            mqttClient.connect(
                clientId.c_str()
            );
    }

    if (
        connected
    )
    {
        Serial.println(
            "[MQTT] CONNECTED!"
        );

        // ----------------------------------------------------
        // SUBSCRIBE TO COMMAND TOPICS
        // ----------------------------------------------------

        bool subLight =
            mqttClient.subscribe(
                TOPIC_LIGHT_COMMAND
            );

        bool subFan =
            mqttClient.subscribe(
                TOPIC_FAN_COMMAND
            );

        bool subSecurity =
            mqttClient.subscribe(
                TOPIC_SECURITY_COMMAND
            );

        bool subMode =
            mqttClient.subscribe(
                TOPIC_MODE_COMMAND
            );

        Serial.print(
            "[MQTT] Light subscription: "
        );

        Serial.println(
            subLight ? "OK" : "FAILED"
        );

        Serial.print(
            "[MQTT] Fan subscription: "
        );

        Serial.println(
            subFan ? "OK" : "FAILED"
        );

        Serial.print(
            "[MQTT] Security subscription: "
        );

        Serial.println(
            subSecurity ? "OK" : "FAILED"
        );

        Serial.print(
            "[MQTT] Mode subscription: "
        );

        Serial.println(
            subMode ? "OK" : "FAILED"
        );

        // ----------------------------------------------------
        // PUBLISH CONNECTION STATE
        // ----------------------------------------------------

        mqttClient.publish(
            TOPIC_MQTT_STATE,
            "ONLINE",
            true
        );

        publishState();

        publishEvent(
            TOPIC_SYSTEM_EVENT,
            "MQTT_CONNECTED"
        );
    }
    else
    {
        Serial.print(
            "[MQTT] Connection failed. State = "
        );

        Serial.println(
            mqttClient.state()
        );
    }
}

// ============================================================
// 22. MQTT CALLBACK
// ============================================================

void mqttCallback(
    char* topic,
    byte* payload,
    unsigned int length
)
{
    String message;

    for (
        unsigned int i = 0;
        i < length;
        i++
    )
    {
        message +=
            (char)payload[i];
    }

    String topicString =
        String(topic);

    message.trim();

    Serial.println();
    Serial.println(
        "[MQTT] COMMAND RECEIVED"
    );

    Serial.print(
        "Topic: "
    );

    Serial.println(
        topicString
    );

    Serial.print(
        "Payload: "
    );

    Serial.println(
        message
    );

    processMQTTCommand(
        topicString,
        message
    );
}

// ============================================================
// 23. MQTT COMMAND PROCESSING
// ============================================================

void processMQTTCommand(
    String topic,
    String message
)
{
    message.trim();

    message.toUpperCase();

    // --------------------------------------------------------
    // LIGHT COMMAND
    // --------------------------------------------------------

    if (
        topic ==
        TOPIC_LIGHT_COMMAND
    )
    {
        if (
            message == "ON"
        )
        {
            setMode(
                MODE_MANUAL
            );

            setLight(true);
        }
        else if (
            message == "OFF"
        )
        {
            setMode(
                MODE_MANUAL
            );

            setLight(false);
        }
        else if (
            message == "AUTO"
        )
        {
            setMode(
                MODE_AUTO
            );
        }
    }

    // --------------------------------------------------------
    // FAN COMMAND
    // --------------------------------------------------------

    else if (
        topic ==
        TOPIC_FAN_COMMAND
    )
    {
        if (
            message == "ON"
        )
        {
            setMode(
                MODE_MANUAL
            );

            setFan(true);
        }
        else if (
            message == "OFF"
        )
        {
            setMode(
                MODE_MANUAL
            );

            setFan(false);
        }
        else if (
            message == "AUTO"
        )
        {
            setMode(
                MODE_AUTO
            );
        }
    }

    // --------------------------------------------------------
    // SECURITY COMMAND
    // --------------------------------------------------------

    else if (
        topic ==
        TOPIC_SECURITY_COMMAND
    )
    {
        if (
            message == "ARM"
        )
        {
            setSecurity(true);
        }
        else if (
            message == "DISARM"
        )
        {
            setSecurity(false);
        }
    }

    // --------------------------------------------------------
    // MODE COMMAND
    // --------------------------------------------------------

    else if (
        topic ==
        TOPIC_MODE_COMMAND
    )
    {
        if (
            message == "AUTO"
        )
        {
            setMode(
                MODE_AUTO
            );
        }
        else if (
            message == "MANUAL"
        )
        {
            setMode(
                MODE_MANUAL
            );
        }
    }
}

// ============================================================
// 24. SENSOR ACQUISITION
// ============================================================

void readSensors()
{
    // --------------------------------------------------------
    // LDR
    // --------------------------------------------------------

    ldrRaw =
        analogRead(
            LDR_PIN
        );

    lightLevelPercent =
        map(
            ldrRaw,
            0,
            4095,
            0,
            100
        );

    lightLevelPercent =
        constrain(
            lightLevelPercent,
            0,
            100
        );

    // --------------------------------------------------------
    // PIR
    // --------------------------------------------------------

    motionDetected =
        digitalRead(
            PIR_PIN
        );

    if (
        motionDetected
    )
    {
        lastMotionTime =
            millis();
    }

    // --------------------------------------------------------
    // DHT22
    // --------------------------------------------------------

    float newTemperature =
        dht.readTemperature();

    float newHumidity =
        dht.readHumidity();

    if (
        isnan(newTemperature) ||
        isnan(newHumidity)
    )
    {
        sensorFault = true;

        Serial.println(
            "[SENSOR] DHT22 READ ERROR"
        );

        if (
            mqttClient.connected()
        )
        {
            publishEvent(
                TOPIC_FAULT_EVENT,
                "DHT22_READ_ERROR"
            );
        }

        return;
    }

    // --------------------------------------------------------
    // SENSOR VALIDATION
    // --------------------------------------------------------

    if (
        newTemperature >= -40.0 &&
        newTemperature <= 80.0 &&
        newHumidity >= 0.0 &&
        newHumidity <= 100.0
    )
    {
        temperature =
            newTemperature;

        humidity =
            newHumidity;

        sensorFault = false;
    }
    else
    {
        sensorFault = true;

        Serial.println(
            "[SENSOR] INVALID DHT22 DATA"
        );
    }
}

// ============================================================
// 25. ROOM DARKNESS
// ============================================================

bool isRoomDark()
{
    return (
        lightLevelPercent <
        DARK_THRESHOLD_PERCENT
    );
}

// ============================================================
// 26. AUTOMATION ENGINE
// ============================================================

void updateAutomation()
{
    if (
        controlMode != MODE_AUTO
    )
    {
        return;
    }

    updateLightAutomation();

    updateFanAutomation();
}

// ============================================================
// 27. AUTOMATIC LIGHT
// ============================================================

void updateLightAutomation()
{
    /*
     * AUTOMATIC LIGHT RULE
     *
     * Motion + Dark
     *       ↓
     * Light ON
     *
     * No Motion
     *       ↓
     * Timeout
     *       ↓
     * Light OFF
     */

    if (
        motionDetected &&
        isRoomDark()
    )
    {
        setLight(true);

        return;
    }

    if (
        !motionDetected
    )
    {
        unsigned long elapsed =
            millis() -
            lastMotionTime;

        if (
            elapsed >=
            LIGHT_TIMEOUT_MS
        )
        {
            setLight(false);
        }
    }
}

// ============================================================
// 28. AUTOMATIC FAN
// ============================================================

void updateFanAutomation()
{
    if (
        sensorFault
    )
    {
        setFan(false);

        return;
    }

    /*
     * FAN HYSTERESIS
     *
     * Temperature >= 30°C
     *       ↓
     * FAN ON
     *
     * Temperature <= 28°C
     *       ↓
     * FAN OFF
     *
     * Between 28°C and 30°C:
     * retain previous state.
     */

    if (
        temperature >=
        FAN_ON_TEMP
    )
    {
        setFan(true);
    }
    else if (
        temperature <=
        FAN_OFF_TEMP
    )
    {
        setFan(false);
    }
}

// ============================================================
// 29. SECURITY ENGINE
// ============================================================

void updateSecurity()
{
    if (
        securityArmed &&
        motionDetected
    )
    {
        if (
            !intrusionDetected
        )
        {
            intrusionDetected =
                true;

            digitalWrite(
                BUZZER_PIN,
                HIGH
            );

            digitalWrite(
                RED_LED_PIN,
                HIGH
            );

            Serial.println();
            Serial.println(
                "!!! SECURITY ALERT !!!"
            );

            Serial.println(
                "INTRUSION DETECTED"
            );

            if (
                mqttClient.connected()
            )
            {
                publishEvent(
                    TOPIC_SECURITY_EVENT,
                    "INTRUSION_DETECTED"
                );
            }
        }
    }
    else
    {
        if (
            intrusionDetected
        )
        {
            intrusionDetected =
                false;

            digitalWrite(
                BUZZER_PIN,
                LOW
            );

            digitalWrite(
                RED_LED_PIN,
                LOW
            );
        }
    }
}

// ============================================================
// 30. BUTTON HANDLING
// ============================================================

void handleButtons()
{
    unsigned long now =
        millis();

    bool currentLightButton =
        digitalRead(
            LIGHT_BUTTON_PIN
        );

    bool currentFanButton =
        digitalRead(
            FAN_BUTTON_PIN
        );

    // --------------------------------------------------------
    // LIGHT BUTTON
    // --------------------------------------------------------
    //
    // Detect HIGH -> LOW transition.
    // This prevents repeated toggles while held.
    //

    if (
        previousLightButtonState == HIGH &&
        currentLightButton == LOW
    )
    {
        if (
            now -
            lastLightButtonPress >=
            BUTTON_DEBOUNCE_MS
        )
        {
            lastLightButtonPress =
                now;

            setMode(
                MODE_MANUAL
            );

            setLight(
                !lightState
            );

            Serial.println(
                "[BUTTON] LIGHT TOGGLED"
            );
        }
    }

    // --------------------------------------------------------
    // FAN BUTTON
    // --------------------------------------------------------

    if (
        previousFanButtonState == HIGH &&
        currentFanButton == LOW
    )
    {
        if (
            now -
            lastFanButtonPress >=
            BUTTON_DEBOUNCE_MS
        )
        {
            lastFanButtonPress =
                now;

            setMode(
                MODE_MANUAL
            );

            setFan(
                !fanState
            );

            Serial.println(
                "[BUTTON] FAN TOGGLED"
            );
        }
    }

    previousLightButtonState =
        currentLightButton;

    previousFanButtonState =
        currentFanButton;
}

// ============================================================
// 31. LIGHT ACTUATOR
// ============================================================

void setLight(bool state)
{
    if (
        lightState ==
        state
    )
    {
        return;
    }

    lightState =
        state;

    digitalWrite(
        LIGHT_RELAY_PIN,
        state
            ? RELAY_ON
            : RELAY_OFF
    );

    // --------------------------------------------------------
    // ENERGY TIMER
    // --------------------------------------------------------

    if (
        state
    )
    {
        lightStartTime =
            millis();
    }
    else
    {
        if (
            lightStartTime != 0
        )
        {
            totalLightRuntimeMs +=
                millis() -
                lightStartTime;

            lightStartTime = 0;
        }
    }

    // --------------------------------------------------------
    // MQTT STATE
    // --------------------------------------------------------

    if (
        mqttClient.connected()
    )
    {
        mqttClient.publish(
            TOPIC_LIGHT_STATE,
            state
                ? "ON"
                : "OFF",
            true
        );
    }

    Serial.print(
        "[LIGHT] "
    );

    Serial.println(
        state
            ? "ON"
            : "OFF"
    );
}

// ============================================================
// 32. FAN ACTUATOR
// ============================================================

void setFan(bool state)
{
    if (
        fanState ==
        state
    )
    {
        return;
    }

    fanState =
        state;

    digitalWrite(
        FAN_RELAY_PIN,
        state
            ? RELAY_ON
            : RELAY_OFF
    );

    // --------------------------------------------------------
    // ENERGY TIMER
    // --------------------------------------------------------

    if (
        state
    )
    {
        fanStartTime =
            millis();
    }
    else
    {
        if (
            fanStartTime != 0
        )
        {
            totalFanRuntimeMs +=
                millis() -
                fanStartTime;

            fanStartTime = 0;
        }
    }

    // --------------------------------------------------------
    // MQTT STATE
    // --------------------------------------------------------

    if (
        mqttClient.connected()
    )
    {
        mqttClient.publish(
            TOPIC_FAN_STATE,
            state
                ? "ON"
                : "OFF",
            true
        );
    }

    Serial.print(
        "[FAN] "
    );

    Serial.println(
        state
            ? "ON"
            : "OFF"
    );
}

// ============================================================
// 33. SECURITY CONTROL
// ============================================================

void setSecurity(bool armed)
{
    securityArmed =
        armed;

    if (
        !armed
    )
    {
        intrusionDetected =
            false;

        digitalWrite(
            BUZZER_PIN,
            LOW
        );

        digitalWrite(
            RED_LED_PIN,
            LOW
        );
    }

    if (
        mqttClient.connected()
    )
    {
        mqttClient.publish(
            TOPIC_SECURITY_STATE,
            armed
                ? "ARMED"
                : "DISARMED",
            true
        );

        publishEvent(
            TOPIC_SECURITY_EVENT,
            armed
                ? "SECURITY_ARMED"
                : "SECURITY_DISARMED"
        );
    }

    Serial.print(
        "[SECURITY] "
    );

    Serial.println(
        armed
            ? "ARMED"
            : "DISARMED"
    );
}

// ============================================================
// 34. MODE CONTROL
// ============================================================

void setMode(ControlMode mode)
{
    controlMode =
        mode;

    if (
        mqttClient.connected()
    )
    {
        mqttClient.publish(
            TOPIC_MODE_STATE,
            getModeString().c_str(),
            true
        );
    }

    Serial.print(
        "[MODE] "
    );

    Serial.println(
        getModeString()
    );
}

// ============================================================
// 35. ENERGY
// ============================================================

void updateEnergy()
{
    // Energy is calculated from actuator runtime.
    //
    // No physical current sensor is installed.
    //
    // Therefore:
    //
    // This is ESTIMATED ENERGY.
}

// ============================================================
// 36. ESTIMATED POWER
// ============================================================

float getEstimatedPower()
{
    float power = 0.0;

    if (
        lightState
    )
    {
        power +=
            LIGHT_POWER_W;
    }

    if (
        fanState
    )
    {
        power +=
            FAN_POWER_W;
    }

    return power;
}

// ============================================================
// 37. ESTIMATED ENERGY
// ============================================================

float getEstimatedEnergyWh()
{
    unsigned long currentLightRuntime =
        totalLightRuntimeMs;

    unsigned long currentFanRuntime =
        totalFanRuntimeMs;

    if (
        lightState &&
        lightStartTime != 0
    )
    {
        currentLightRuntime +=
            millis() -
            lightStartTime;
    }

    if (
        fanState &&
        fanStartTime != 0
    )
    {
        currentFanRuntime +=
            millis() -
            fanStartTime;
    }

    float lightHours =
        currentLightRuntime /
        3600000.0;

    float fanHours =
        currentFanRuntime /
        3600000.0;

    float lightEnergy =
        LIGHT_POWER_W *
        lightHours;

    float fanEnergy =
        FAN_POWER_W *
        fanHours;

    return (
        lightEnergy +
        fanEnergy
    );
}

// ============================================================
// 38. MQTT TELEMETRY
// ============================================================

void publishTelemetry()
{
    if (
        !mqttClient.connected()
    )
    {
        return;
    }

    char buffer[32];

    // --------------------------------------------------------
    // TEMPERATURE
    // --------------------------------------------------------

    if (
        !isnan(temperature)
    )
    {
        snprintf(
            buffer,
            sizeof(buffer),
            "%.2f",
            temperature
        );

        mqttClient.publish(
            TOPIC_TEMPERATURE,
            buffer,
            true
        );
    }

    // --------------------------------------------------------
    // HUMIDITY
    // --------------------------------------------------------

    if (
        !isnan(humidity)
    )
    {
        snprintf(
            buffer,
            sizeof(buffer),
            "%.2f",
            humidity
        );

        mqttClient.publish(
            TOPIC_HUMIDITY,
            buffer,
            true
        );
    }

    // --------------------------------------------------------
    // LIGHT LEVEL
    // --------------------------------------------------------

    snprintf(
        buffer,
        sizeof(buffer),
        "%d",
        lightLevelPercent
    );

    mqttClient.publish(
        TOPIC_LIGHT_LEVEL,
        buffer,
        true
    );

    // --------------------------------------------------------
    // MOTION
    // --------------------------------------------------------

    mqttClient.publish(
        TOPIC_MOTION,
        motionDetected
            ? "DETECTED"
            : "NO_MOTION",
        true
    );

    // --------------------------------------------------------
    // POWER
    // --------------------------------------------------------

    snprintf(
        buffer,
        sizeof(buffer),
        "%.2f",
        getEstimatedPower()
    );

    mqttClient.publish(
        TOPIC_POWER,
        buffer,
        true
    );

    // --------------------------------------------------------
    // ENERGY
    // --------------------------------------------------------

    snprintf(
        buffer,
        sizeof(buffer),
        "%.4f",
        getEstimatedEnergyWh()
    );

    mqttClient.publish(
        TOPIC_ENERGY,
        buffer,
        true
    );
}

// ============================================================
// 39. MQTT STATE
// ============================================================

void publishState()
{
    if (
        !mqttClient.connected()
    )
    {
        return;
    }

    mqttClient.publish(
        TOPIC_LIGHT_STATE,
        lightState
            ? "ON"
            : "OFF",
        true
    );

    mqttClient.publish(
        TOPIC_FAN_STATE,
        fanState
            ? "ON"
            : "OFF",
        true
    );

    mqttClient.publish(
        TOPIC_SECURITY_STATE,
        securityArmed
            ? "ARMED"
            : "DISARMED",
        true
    );

    mqttClient.publish(
        TOPIC_MODE_STATE,
        getModeString().c_str(),
        true
    );

    mqttClient.publish(
        TOPIC_WIFI_STATE,
        "ONLINE",
        true
    );

    mqttClient.publish(
        TOPIC_MQTT_STATE,
        "ONLINE",
        true
    );
}

// ============================================================
// 40. MQTT EVENTS
// ============================================================

void publishEvent(
    const char* topic,
    const char* message
)
{
    if (
        mqttClient.connected()
    )
    {
        mqttClient.publish(
            topic,
            message
        );
    }
}

// ============================================================
// 41. SYSTEM STATUS LED
// ============================================================

void updateSystemLED()
{
    /*
     * GREEN LED:
     *
     * ON  = Wi-Fi + MQTT + sensors OK
     * OFF = connection or sensor problem
     */

    if (
        sensorFault
    )
    {
        digitalWrite(
            GREEN_LED_PIN,
            LOW
        );

        return;
    }

    if (
        WiFi.status() ==
            WL_CONNECTED &&
        mqttClient.connected()
    )
    {
        digitalWrite(
            GREEN_LED_PIN,
            HIGH
        );
    }
    else
    {
        digitalWrite(
            GREEN_LED_PIN,
            LOW
        );
    }
}

// ============================================================
// 42. OLED STARTUP
// ============================================================

void showStartupScreen()
{
    display.clearDisplay();

    display.setTextSize(1);

    display.setTextColor(
        SSD1306_WHITE
    );

    display.setCursor(
        0,
        0
    );

    display.println(
        "SMART HOME"
    );

    display.println();

    display.println(
        "ESP32 IoT"
    );

    display.println();

    display.println(
        "Starting..."
    );

    display.display();

    delay(1200);
}

// ============================================================
// 43. OLED DISPLAY
// ============================================================

void updateOLED()
{
    display.clearDisplay();

    display.setTextColor(
        SSD1306_WHITE
    );

    display.setTextSize(1);

    // --------------------------------------------------------
    // TITLE
    // --------------------------------------------------------

    display.setCursor(
        0,
        0
    );

    display.println(
        "SMART HOME"
    );

    display.drawLine(
        0,
        9,
        127,
        9,
        SSD1306_WHITE
    );

    // --------------------------------------------------------
    // TEMPERATURE / HUMIDITY
    // --------------------------------------------------------

    display.setCursor(
        0,
        13
    );

    display.print(
        "T:"
    );

    if (
        isnan(temperature)
    )
    {
        display.print(
            "--"
        );
    }
    else
    {
        display.print(
            temperature,
            1
        );
    }

    display.print(
        "C "
    );

    display.print(
        "H:"
    );

    if (
        isnan(humidity)
    )
    {
        display.print(
            "--"
        );
    }
    else
    {
        display.print(
            humidity,
            0
        );
    }

    display.println(
        "%"
    );

    // --------------------------------------------------------
    // LIGHT / FAN
    // --------------------------------------------------------

    display.setCursor(
        0,
        25
    );

    display.print(
        "L:"
    );

    display.print(
        lightState
            ? "ON "
            : "OFF"
    );

    display.print(
        " F:"
    );

    display.println(
        fanState
            ? "ON"
            : "OFF"
    );

    // --------------------------------------------------------
    // MOTION
    // --------------------------------------------------------

    display.setCursor(
        0,
        37
    );

    display.print(
        "M:"
    );

    display.println(
        motionDetected
            ? "DETECTED"
            : "NONE"
    );

    // --------------------------------------------------------
    // SECURITY
    // --------------------------------------------------------

    display.setCursor(
        0,
        47
    );

    if (
        intrusionDetected
    )
    {
        display.println(
            "!!! INTRUDER !!!"
        );
    }
    else
    {
        display.print(
            "SEC:"
        );

        display.println(
            securityArmed
                ? "ARMED"
                : "SAFE"
        );
    }

    // --------------------------------------------------------
    // NETWORK
    // --------------------------------------------------------

    display.setCursor(
        0,
        57
    );

    display.print(
        "NET:"
    );

    if (
        mqttClient.connected()
    )
    {
        display.print(
            "MQTT"
        );
    }
    else if (
        WiFi.status() ==
        WL_CONNECTED
    )
    {
        display.print(
            "WIFI"
        );
    }
    else
    {
        display.print(
            "OFF"
        );
    }

    display.display();
}

// ============================================================
// 44. MODE STRING
// ============================================================

String getModeString()
{
    if (
        controlMode ==
        MODE_AUTO
    )
    {
        return "AUTO";
    }

    return "MANUAL";
}

// ============================================================
// 45. SECURITY STRING
// ============================================================

String getSecurityString()
{
    if (
        intrusionDetected
    )
    {
        return "ALERT";
    }

    if (
        securityArmed
    )
    {
        return "ARMED";
    }

    return "DISARMED";
}

// ============================================================
// 46. SERIAL DIAGNOSTICS
// ============================================================

void printSystemStatus()
{
    Serial.println();
    Serial.println(
        "------------------------------------------"
    );

    Serial.println(
        "SMART HOME SYSTEM STATUS"
    );

    Serial.println(
        "------------------------------------------"
    );

    // --------------------------------------------------------
    // NETWORK
    // --------------------------------------------------------

    Serial.print(
        "WiFi: "
    );

    Serial.println(
        WiFi.status() ==
            WL_CONNECTED
            ? "CONNECTED"
            : "DISCONNECTED"
    );

    if (
        WiFi.status() ==
        WL_CONNECTED
    )
    {
        Serial.print(
            "IP: "
        );

        Serial.println(
            WiFi.localIP()
        );

        Serial.print(
            "RSSI: "
        );

        Serial.println(
            WiFi.RSSI()
        );
    }

    Serial.print(
        "MQTT: "
    );

    Serial.println(
        mqttClient.connected()
            ? "CONNECTED"
            : "DISCONNECTED"
    );

    // --------------------------------------------------------
    // SENSOR DATA
    // --------------------------------------------------------

    Serial.print(
        "Temperature: "
    );

    if (
        isnan(temperature)
    )
    {
        Serial.println(
            "ERROR"
        );
    }
    else
    {
        Serial.print(
            temperature,
            1
        );

        Serial.println(
            " C"
        );
    }

    Serial.print(
        "Humidity: "
    );

    if (
        isnan(humidity)
    )
    {
        Serial.println(
            "ERROR"
        );
    }
    else
    {
        Serial.print(
            humidity,
            1
        );

        Serial.println(
            " %"
        );
    }

    Serial.print(
        "LDR ADC: "
    );

    Serial.println(
        ldrRaw
    );

    Serial.print(
        "Light Level: "
    );

    Serial.print(
        lightLevelPercent
    );

    Serial.println(
        " %"
    );

    Serial.print(
        "Room: "
    );

    Serial.println(
        isRoomDark()
            ? "DARK"
            : "BRIGHT"
    );

    Serial.print(
        "Motion: "
    );

    Serial.println(
        motionDetected
            ? "DETECTED"
            : "NO MOTION"
    );

    // --------------------------------------------------------
    // ACTUATORS
    // --------------------------------------------------------

    Serial.print(
        "Light: "
    );

    Serial.println(
        lightState
            ? "ON"
            : "OFF"
    );

    Serial.print(
        "Fan: "
    );

    Serial.println(
        fanState
            ? "ON"
            : "OFF"
    );

    // --------------------------------------------------------
    // SECURITY
    // --------------------------------------------------------

    Serial.print(
        "Security: "
    );

    Serial.println(
        getSecurityString()
    );

    // --------------------------------------------------------
    // MODE
    // --------------------------------------------------------

    Serial.print(
        "Mode: "
    );

    Serial.println(
        getModeString()
    );

    // --------------------------------------------------------
    // ENERGY
    // --------------------------------------------------------

    Serial.print(
        "Estimated Power: "
    );

    Serial.print(
        getEstimatedPower(),
        2
    );

    Serial.println(
        " W"
    );

    Serial.print(
        "Estimated Energy: "
    );

    Serial.print(
        getEstimatedEnergyWh(),
        4
    );

    Serial.println(
        " Wh"
    );

    // --------------------------------------------------------
    // SENSOR HEALTH
    // --------------------------------------------------------

    Serial.print(
        "Sensor Status: "
    );

    Serial.println(
        sensorFault
            ? "FAULT"
            : "OK"
    );

    Serial.println(
        "------------------------------------------"
    );
}
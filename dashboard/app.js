/*
 * Smart Home IoT Dashboard
 * Browser MQTT client using MQTT.js over secure WebSockets.
 *
 * ESP32 publishes over MQTT TCP 1883.
 * Browser connects to the same broker over WSS 8884.
 *
 * Public broker is for testing/demo only.
 */

const MQTT_URL = "wss://broker.hivemq.com:8884/mqtt";

const TOPICS = {
  temperature: "smart-home/telemetry/temperature",
  humidity: "smart-home/telemetry/humidity",
  lightLevel: "smart-home/telemetry/light",
  motion: "smart-home/telemetry/motion",

  lightState: "smart-home/state/light",
  fanState: "smart-home/state/fan",
  securityState: "smart-home/state/security",
  modeState: "smart-home/state/mode",
  wifiState: "smart-home/state/wifi",
  mqttState: "smart-home/state/mqtt",

  lightCommand: "smart-home/cmd/light",
  fanCommand: "smart-home/cmd/fan",
  securityCommand: "smart-home/cmd/security",
  modeCommand: "smart-home/cmd/mode",

  securityEvent: "smart-home/event/security",
  systemEvent: "smart-home/event/system",
  faultEvent: "smart-home/event/fault",

  power: "smart-home/energy/power",
  energy: "smart-home/energy/wh"
};

const state = {
  temperature: null,
  humidity: null,
  lightLevel: null,
  motion: "NO MOTION",
  light: "OFF",
  fan: "OFF",
  security: "DISARMED",
  mode: "AUTO",
  power: 0,
  energy: 0,
  connected: false
};

const history = {
  labels: [],
  temperature: [],
  humidity: []
};

let mqttClient = null;

const $ = (id) => document.getElementById(id);

function setText(id, value) {
  const el = $(id);
  if (el) el.textContent = value;
}

function setStatus(id, online) {
  const el = $(id);
  el.textContent = online ? "ONLINE" : "OFFLINE";
  el.className = `status-pill ${online ? "online" : "offline"}`;
}

function logMessage(topic, value) {
  const container = $("messageLog");

  const empty = container.querySelector(".log-empty");
  if (empty) empty.remove();

  const row = document.createElement("div");
  row.className = "log-item";

  const time = new Date().toLocaleTimeString();

  row.innerHTML = `
    <span class="log-time">${time}</span>
    <span class="log-topic">${escapeHtml(topic)}</span>
    <span class="log-value">${escapeHtml(value)}</span>
  `;

  container.prepend(row);

  while (container.children.length > 50) {
    container.removeChild(container.lastChild);
  }
}

function escapeHtml(value) {
  return String(value)
    .replaceAll("&", "&amp;")
    .replaceAll("<", "&lt;")
    .replaceAll(">", "&gt;")
    .replaceAll('"', "&quot;")
    .replaceAll("'", "&#039;");
}

function publish(topic, payload) {
  if (!mqttClient || !mqttClient.connected) {
    setSystemStatus("Dashboard offline", "MQTT connection is not available.");
    return;
  }

  mqttClient.publish(topic, payload, { qos: 0, retain: false });
  logMessage(`TX → ${topic}`, payload);
}

function setSystemStatus(headline, message) {
  setText("systemHeadline", headline);
  setText("systemMessage", message);
}

function updateUI() {
  setText("temperature", state.temperature === null ? "--" : state.temperature.toFixed(1));
  setText("humidity", state.humidity === null ? "--" : state.humidity.toFixed(1));
  setText("lightLevel", state.lightLevel === null ? "--" : Math.round(state.lightLevel));

  setText(
    "temperatureState",
    state.temperature === null
      ? "Waiting for sensor"
      : state.temperature >= 30
        ? "Fan automation threshold active"
        : "Normal range"
  );

  setText(
    "humidityState",
    state.humidity === null ? "Waiting for sensor" : "DHT22 telemetry"
  );

  setText(
    "roomState",
    state.lightLevel === null
      ? "Unknown"
      : state.lightLevel < 30
        ? "DARK"
        : "BRIGHT"
  );

  setText("motionState", state.motion);
  setText(
    "motionFoot",
    state.motion === "DETECTED"
      ? "Movement detected"
      : "No movement"
  );

  setText("lightState", state.light);
  setText("fanState", state.fan);
  setText("securityState", state.security);
  setText("modeValue", state.mode);

  setText("powerValue", `${Number(state.power).toFixed(2)} W`);
  setText("energyValue", `${Number(state.energy).toFixed(4)} Wh`);

  updateSecurityUI();
  updateModeButtons();
}

function updateSecurityUI() {
  const badge = $("securityBadge");
  const icon = $("securityIcon");

  const alert = state.security === "ALERT";

  badge.textContent = alert ? "ALERT" : state.security;
  badge.className = `security-badge ${alert ? "alert" : "safe"}`;

  icon.textContent = alert ? "!" : "✓";
  icon.className = `security-icon ${alert ? "alert" : ""}`;

  if (alert) {
    setSystemStatus(
      "Security alert detected",
      "PIR motion has triggered the armed security system."
    );
  }
}

function updateModeButtons() {
  document.querySelectorAll("[data-mode]").forEach((button) => {
    button.classList.toggle(
      "active",
      button.dataset.mode === state.mode
    );
  });
}

function updateConnectionUI(connected) {
  state.connected = connected;

  setStatus("mqttState", connected);
  setStatus("wifiState", connected);

  $("systemDot").className =
    `pulse-dot ${connected ? "" : "offline-dot"}`;

  if (connected) {
    setSystemStatus(
      "ESP32 online",
      "Live MQTT telemetry and remote controls are active."
    );
  } else {
    setSystemStatus(
      "MQTT disconnected",
      "Trying to reconnect to the MQTT broker..."
    );
  }
}

function addChartPoint() {
  if (state.temperature === null && state.humidity === null) return;

  const now = new Date().toLocaleTimeString();

  history.labels.push(now);
  history.temperature.push(state.temperature);
  history.humidity.push(state.humidity);

  if (history.labels.length > 30) {
    history.labels.shift();
    history.temperature.shift();
    history.humidity.shift();
  }

  sensorChart.update("none");
}

const sensorChart = new Chart($("sensorChart"), {
  type: "line",
  data: {
    labels: history.labels,
    datasets: [
      {
        label: "Temperature °C",
        data: history.temperature,
        tension: 0.35,
        borderWidth: 2,
        pointRadius: 1
      },
      {
        label: "Humidity %",
        data: history.humidity,
        tension: 0.35,
        borderWidth: 2,
        pointRadius: 1
      }
    ]
  },
  options: {
    responsive: true,
    maintainAspectRatio: false,
    plugins: {
      legend: {
        labels: {
          color: "#8ea1b8",
          boxWidth: 12,
          font: { size: 10 }
        }
      }
    },
    scales: {
      x: {
        ticks: {
          color: "#60738b",
          maxTicksLimit: 7,
          font: { size: 9 }
        },
        grid: {
          color: "rgba(255,255,255,.04)"
        }
      },
      y: {
        ticks: {
          color: "#60738b",
          font: { size: 9 }
        },
        grid: {
          color: "rgba(255,255,255,.04)"
        }
      }
    }
  }
});

function handleMessage(topic, messageBuffer) {
  const value = messageBuffer.toString();
  logMessage(topic, value);

  switch (topic) {
    case TOPICS.temperature:
      state.temperature = Number(value);
      addChartPoint();
      break;

    case TOPICS.humidity:
      state.humidity = Number(value);
      addChartPoint();
      break;

    case TOPICS.lightLevel:
      state.lightLevel = Number(value);
      break;

    case TOPICS.motion:
      state.motion = value;
      break;

    case TOPICS.lightState:
      state.light = value;
      break;

    case TOPICS.fanState:
      state.fan = value;
      break;

    case TOPICS.securityState:
      state.security = value;
      break;

    case TOPICS.modeState:
      state.mode = value;
      break;

    case TOPICS.power:
      state.power = Number(value);
      break;

    case TOPICS.energy:
      state.energy = Number(value);
      break;

    case TOPICS.securityEvent:
      $("securityEvent").textContent = `${new Date().toLocaleTimeString()} — ${value}`;

      if (value === "INTRUSION_DETECTED") {
        state.security = "ALERT";
      }

      break;

    case TOPICS.faultEvent:
      setSystemStatus(
        "Sensor fault",
        value
      );
      break;

    case TOPICS.systemEvent:
      setText("lastUpdate", value);
      break;

    case TOPICS.wifiState:
      break;

    case TOPICS.mqttState:
      break;
  }

  setText(
    "lastUpdate",
    `Updated ${new Date().toLocaleTimeString()}`
  );

  updateUI();
}

function connectMQTT() {
  if (mqttClient) {
    try {
      mqttClient.end(true);
    } catch (_) {}
  }

  const clientId =
    `dashboard-${Math.random().toString(16).slice(2, 10)}`;

  mqttClient = mqtt.connect(MQTT_URL, {
    clientId,
    clean: true,
    reconnectPeriod: 3000,
    connectTimeout: 10000
  });

  mqttClient.on("connect", () => {
    updateConnectionUI(true);

    const subscriptions = [
      "smart-home/telemetry/#",
      "smart-home/state/#",
      "smart-home/event/#",
      "smart-home/energy/#"
    ];

    mqttClient.subscribe(subscriptions, { qos: 0 }, (error) => {
      if (error) {
        setSystemStatus(
          "Subscription error",
          error.message
        );
      } else {
        logMessage("SYSTEM", "Subscribed to ESP32 telemetry/state/event topics");
      }
    });
  });

  mqttClient.on("message", handleMessage);

  mqttClient.on("reconnect", () => {
    updateConnectionUI(false);
  });

  mqttClient.on("offline", () => {
    updateConnectionUI(false);
  });

  mqttClient.on("close", () => {
    updateConnectionUI(false);
  });

  mqttClient.on("error", (error) => {
    console.error("MQTT error:", error);
    setSystemStatus(
      "MQTT connection error",
      error.message || "Unable to connect."
    );
  });
}

document.querySelectorAll("[data-device][data-command]").forEach((button) => {
  button.addEventListener("click", () => {
    const device = button.dataset.device;
    const command = button.dataset.command;

    const topic =
      device === "light"
        ? TOPICS.lightCommand
        : TOPICS.fanCommand;

    publish(topic, command);
  });
});

document.querySelectorAll("[data-mode]").forEach((button) => {
  button.addEventListener("click", () => {
    publish(TOPICS.modeCommand, button.dataset.mode);
  });
});

$("armBtn").addEventListener("click", () => {
  publish(TOPICS.securityCommand, "ARM");
});

$("disarmBtn").addEventListener("click", () => {
  publish(TOPICS.securityCommand, "DISARM");
});

$("reconnectBtn").addEventListener("click", () => {
  connectMQTT();
});

$("clearLogBtn").addEventListener("click", () => {
  $("messageLog").innerHTML =
    '<div class="log-empty">Message log cleared.</div>';
});

updateUI();
connectMQTT();

(() => {
  "use strict";

  const status = document.getElementById("status");
  const connectionDot = document.getElementById("connection-dot");
  const dataToggle = document.getElementById("data-toggle");
  const autoToggle = document.getElementById("auto-toggle");
  const dataModePill = document.getElementById("data-mode-pill");
  const autoModePill = document.getElementById("auto-mode-pill");
  const lastUpdate = document.getElementById("last-update");
  const rawMessage = document.getElementById("raw-message");
  const chartCanvas = document.getElementById("trend-chart");
  const chartEmpty = document.getElementById("chart-empty");
  const sampleCount = document.getElementById("sample-count");
  const historyBody = document.getElementById("data-history");
  const publishInput = document.getElementById("publish-message");
  const publishButton = document.getElementById("publish-button");
  const publishStatus = document.getElementById("publish-status");

  const receiveTopic = "UP";
  const publishTopic = "DOWN";
  const host = window.location.hostname || "47.108.215.227";
  const brokerUrl = `ws://${host}:9001/mqtt`;
  const clientId = `boa_${Math.random().toString(16).slice(2, 14)}`;
  const historyLimit = 30;
  const samples = [];
  const actuatorState = { led: null, beep: null, sg90: null, xxx: null };
  let client;

  function setConnectionState(text, state) {
    status.textContent = text;
    connectionDot.className = `connection-dot${state ? ` ${state}` : ""}`;
  }

  function formatValue(value) {
    if (value === null || value === undefined || value === "" || Number.isNaN(Number(value))) return "--";
    const number = Number(value);
    return Number.isInteger(number) ? String(number) : number.toFixed(2);
  }

  function setText(id, value) {
    const element = document.getElementById(id);
    if (element) element.textContent = formatValue(value);
  }

  function setPill(element, label, enabled) {
    element.classList.toggle("active", enabled);
    element.innerHTML = `${label}：<strong>${enabled ? "开启" : "关闭"}</strong>`;
  }

  function setActuatorState(device, value) {
    if (!(device in actuatorState)) return;
    const numericValue = Number(value) === 1 ? 1 : 0;
    actuatorState[device] = numericValue;
    const stateElement = document.getElementById(`${device}-state`);
    if (stateElement) stateElement.textContent = numericValue ? "已开启" : "已关闭";
    const card = document.querySelector(`[data-device="${device}"]`);
    if (!card) return;
    card.querySelectorAll("button").forEach((button) => {
      button.classList.toggle("selected", Number(button.dataset.value) === numericValue);
    });
  }

  function publish(payload, onComplete) {
    if (!client || !client.connected) {
      if (onComplete) onComplete(new Error("MQTT 尚未连接"));
      return;
    }
    client.publish(publishTopic, payload, { qos: 1 }, onComplete);
  }

  function parseDataMessage(payload) {
    const fields = payload.split(":");
    if (fields.length < 9 || fields[0].trim().toLowerCase() !== "data") return null;
    const values = fields.slice(1).map((item) => item.trim());
    return {
      temperature: values[0],
      humidity: values[1],
      mq2: values[2],
      light: values[3],
      thermal: values[4],
      led: values[5],
      sg90: values[6],
      beep: values[7]
    };
  }

  function updateMetrics(data) {
    setText("temperature", data.temperature);
    setText("humidity", data.humidity);
    setText("mq2", data.mq2);
    setText("light", data.light);
    setText("thermal", data.thermal);
    document.getElementById("temperature-note").textContent = "最近一次设备上报";
    document.getElementById("humidity-note").textContent = "最近一次设备上报";
    document.getElementById("mq2-note").textContent = "最近一次设备上报";
    setActuatorState("led", data.led);
    setActuatorState("sg90", data.sg90);
    setActuatorState("beep", data.beep);
  }

  function renderHistory() {
    historyBody.innerHTML = samples.slice(-8).reverse().map((sample) => `
      <tr>
        <td>${sample.time}</td>
        <td>${formatValue(sample.temperature)}</td>
        <td>${formatValue(sample.humidity)}</td>
        <td>${formatValue(sample.mq2)}</td>
        <td>${formatValue(sample.light)}</td>
        <td>${formatValue(sample.thermal)}</td>
        <td>${formatValue(sample.led)}</td>
        <td>${formatValue(sample.sg90)}</td>
        <td>${formatValue(sample.beep)}</td>
      </tr>`).join("");
  }

  function resizeCanvas() {
    const ratio = window.devicePixelRatio || 1;
    const rect = chartCanvas.getBoundingClientRect();
    chartCanvas.width = Math.max(1, Math.floor(rect.width * ratio));
    chartCanvas.height = Math.max(1, Math.floor(rect.height * ratio));
    const context = chartCanvas.getContext("2d");
    context.setTransform(ratio, 0, 0, ratio, 0, 0);
    drawChart();
  }

  function drawChart() {
    const context = chartCanvas.getContext("2d");
    const width = chartCanvas.clientWidth;
    const height = chartCanvas.clientHeight;
    context.clearRect(0, 0, width, height);
    if (!samples.length) {
      chartEmpty.hidden = false;
      return;
    }
    chartEmpty.hidden = true;
    const padding = { top: 24, right: 18, bottom: 28, left: 42 };
    const chartWidth = width - padding.left - padding.right;
    const chartHeight = height - padding.top - padding.bottom;
    const series = [
      { key: "temperature", color: "#146ef5" },
      { key: "humidity", color: "#138a5b" },
      { key: "mq2", color: "#c87510" }
    ];
    const numericValues = series.flatMap((item) => samples.map((sample) => Number(sample[item.key])).filter(Number.isFinite));
    const min = numericValues.length ? Math.min(...numericValues) : 0;
    const max = numericValues.length ? Math.max(...numericValues) : 1;
    const range = Math.max(max - min, 1);
    const yMin = min - range * .1;
    const yMax = max + range * .1;

    context.strokeStyle = "#d9e0e7";
    context.fillStyle = "#66727f";
    context.font = "11px Segoe UI, Microsoft YaHei, sans-serif";
    context.lineWidth = 1;
    for (let step = 0; step <= 4; step += 1) {
      const y = padding.top + chartHeight * step / 4;
      context.beginPath();
      context.moveTo(padding.left, y);
      context.lineTo(width - padding.right, y);
      context.stroke();
      const label = yMax - (yMax - yMin) * step / 4;
      context.fillText(formatValue(label), 8, y + 4);
    }

    series.forEach((item) => {
      context.beginPath();
      context.strokeStyle = item.color;
      context.lineWidth = 2.4;
      samples.forEach((sample, index) => {
        const value = Number(sample[item.key]);
        if (!Number.isFinite(value)) return;
        const x = padding.left + (samples.length === 1 ? chartWidth / 2 : chartWidth * index / (samples.length - 1));
        const y = padding.top + (yMax - value) / (yMax - yMin) * chartHeight;
        if (index === 0) context.moveTo(x, y); else context.lineTo(x, y);
      });
      context.stroke();
    });
  }

  function handleData(data, rawPayload) {
    const sample = { ...data, time: new Date().toLocaleTimeString("zh-CN", { hour12: false }) };
    samples.push(sample);
    if (samples.length > historyLimit) samples.shift();
    rawMessage.textContent = rawPayload;
    sampleCount.textContent = `${samples.length} 个采样点`;
    lastUpdate.innerHTML = `最后更新：<strong>${sample.time}</strong>`;
    updateMetrics(data);
    renderHistory();
    drawChart();
  }

  dataToggle.addEventListener("change", () => {
    const value = dataToggle.checked ? 1 : 0;
    publish(`getdata:${value}`, (error) => {
      if (error) {
        dataToggle.checked = !dataToggle.checked;
        setPill(dataModePill, "自动上报", dataToggle.checked);
        publishStatus.textContent = `发送失败：${error.message}`;
        return;
      }
      setPill(dataModePill, "自动上报", Boolean(value));
      publishStatus.textContent = `已发送 getdata:${value}`;
    });
  });

  autoToggle.addEventListener("change", () => {
    const value = autoToggle.checked ? 1 : 0;
    publish(`auto:${value}`, (error) => {
      if (error) {
        autoToggle.checked = !autoToggle.checked;
        setPill(autoModePill, "自动模式", autoToggle.checked);
        publishStatus.textContent = `发送失败：${error.message}`;
        return;
      }
      setPill(autoModePill, "自动模式", Boolean(value));
      publishStatus.textContent = `已发送 auto:${value}`;
    });
  });

  document.querySelectorAll(".actuator").forEach((card) => {
    const device = card.dataset.device;
    card.querySelectorAll("button").forEach((button) => {
      button.addEventListener("click", () => {
        const value = Number(button.dataset.value);
        publish(`set:${device}:1:${value}`, (error) => {
          if (error) {
            publishStatus.textContent = `${device} 控制失败：${error.message}`;
            return;
          }
          setActuatorState(device, value);
          publishStatus.textContent = `已发送 set:${device}:1:${value}`;
        });
      });
    });
  });

  publishButton.addEventListener("click", () => {
    const payload = publishInput.value;
    if (!payload.trim()) {
      publishStatus.textContent = "请输入要发布的字符串。";
      return;
    }
    publish(payload, (error) => {
      publishStatus.textContent = error ? `发布失败：${error.message}` : `已发布到 ${publishTopic}：${payload}`;
    });
  });

  if (typeof mqtt === "undefined") {
    setConnectionState("未找到 mqtt-5.10.4.min.js", "error");
    return;
  }

  client = mqtt.connect(brokerUrl, {
    clientId,
    protocolVersion: 4,
    clean: true,
    connectTimeout: 10000,
    reconnectPeriod: 2000
  });

  client.on("connect", () => {
    setConnectionState("已连接，正在订阅 UP...", "online");
    client.subscribe(receiveTopic, (error) => {
      if (error) {
        setConnectionState(`订阅失败：${error.message}`, "error");
        return;
      }
      setConnectionState("已连接，等待 STM32 上报...", "online");
    });
  });

  client.on("message", (receivedTopic, payload) => {
    if (receivedTopic !== receiveTopic) return;
    const text = payload.toString().trim();
    const data = parseDataMessage(text);
    if (data) {
      handleData(data, text);
      return;
    }
    const ack = text.match(/^ack:(led|beep|sg90|xxx):(0|1):(0|1)$/i);
    if (ack) {
      const device = ack[1].toLowerCase();
      const requestedValue = Number(ack[2]);
      const success = Number(ack[3]) === 1;
      if (success) setActuatorState(device, requestedValue);
      publishStatus.textContent = `收到 ${text}`;
    }
    rawMessage.textContent = text;
  });

  client.on("reconnect", () => setConnectionState("连接断开，正在重连...", ""));
  client.on("error", (error) => setConnectionState(`连接错误：${error.message}`, "error"));
  client.on("offline", () => setConnectionState("MQTT 离线，等待重连...", "error"));

  window.addEventListener("resize", resizeCanvas);
  resizeCanvas();
})();

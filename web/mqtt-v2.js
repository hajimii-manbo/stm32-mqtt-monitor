(() => {
  "use strict";

  // 浏览器从 UP 接收 STM32 状态，并向 DOWN 发布控制命令。
  const receiveTopic = "UP";
  const publishTopic = "DOWN";
  // 页面与 Broker 同主机时取当前域名；本地文件打开时使用备用服务器地址。
  const host = window.location.hostname || "47.108.215.227";
  // OLED 屏幕默认按开启处理，因此用户首次点击会发送关闭命令。
  const states = { led: null, beep: null, sg90: null, oled: 1 };
  // 点击后到设备确认前的临时目标状态，与已确认状态分开管理。
  const pendingStates = {};
  let client;

  const $ = (selector) => document.querySelector(selector);
  const status = $("#status");
  const connectionDot = $("#connection-dot");
  const publishStatus = $("#publish-status");

  function formatValue(value) {
    if (value === null || value === undefined || value === "" || Number.isNaN(Number(value))) return "--";
    const number = Number(value);
    return Number.isInteger(number) ? String(number) : number.toFixed(2);
  }

  function setConnection(text, state) {
    status.textContent = text;
    connectionDot.className = `connection-dot${state ? ` ${state}` : ""}`;
  }

  function setValue(id, value) {
    const element = document.getElementById(id);
    if (element) element.textContent = formatValue(value);
  }

  function setModeBadge(id, label, enabled) {
    const element = document.getElementById(id);
    element.textContent = `${label}：${enabled ? "开启" : "关闭"}`;
    element.classList.toggle("active", enabled);
  }

  function publish(payload, callback) {
    if (!client || !client.connected) {
      callback(new Error("MQTT 尚未连接"));
      return;
    }
    client.publish(publishTopic, payload, { qos: 1 }, callback);
  }

  // 解析 Data 冒号分隔报文。兼容新增人体检测字段前后的两种固件格式，避免后续字段错位。
  // 新格式：Data:温度:湿度:人体检测:MQ2:光敏:热敏:LED:S90:蜂鸣器。
  // 旧格式：Data:温度:湿度:MQ2:光敏:热敏:LED:S90:蜂鸣器。
  function parseData(payload) {
    const fields = payload.split(":");
    if (fields[0].trim().toLowerCase() !== "data" || (fields.length !== 9 && fields.length !== 10)) return null;
    const values = fields.slice(1).map((value) => value.trim());
    const [temperature, humidity] = values;
    const hasPresence = values.length === 9;
    const presence = hasPresence ? values[2] : null;
    const [mq2, light, thermal, led, sg90, beep] = values.slice(hasPresence ? 3 : 2);
    return { temperature, humidity, presence, mq2, light, thermal, led, sg90, beep };
  }

  // 光敏、热敏用四根柱子表示相对等级；当前换算假定传感器值范围约为 0-100。
  function setLevelBars(id, value) {
    const number = Number(value);
    const bars = document.querySelectorAll(`#${id} i`);
    const level = Number.isFinite(number) ? Math.max(0, Math.min(4, Math.round(number / 25))) : 0;
    bars.forEach((bar, index) => bar.classList.toggle("on", index < level));
  }

  // 人体检测协议值 0 表示无人、1 表示有人；缺失或异常值显示等待检测。
  function updatePresence(value) {
    const state = value === "1" ? "present" : value === "0" ? "absent" : "unknown";
    const text = { present: "有人", absent: "无人", unknown: "等待检测" };
    $("#presence-card").dataset.presence = state;
    $("#presence-status").textContent = text[state];
  }

  // 将一条 Data 消息同步到数字、图形以及其中携带的执行器状态。
  function updateSensorGraphics(data) {
    updatePresence(data.presence);
    setValue("temperature", data.temperature);
    setValue("humidity", data.humidity);
    setValue("mq2", data.mq2);
    setValue("light", data.light);
    setValue("thermal", data.thermal);
    const temperature = Number(data.temperature);
    const humidity = Number(data.humidity);
    const mq2 = Number(data.mq2);
    // 传感器图形通过 CSS 自定义属性更新：温度按 0-50°C 映射液柱，湿度按百分比填充水滴。
    // MQ2 按 0-100 映射到 -75° 至 75° 的指针范围，超出部分限制在端点。
    if (Number.isFinite(temperature)) $("#thermometer").style.setProperty("--thermo-fill", `${Math.max(5, Math.min(95, temperature / 50 * 100))}%`);
    if (Number.isFinite(humidity)) $("#droplet").style.setProperty("--humidity-fill", `${Math.max(5, Math.min(95, humidity))}%`);
    if (Number.isFinite(mq2)) $("#mq2-gauge").style.setProperty("--gauge-angle", `${-75 + Math.max(0, Math.min(100, mq2)) * 1.5}deg`);
    setLevelBars("light-bars", data.light);
    setLevelBars("thermal-bars", data.thermal);
    setActuatorState("led", data.led);
    setActuatorState("sg90", data.sg90);
    setActuatorState("beep", data.beep);
  }

  // 设备确认状态的统一入口：Data 和成功 ack 都通过此处更新内存状态及卡片外观。
  function setActuatorState(device, value) {
    if (!(device in states)) return;
    if (value !== "0" && value !== "1" && value !== 0 && value !== 1) {
      states[device] = null;
      delete pendingStates[device];
      const unknownCard = $(`.actuator-card[data-device="${device}"]`);
      const unknownLabel = $(`#${device}-status`);
      if (unknownCard) unknownCard.classList.remove("on");
      if (unknownLabel) unknownLabel.textContent = "状态未知";
      return;
    }
    const normalized = Number(value) === 1 ? 1 : 0;
    states[device] = normalized;
    delete pendingStates[device];
    const card = $(`.actuator-card[data-device="${device}"]`);
    const label = $(`#${device}-status`);
    if (card) card.classList.toggle("on", normalized === 1);
    if (label) label.textContent = normalized ? "已开启" : "已关闭";
    if (device === "sg90" && card) card.querySelector(".servo").style.setProperty("--servo-angle", normalized ? "35deg" : "-35deg");
  }

  // 点击后立即显示目标外观以提供反馈；该临时显示不等于 STM32 已执行成功。
  function showOptimisticState(device, value) {
    const normalized = value === 1 ? 1 : 0;
    pendingStates[device] = normalized;
    const card = $(`.actuator-card[data-device="${device}"]`);
    const label = $(`#${device}-status`);
    if (card) card.classList.toggle("on", normalized === 1);
    if (label) label.textContent = normalized ? "发送中 · 开启" : "发送中 · 关闭";
    if (device === "sg90" && card) card.querySelector(".servo").style.setProperty("--servo-angle", normalized ? "35deg" : "-35deg");
  }

  // 整张执行器卡片都是按钮。点击时按最近确认状态取反，发布 set:<设备>:1:<状态>。
  document.querySelectorAll(".actuator-card").forEach((card) => {
    card.addEventListener("click", () => {
      const device = card.dataset.device;
      // 离线时不做乐观显示，也不排队保存旧控制命令，避免灯亮起但实际没有发送。
      if (!client || !client.connected) {
        publishStatus.textContent = "MQTT 尚未连接，执行器状态未改变。";
        return;
      }

      // 有未确认命令时以它为当前目标；因此快速连续点击会在 1 和 0 之间正常切换。
      const previousTarget = Object.hasOwn(pendingStates, device) ? pendingStates[device] : states[device];
      const next = previousTarget === 1 ? 0 : 1;
      const previousConfirmed = states[device];
      const hadPreviousPending = Object.hasOwn(pendingStates, device);
      showOptimisticState(device, next);
      // MQTT 发布回调只确认 Broker 收到；设备执行结果以之后收到的 Data 或 ack 为准。
      publish(`set:${device}:1:${next}`, (error) => {
        if (error) {
          // 只回滚仍然有效的这次点击，防止较早的回调覆盖用户后续的新命令。
          if (pendingStates[device] === next) {
            if (hadPreviousPending) showOptimisticState(device, previousTarget);
            else setActuatorState(device, previousConfirmed);
          }
          publishStatus.textContent = `${device} 控制失败：${error.message}`;
          return;
        }
        publishStatus.textContent = `已发送 set:${device}:1:${next}`;
      });
    });
  });

  // 自动上报开关发送 getdata:0/1；开启后由 STM32 按固件设置的周期上报 Data。
  $("#data-toggle").addEventListener("change", (event) => {
    const value = event.target.checked ? 1 : 0;
    publish(`getdata:${value}`, (error) => {
      if (error) event.target.checked = !event.target.checked;
      setModeBadge("data-badge", "上报", event.target.checked);
      publishStatus.textContent = error ? `发送失败：${error.message}` : `已发送 getdata:${value}`;
    });
  });

  // 自动模式开关发送 auto:0/1，实际传感器联动由 STM32 完成。
  $("#auto-toggle").addEventListener("change", (event) => {
    const value = event.target.checked ? 1 : 0;
    publish(`auto:${value}`, (error) => {
      if (error) event.target.checked = !event.target.checked;
      setModeBadge("auto-badge", "联动", event.target.checked);
      publishStatus.textContent = error ? `发送失败：${error.message}` : `已发送 auto:${value}`;
    });
  });

  // 通用调试入口：把输入框的字符串原样发送到 DOWN 主题。
  $("#publish-button").addEventListener("click", () => {
    const payload = $("#publish-message").value;
    if (!payload.trim()) { publishStatus.textContent = "请输入要发布的字符串"; return; }
    publish(payload, (error) => { publishStatus.textContent = error ? `发布失败：${error.message}` : `已发布到 ${publishTopic}：${payload}`; });
  });

  if (typeof mqtt === "undefined") { setConnection("未找到 mqtt-5.10.4.min.js", "error"); return; }
  // 浏览器通过 WebSocket 连接 Broker：9001 为 WebSocket 端口，/mqtt 为服务端路径。
  // 随机 clientId 避免多个网页互相顶掉连接；断开后每 2 秒由 MQTT.js 自动重连。
  client = mqtt.connect(`ws://${host}:9001/mqtt`, { clientId: `v2_${Math.random().toString(16).slice(2, 14)}`, protocolVersion: 4, clean: true, connectTimeout: 10000, reconnectPeriod: 2000 });
  client.on("connect", () => {
    setConnection("已连接，正在订阅 UP...", "online");
    // 初次连接和每次重连后都重新订阅 UP 主题。
    client.subscribe(receiveTopic, (error) => setConnection(error ? `订阅失败：${error.message}` : "已连接，等待设备数据...", error ? "error" : "online"));
  });
  // 仅消费 UP 主题；优先解析 Data，随后识别 ack，其余报文仍展示在原始报文区。
  client.on("message", (receivedTopic, payload) => {
    if (receivedTopic !== receiveTopic) return;
    const text = payload.toString().trim();
    $("#raw-message").textContent = text;
    const data = parseData(text);
    if (data) {
      updateSensorGraphics(data);
      $("#last-update").textContent = `最近更新：${new Date().toLocaleTimeString("zh-CN", { hour12: false })}`;
      return;
    }
    // ack 格式为 ack:<设备>:<设备编号>:<执行结果>；最后一段 1 成功、0 失败。
    // ACK 不回传开关目标，因此成功时用当前待确认命令的目标更新界面。
    const ack = text.match(/^ack:(led|beep|sg90|oled):(\d+):(0|1)$/i);
    if (ack) {
      const device = ack[1].toLowerCase();
      const deviceIndex = ack[2];
      const success = Number(ack[3]) === 1;
      if (success) {
        // ACK 只包含设备编号和成功标志；成功时将当前待确认目标作为设备已执行状态。
        if (Object.hasOwn(pendingStates, device)) setActuatorState(device, pendingStates[device]);
        publishStatus.textContent = `${device}（编号 ${deviceIndex}）控制成功`;
      } else {
        // 设备拒绝命令时恢复最后一次由 Data 确认的状态。
        if (Object.hasOwn(pendingStates, device)) setActuatorState(device, states[device]);
        publishStatus.textContent = `${device}（编号 ${deviceIndex}）控制失败`;
      }
    }
  });
  client.on("reconnect", () => setConnection("连接断开，正在重连...", ""));
  client.on("offline", () => setConnection("MQTT 离线，等待重连...", "error"));
  client.on("error", (error) => setConnection(`连接错误：${error.message}`, "error"));
})();

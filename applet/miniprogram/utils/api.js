const { config } = require("./config");

function request(options) {
  return new Promise((resolve, reject) => {
    wx.request({
      timeout: config.requestTimeoutMs,
      ...options,
      header: {
        authorization: config.authorization,
        "content-type": "application/json",
        ...(options.header || {})
      },
      success: (res) => {
        if (res.statusCode >= 200 && res.statusCode < 300) {
          resolve(res.data);
          return;
        }

        reject(new Error(`HTTP ${res.statusCode}`));
      },
      fail: reject
    });
  });
}

function toPropertyMap(payload) {
  const raw = payload && payload.data ? payload.data : payload;
  const list = Array.isArray(raw) ? raw : raw && raw.params ? raw.params : raw || {};

  if (!Array.isArray(list)) {
    return list;
  }

  return list.reduce((result, item) => {
    if (!item) return result;
    const key = item.identifier || item.name;
    if (key) result[key] = item;
    return result;
  }, {});
}

function pickValue(map, identifier) {
  const item = map[identifier];
  if (item && typeof item === "object" && "value" in item) {
    return item.value;
  }
  return item;
}

function toNumber(value, fallback) {
  const numberValue = Number(value);
  return Number.isNaN(numberValue) ? fallback : numberValue;
}

function toBoolean(value, fallback) {
  if (value === true || value === 1 || value === "1" || value === "true") return true;
  if (value === false || value === 0 || value === "0" || value === "false") return false;
  return fallback;
}

function formatTime(date) {
  return `${date.getHours().toString().padStart(2, "0")}:${date
    .getMinutes()
    .toString()
    .padStart(2, "0")}:${date.getSeconds().toString().padStart(2, "0")}`;
}

function normalizeSnapshot(payload, previous) {
  const map = toPropertyMap(payload);
  const property = config.properties;
  const terminal1 = previous && previous.terminals ? previous.terminals[0] : {};
  const terminal2 = previous && previous.terminals ? previous.terminals[1] : {};
  const alarmConfig = previous && previous.alarmConfig ? previous.alarmConfig : {};

  return {
    device: {
      name: config.deviceName,
      online: true,
      statusText: "设备在线",
      statusClass: "is-online",
      lastUpdate: formatTime(new Date())
    },
    terminals: [
      {
        id: 1,
        name: "终端1",
        temperature: toNumber(pickValue(map, property.temperature1), terminal1.temperature),
        humidity: toNumber(pickValue(map, property.humidity1), terminal1.humidity),
        alarm: toBoolean(pickValue(map, property.alarm1), terminal1.alarm)
      },
      {
        id: 2,
        name: "终端2",
        temperature: toNumber(pickValue(map, property.temperature2), terminal2.temperature),
        humidity: toNumber(pickValue(map, property.humidity2), terminal2.humidity),
        alarm: toBoolean(pickValue(map, property.alarm2), terminal2.alarm)
      }
    ],
    alarmConfig: {
      tempLimit: toNumber(pickValue(map, property.tempLimit), alarmConfig.tempLimit),
      humiLimit: toNumber(pickValue(map, property.humiLimit), alarmConfig.humiLimit),
      alarmEnable: toBoolean(pickValue(map, property.alarmEnable), alarmConfig.alarmEnable)
    }
  };
}

async function getDeviceSnapshot(previous) {
  const payload = await request({
    url: config.urls.queryProperty,
    method: "GET"
  });
  return normalizeSnapshot(payload, previous);
}

function setAlarmConfig(alarmConfig) {
  return request({
    url: config.urls.setProperty,
    method: "POST",
    data: {
      product_id: config.productId,
      device_name: config.deviceName,
      params: {
        [config.properties.tempLimit]: Number(alarmConfig.tempLimit),
        [config.properties.humiLimit]: Number(alarmConfig.humiLimit),
        [config.properties.alarmEnable]: Boolean(alarmConfig.alarmEnable)
      }
    }
  });
}

module.exports = {
  getDeviceSnapshot,
  setAlarmConfig
};

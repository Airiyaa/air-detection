const { config } = require("../../utils/config");
const { getDeviceSnapshot, setAlarmConfig } = require("../../utils/api");

const demoSnapshot = {
  device: {
    name: config.deviceName,
    online: false,
    statusText: "等待数据",
    statusClass: "is-waiting",
    lastUpdate: "--:--:--"
  },
  terminals: [
    {
      id: 1,
      name: "终端1",
      temperature: 28,
      humidity: 42,
      alarm: false
    },
    {
      id: 2,
      name: "终端2",
      temperature: 31,
      humidity: 68,
      alarm: false
    }
  ],
  alarmConfig: {
    tempLimit: 35,
    humiLimit: 80,
    alarmEnable: true
  }
};

function clamp(value, min, max) {
  return Math.max(min, Math.min(max, value));
}

function toNumber(value, fallback) {
  const numberValue = Number(value);
  return Number.isNaN(numberValue) ? fallback : numberValue;
}

function toBoolean(value) {
  return value === true || value === 1 || value === "1" || value === "true";
}

function toPercent(value, max) {
  const numberValue = Number(value);
  if (Number.isNaN(numberValue)) return 0;
  return clamp(Math.round((numberValue / max) * 100), 0, 100);
}

function formatValue(value) {
  const numberValue = Number(value);
  if (Number.isNaN(numberValue)) return "--";
  return Number.isInteger(numberValue) ? String(numberValue) : numberValue.toFixed(1);
}

function getDeviceSummary(device, terminals, alarmConfig) {
  if (!device.online) {
    return {
      ...device,
      statusText: device.statusText || "设备离线",
      statusClass: "is-offline",
      summaryText: "等待 Test222 云端数据",
      toneClass: "tone-cold"
    };
  }

  if (!alarmConfig.alarmEnable) {
    return {
      ...device,
      statusText: "报警关闭",
      statusClass: "is-disabled",
      summaryText: "报警总开关已关闭",
      toneClass: "tone-normal"
    };
  }

  const hasAlarm = terminals.some((terminal) => terminal.isAlarm);
  return {
    ...device,
    statusText: hasAlarm ? "存在报警" : "设备在线",
    statusClass: hasAlarm ? "is-alert" : "is-online",
    summaryText: hasAlarm ? "请检查异常终端" : "双终端运行正常",
    toneClass: hasAlarm ? "tone-warm" : "tone-normal"
  };
}

function enrichTerminal(terminal, alarmConfig) {
  const temperature = toNumber(terminal.temperature, NaN);
  const humidity = toNumber(terminal.humidity, NaN);
  const alarmEnabled = alarmConfig.alarmEnable !== false;
  const tempOver = alarmEnabled && !Number.isNaN(temperature) && temperature > alarmConfig.tempLimit;
  const humiOver = alarmEnabled && !Number.isNaN(humidity) && humidity > alarmConfig.humiLimit;
  const cloudAlarm = alarmEnabled && toBoolean(terminal.alarm);
  const isAlarm = tempOver || humiOver || cloudAlarm;

  return {
    ...terminal,
    temperature,
    humidity,
    temperatureText: formatValue(temperature),
    humidityText: formatValue(humidity),
    tempPercent: toPercent(temperature, 50),
    humiPercent: toPercent(humidity, 100),
    tempOver,
    humiOver,
    isAlarm,
    alarmText: alarmEnabled ? (isAlarm ? "报警" : "正常") : "已关闭",
    alarmDesc: alarmEnabled
      ? isAlarm
        ? tempOver
          ? "温度超过阈值"
          : humiOver
            ? "湿度超过阈值"
            : "云端报警触发"
        : "数据处于安全范围"
      : "报警总开关关闭",
    statusClass: alarmEnabled ? (isAlarm ? "is-alert" : "is-normal") : "is-disabled",
    cardClass: alarmEnabled ? (isAlarm ? "is-alarm" : "is-normal") : "is-disabled"
  };
}

function enrichSnapshot(snapshot) {
  const alarmConfig = {
    tempLimit: toNumber(snapshot.alarmConfig.tempLimit, 35),
    humiLimit: toNumber(snapshot.alarmConfig.humiLimit, 80),
    alarmEnable: snapshot.alarmConfig.alarmEnable !== false
  };
  const terminals = snapshot.terminals.map((terminal) => enrichTerminal(terminal, alarmConfig));
  const device = getDeviceSummary(snapshot.device, terminals, alarmConfig);

  return {
    device,
    terminals,
    alarmConfig,
    alarmForm: {
      tempLimit: String(alarmConfig.tempLimit),
      humiLimit: String(alarmConfig.humiLimit),
      alarmEnable: alarmConfig.alarmEnable
    }
  };
}

Page({
  data: {
    ...enrichSnapshot(demoSnapshot),
    loading: false,
    saving: false,
    message: "等待连接 OneNET 云平台"
  },

  onLoad() {
    this.startPolling();
  },

  onUnload() {
    this.stopPolling();
  },

  startPolling() {
    this.stopPolling();
    this.refreshFromCloud();
    this.pollTimer = setInterval(() => {
      this.refreshFromCloud();
    }, config.pollIntervalMs);
  },

  stopPolling() {
    if (this.pollTimer) {
      clearInterval(this.pollTimer);
      this.pollTimer = null;
    }
  },

  async onRefreshTap() {
    await this.refreshFromCloud(true);
  },

  async refreshFromCloud(isManual) {
    if (this.data.loading) return;

    this.setData({
      loading: true,
      message: isManual ? "正在手动刷新..." : "正在同步 OneNET 数据..."
    });

    try {
      const snapshot = await getDeviceSnapshot({
        device: this.data.device,
        terminals: this.data.terminals,
        alarmConfig: this.data.alarmConfig
      });
      this.setData({
        ...enrichSnapshot(snapshot),
        loading: false,
        message: "数据已更新"
      });
      if (isManual) {
        wx.showToast({
          title: "刷新成功",
          icon: "success",
          duration: 900
        });
      }
    } catch (error) {
      const device = {
        ...this.data.device,
        online: false,
        statusText: "设备离线",
        statusClass: "is-offline"
      };
      this.setData({
        device,
        loading: false,
        message: error.message || "数据刷新失败，请检查 OneNET 配置"
      });
      wx.showToast({
        title: "数据刷新失败",
        icon: "none",
        duration: 1600
      });
    }
  },

  onTempLimitInput(event) {
    this.setData({
      "alarmForm.tempLimit": event.detail.value
    });
  },

  onHumiLimitInput(event) {
    this.setData({
      "alarmForm.humiLimit": event.detail.value
    });
  },

  onAlarmEnableChange(event) {
    const alarmEnable = event.detail.value;
    const alarmForm = {
      ...this.data.alarmForm,
      alarmEnable
    };
    const preview = enrichSnapshot({
      device: this.data.device,
      terminals: this.data.terminals,
      alarmConfig: {
        tempLimit: toNumber(alarmForm.tempLimit, this.data.alarmConfig.tempLimit),
        humiLimit: toNumber(alarmForm.humiLimit, this.data.alarmConfig.humiLimit),
        alarmEnable
      }
    });
    this.setData({
      ...preview,
      alarmForm
    });
  },

  async onSaveAlarmConfig() {
    if (this.data.saving) return;

    const tempLimit = toNumber(this.data.alarmForm.tempLimit, NaN);
    const humiLimit = toNumber(this.data.alarmForm.humiLimit, NaN);

    if (Number.isNaN(tempLimit) || tempLimit < -20 || tempLimit > 80) {
      wx.showToast({
        title: "温度阈值不合法",
        icon: "none"
      });
      return;
    }

    if (Number.isNaN(humiLimit) || humiLimit < 0 || humiLimit > 100) {
      wx.showToast({
        title: "湿度阈值不合法",
        icon: "none"
      });
      return;
    }

    const nextConfig = {
      tempLimit,
      humiLimit,
      alarmEnable: this.data.alarmForm.alarmEnable
    };

    this.setData({
      saving: true,
      message: "正在下发报警参数..."
    });

    try {
      await setAlarmConfig(nextConfig);
      const snapshot = enrichSnapshot({
        device: this.data.device,
        terminals: this.data.terminals,
        alarmConfig: nextConfig
      });
      this.setData({
        ...snapshot,
        saving: false,
        message: "设置成功，等待 STM32 网关执行"
      });
      wx.showToast({
        title: "设置成功",
        icon: "success",
        duration: 1200
      });
      this.refreshFromCloud();
    } catch (error) {
      this.setData({
        saving: false,
        message: error.message || "设置失败，请检查 OneNET 配置"
      });
      wx.showToast({
        title: "设置失败",
        icon: "none",
        duration: 1600
      });
    }
  }
});

const productId = "请填写OneNET产品ID";
const deviceName = "Test222";

const properties = {
  temperature1: "temperature_1",
  humidity1: "humidity_1",
  alarm1: "alarm_1",
  temperature2: "temperature_2",
  humidity2: "humidity_2",
  alarm2: "alarm_2",
  tempLimit: "temp_limit",
  humiLimit: "humi_limit",
  alarmEnable: "alarm_enable"
};

const config = {
  productId,
  deviceName,
  authorization: "请填写OneNET token/authorization",
  pollIntervalMs: 5000,
  requestTimeoutMs: 8000,
  propertyList: Object.keys(properties).map((key) => properties[key]),
  properties,
  urls: {
    queryProperty:
      "https://iot-api.heclouds.com/thingmodel/query-device-property" +
      `?product_id=${encodeURIComponent(productId)}` +
      `&device_name=${encodeURIComponent(deviceName)}`,
    setProperty: "https://iot-api.heclouds.com/thingmodel/set-device-property"
  }
};

module.exports = {
  config
};

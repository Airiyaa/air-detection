function normalizeValue(value) {
  if (value === "true") return true;
  if (value === "false") return false;

  const numberValue = Number(value);
  if (value !== "" && !Number.isNaN(numberValue)) {
    return numberValue;
  }

  return value;
}

function parseSerialLine(line) {
  return String(line || "")
    .trim()
    .split(",")
    .map((part) => part.trim())
    .filter(Boolean)
    .reduce((result, part) => {
      const index = part.indexOf("=");
      if (index <= 0) return result;

      const key = part.slice(0, index).trim();
      const value = part.slice(index + 1).trim();
      result[key] = normalizeValue(value);
      return result;
    }, {});
}

function pickDefined(value, fallback) {
  return value === undefined ? fallback : value;
}

function serialDataToNode(line, fallbackNode) {
  const data = parseSerialLine(line);
  const now = new Date();

  return {
    id: data.ID || fallbackNode.id,
    temp: pickDefined(data.T, fallbackNode.temp),
    hum: pickDefined(data.H, fallbackNode.hum),
    light: pickDefined(data.L, fallbackNode.light),
    mode: data.MODE || fallbackNode.mode,
    led: pickDefined(data.LED, fallbackNode.led),
    alarm: pickDefined(data.Alarm, fallbackNode.alarm),
    online: true,
    time: `${now.getHours().toString().padStart(2, "0")}:${now
      .getMinutes()
      .toString()
      .padStart(2, "0")}:${now.getSeconds().toString().padStart(2, "0")}`
  };
}

module.exports = {
  parseSerialLine,
  serialDataToNode
};

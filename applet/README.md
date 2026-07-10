# 空气检测微信小程序

这个目录里的小程序用于配合 CC2530/STM32 空气检测实验，先完成手机端数据显示和控制界面。

## 打开方式

1. 用微信开发者工具导入 `C:\Users\hz\Desktop\applet`。
2. AppID 可以先用测试号或游客模式。
3. 当前 `project.config.json` 已关闭 URL 合法域名校验，真机或正式发布时需要到微信后台配置 OneNET 域名。

## 已实现

- 空气检测面板：温度、湿度、光照、节点编号、在线状态、更新时间。
- 串口行模拟解析：支持 `ID=0001,T=28,H=42,L=520,MODE=RUN`。
- OneNET 轮询框架：每 5 秒读取一次物模型属性。
- 远程控制框架：下发 `LED` 和 `Alarm` 布尔属性。

## 配置 OneNET

修改 `miniprogram/utils/config.js`：

```js
const productId = "你的产品ID";
const deviceName = "你的设备名称";
authorization: "你的OneNET token/authorization";
```

默认接口按 OneNET 物模型 HTTP 接口组织：

```text
GET  https://iot-api.heclouds.com/thingmodel/query-device-property
POST https://iot-api.heclouds.com/thingmodel/set-device-property
```

如果你的平台页面给出的 URL 不同，只需要改 `config.urls.getLatest` 和 `config.urls.setProperty`。

## 推荐硬件数据格式

后续 CC2530、ZigBee 协调器或 STM32 网关建议统一输出一行一条：

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
```

小程序当前已经提供同格式的模拟解析入口，便于在硬件链路没完全接通前先验证页面和字段。

## 当前未完成的硬件验证

这次只完成小程序端工程，没有改 CC2530 或 STM32 代码，也没有做实物联网验证。完整实验还需要确认：

- CC2530 能稳定采集 DHT11 温湿度和光敏 ADC。
- STM32 网关纳入链路，负责转发或上传数据。
- OneNET 能收到真实设备属性。
- 小程序能从真实 OneNET 设备读取属性并下发 `LED`、`Alarm` 控制。

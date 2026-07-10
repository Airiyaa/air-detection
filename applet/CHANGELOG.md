# 变更记录

## 2026-07-09

### 变更文件/路径

- `project.config.json`
- `miniprogram/app.js`
- `miniprogram/app.json`
- `miniprogram/app.wxss`
- `miniprogram/sitemap.json`
- `miniprogram/pages/index/index.js`
- `miniprogram/pages/index/index.json`
- `miniprogram/pages/index/index.wxml`
- `miniprogram/pages/index/index.wxss`
- `miniprogram/assets/icons/alarm.svg`
- `miniprogram/assets/icons/bulb.svg`
- `miniprogram/assets/icons/droplet.svg`
- `miniprogram/assets/icons/gateway.svg`
- `miniprogram/assets/icons/sun.svg`
- `miniprogram/assets/icons/thermometer.svg`
- `miniprogram/assets/images/air-lab.svg`
- `miniprogram/utils/api.js`
- `miniprogram/utils/config.js`
- `miniprogram/utils/parser.js`
- `README.md`
- `CHANGELOG.md`

### 改了什么

- 新建微信小程序工程骨架，可直接用微信开发者工具导入 `C:\Users\hz\Desktop\applet`。
- 新增空气检测面板，显示 `ID/T/H/L/MODE/online/time` 等字段。
- 新增串口行解析逻辑，支持 `ID=0001,T=28,H=42,L=520,MODE=RUN` 这种一行一条的数据格式。
- 新增 OneNET HTTP 访问封装，预留物模型属性查询和属性下发接口。
- 新增 LED、Alarm 两个远程控制开关。
- 新增 README，说明打开方式、OneNET 配置、推荐硬件数据格式和未完成的硬件验证项。
- 将串口解析工具中的默认值处理改为普通函数判断，避免旧版微信开发者工具不支持较新的 `??` 语法。
- 重做首页视觉层级，从基础卡片面板改成“实验台仪表盘”：顶部设备铭牌、在线状态胶囊、温度主读数、湿度/光照仪表条、CC2530 到 STM32 的链路信息和更紧凑的控制区。
- 新增温度、湿度、光照百分比派生逻辑，使页面仪表条能随 OneNET 或串口模拟数据变化。
- 按 WeUI/微信原生视觉方向再次重构首页：浅灰页面背景、白色内容卡片、微信绿主按钮、cell 风格控制项和更弱化的调试区。
- 将全局页面背景统一为 `#F6F7F9`，内容区域使用白色卡片增强层次。
- 新增本地 SVG 图标资产：温度计、水滴、太阳、灯泡、警报器和网关芯片，避免页面只有文字导致视觉干涩。
- 移除页面底部红色错误框，OneNET 请求失败和属性下发失败改为 `wx.showToast` 提示，不再破坏页面整体美观。
- 参考 shadcn/ui 的组件语言重构首页：新增顶部 segmented tabs、深色主视觉卡片、状态 badge、系统链路 card、progress 指标和独立控制 cards。
- 新增 `air-lab.svg` 本地主视觉背景图，放在首页 hero 区域，提升页面的产品感和层次。
- 新增 `onSourceModeTap()`，让“演示数据 / OneNET”分段控件能真实切换数据源。
- 修复 `miniprogram/assets/icons/droplet.svg` 的 `xmlns` 写法，保持 SVG 命名空间和 `viewBox` 正确，避免小程序无法渲染图标。
- 使用 `C:\Users\hz\Desktop\applet\图标` 目录下的新 SVG 替换 `alarm.svg`、`bulb.svg`、`droplet.svg`、`sun.svg`、`thermometer.svg`；源目录没有 `gateway.svg`，所以网关图标保持原样。
- 重绘 `air-lab.svg` 主视觉背景，将装饰集中到右侧并给左侧文字留出浅色区域，解决标题和读数压在深色插画上导致看不清的问题。
- 调整首页 hero 样式：标题改为深色文本，温度读数放入白色信息卡，节点/模式信息放入独立深色胶囊，提高对比度和可读性。
- 新增首页 Canvas 2D 云朵粒子层，使用 `canvas.requestAnimationFrame` 和帧间隔 `delta` 推进云朵位置，使云朵移动速度随页面帧率动态适配。
- 细化 UI 状态和排版：顶部 Tab 固定等高、未选中文字加深、选中态增加轻微下沉阴影；主标题弱化为次级文本；温度数字放大；状态 badge 区分等待、在线和告警；右侧节点信息改为左对齐。
- 细化数据与控制模块：湿度/光照单位字号缩小，进度条圆角统一；数据链路三块标签均等宽，OneNET 连接成功时显示绿色“已连接”；控制卡副标题改为“设备开启/设备关闭”，LED 开启色改为黄色，报警器保持红色。
- 将 `air-lab.svg` 改为整张深色天气色卡，不再只在右侧显示深色区域；Canvas 流云层覆盖整个顶部主卡。
- 为标题区和温度读数增加半透明玻璃信息卡，保证流云铺满顶部色卡时文字仍清晰可读。
- 调整云朵粒子尺寸和透明度，让流云效果更明显但不遮挡核心读数。
- 丰富 Canvas 云朵形态：按积云、层云、云丝三类绘制，混合不同大小、透明度、拉伸比例和移动速度，让云层不再是单一圆团。
- 将顶部流云从 Canvas 粒子改为双层 CSS 视差云动画：远景云慢速、近景云快速，使用 `translate3d` 匀速漂移和轻微缩放呼吸，减少算法云不自然的问题。
- 新增温度联动色调：高温切换暖青色调并用橙色高亮温度卡，低温切换更冷的深色调；离线等待状态降低云层透明度。
- 统一顶部模块圆角和软阴影，强化温度主卡片悬浮感；模式 RUN 使用绿色状态文本，非 RUN 使用黄色提示文本。
- 降低双层云透明度并将云团位置后移到右侧/下方；标题、温度和节点信息改为高不透明白色信息卡，新增左侧可读性遮罩，修复顶部文字看不清的问题。
- 提高云层可见度并增加两条轻薄云带，同时降低 `air-lab.svg` 右侧加号装饰透明度，让流云比固定背景装饰更容易被看到。
- 简化 `air-lab.svg` 顶部色卡，移除固定加号、圆形和波线装饰，只保留渐变和很弱的底部雾面；略微提高 CSS 云层透明度，让流云成为主要视觉层。
- 将顶部主视觉从青绿色渐变改为更接近天气 App 的蓝天渐变，并提高云朵亮度、体积和云带透明度，使云层更接近参考图中的白色云海效果。

### 为什么改

- 用户需要完成“STM32 + OneNET + 微信小程序实战”中的小程序部分。
- `air_demo学习文档.md` 建议小程序先做空气检测面板，并围绕温湿度、光照、节点、在线状态和控制字段组织界面。
- `后续开发规范.md` 要求后续改动保留变更记录，并且不要把硬件未验证的部分标成已完成。

### 如何验证

- 已检查小程序工程文件齐全：`project.config.json`、`app.json`、页面 WXML/WXSS/JS、工具模块均已创建。
- 已通过代码结构检查确认页面入口为 `pages/index/index`。
- 已对 JSON 文件做 UTF-8 解析检查，并对小程序 JS 文件做 `node --check` 语法检查。
- 已检查本地图标文件已加入 `miniprogram/assets/icons/`，页面通过 `image` 组件引用。
- 已检查本地背景图已加入 `miniprogram/assets/images/`，页面通过 `image` 组件引用。
- 已验证替换后的所有 `miniprogram/assets/icons/*.svg` 均可按 XML 解析。
- 已验证替换后的 `miniprogram/assets/images/air-lab.svg` 可按 XML 解析。
- 已通过 JS 语法检查；CSS 视差云动画仍需在微信开发者工具或真机中做视觉流畅度验证。
- 尚未在微信开发者工具中编译运行。
- 尚未接入真实 OneNET 产品 ID、设备名和 authorization。

### 预期硬件现象

- CC2530 端应持续采集 DHT11 温湿度和光敏 ADC 数据。
- STM32 网关应纳入完整实验链路，负责接收 CC2530/ZigBee 数据并转发到后续网络/云平台链路。
- 小程序切换 OneNET 模式后，应周期显示真实温度、湿度、光照和节点状态。
- 小程序切换 LED 或 Alarm 后，云平台应向设备下发对应布尔属性，硬件侧 LED 或蜂鸣器/报警器状态应变化。

### 预期串口输出

推荐 CC2530、ZigBee 协调器或 STM32 网关输出如下格式，便于小程序或上位机解析：

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
ID=0002,T=29,H=40,L=488,MODE=RUN
```

### 当前状态

- 小程序端：已完成基础工程和页面逻辑。
- 硬件端：未修改、未下载验证。
- STM32 集成：文档和 README 已明确纳入完整链路，但本次尚未实物验证。
- OneNET 联调：需要填写真实配置后再验证。

## 2026-07-09 追加：透明 PNG 流云层

### 变更文件/路径

- `miniprogram/pages/index/index.wxml`
- `miniprogram/pages/index/index.wxss`
- `miniprogram/assets/images/cloud-far.png`
- `miniprogram/assets/images/cloud-bank.png`
- `miniprogram/assets/images/cloud-near.png`
- `CHANGELOG.md`

### 改了什么

- 从 `C:\Users\hz\Desktop\cloud` 下的 JPG 云素材中本地抠出透明 PNG 云层，生成远景薄云、云带和近景亮云三张资源。
- 将顶部主卡片里的旧 CSS 几何云朵替换为真实透明 PNG 图片云层。
- 新增三层 linear 匀速视差动画：远景慢速、云带中速、近景更快，并保留轻微大小呼吸效果。
- 云层绝对定位使用 `top/right/bottom/left` 写法，提升微信小程序 WXSS 兼容性。
- 云层继续放在内容卡片下方，避免遮挡温度、节点状态和控制信息。

### 为什么改

- 用户桌面素材不是纯云，需要先抠图去掉天空/杂景背景，才能做出更接近天气 App 的半透明流云。
- 旧的圆形 CSS 云朵观感偏假，无法表现云边缘虚化、明暗层次和自然形状。

### 如何验证

- 已确认 `cloud-far.png`、`cloud-bank.png`、`cloud-near.png` 均为 RGBA PNG，且 alpha 通道非空。
- 已确认页面通过 `/assets/images/*.png` 引用新增云层资源。
- 仍需在微信开发者工具或真机中观察动画流畅度、层级遮挡和暗光可读性。

### 预期硬件现象

- 本次仅修改小程序视觉资源和 WXSS/WXML，不改变 CC2530、STM32、OneNET 数据链路和硬件控制逻辑。
- 预期硬件现象仍为 STM32 网关接收并转发采集数据，小程序读取 OneNET 后展示温湿度、光照、LED 和报警器状态。

### 预期串口输出

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
ID=0002,T=29,H=40,L=488,MODE=RUN
```

### 当前状态

- 小程序视觉层：已替换为透明 PNG 三层流云。
- 硬件端：本次未修改、未实物验证。
- STM32/OneNET 联调：仍需填入真实配置并结合硬件验证。

## 2026-07-09 追加：双终端 OneNET 改进方案文档

### 变更文件/路径

- `小程序双终端OneNET改进方案.md`
- `CHANGELOG.md`

### 改了什么

- 新增微信小程序双终端 OneNET 远程监测与控制改进方案文档。
- 明确小程序定位为 OneNET 云端数据显示与控制指令下发端，不直接与 CC2530 或 STM32 通信。
- 固化设备 `Test222` 以及 9 个物模型字段：`temperature_1`、`humidity_1`、`alarm_1`、`temperature_2`、`humidity_2`、`alarm_2`、`temp_limit`、`humi_limit`、`alarm_enable`。
- 将后续改造拆分为配置与 API、页面逻辑、页面结构、视觉样式、验证与记录五个阶段。

### 为什么改

- 用户要求将需求整理成 Markdown，并按该 Markdown 进行后续小程序改进。
- 当前小程序仍偏单节点展示，需要明确后续双终端与报警控制的目标结构。

### 如何验证

- 已确认 Markdown 文档已创建在项目根目录。
- 本次仅新增文档和变更记录，未修改小程序运行代码。

### 预期硬件现象

- 本次不涉及硬件行为变化。
- 后续按文档改造并完成 OneNET/STM32 联调后，预期可显示终端1、终端2数据并远程设置报警参数。

### 预期串口输出

本次无新增串口输出要求。后续联调时建议 STM32 网关输出接收到的阈值和报警开关配置。

### 当前状态

- 文档层：已完成双终端 OneNET 改进方案。
- 小程序代码：本次未修改。
- 硬件端：本次未修改、未实物验证。

## 2026-07-10：按双终端 OneNET 方案开始改造小程序

### 变更文件/路径

- `miniprogram/utils/config.js`
- `miniprogram/utils/api.js`
- `miniprogram/pages/index/index.js`
- `miniprogram/pages/index/index.wxml`
- `miniprogram/pages/index/index.wxss`
- `CHANGELOG.md`

### 改了什么

- 将 OneNET 配置从旧的单节点字段改为设备 `Test222` 的双终端物模型字段。
- 新增并固定 9 个物模型标识符：`temperature_1`、`humidity_1`、`alarm_1`、`temperature_2`、`humidity_2`、`alarm_2`、`temp_limit`、`humi_limit`、`alarm_enable`。
- 重写 `api.js`，提供 `getDeviceSnapshot()` 和 `setAlarmConfig()` 两个核心方法，分别用于读取云端快照和下发报警参数。
- 重写 `index.js`，支持双终端数据结构、定时刷新、手动刷新、报警状态判断、报警阈值输入校验、报警总开关预览和设置下发。
- 重写首页 WXML，页面结构调整为顶部设备状态区、终端1数据卡片、终端2数据卡片、报警参数设置区和操作提示区。
- 重写首页 WXSS，将页面从单节点天气面板改为双终端远程监测控制台，并保留轻量云背景作为顶部设备状态区视觉氛围。
- 移除旧页面中的光照、LED 控制、串口模拟输入和单节点数据链路展示，避免与当前 `Test222` 双终端需求冲突。

### 为什么改

- 用户要求开始按 `小程序双终端OneNET改进方案.md` 进行后续改进。
- 小程序当前定位需要从单节点演示页面升级为 OneNET 设备 `Test222` 的远程监测与报警控制端。
- 当前需求明确小程序只负责 OneNET 云端数据显示和控制指令下发，不直接与 CC2530 或 STM32 通信。

### 如何验证

- 已执行 `node --check miniprogram/pages/index/index.js`，语法检查通过。
- 已执行 `node --check miniprogram/utils/api.js`，语法检查通过。
- 已执行 `node --check miniprogram/utils/config.js`，语法检查通过。
- 已验证 `app.json`、`pages/index/index.json`、`sitemap.json` 可正常 JSON 解析。
- 已验证关键字段绑定存在：`temperature_1`、`humidity_2`、`alarm_enable`、`getDeviceSnapshot`、`setAlarmConfig`、`onSaveAlarmConfig` 等。
- 尚未在微信开发者工具中编译运行。
- 尚未填入真实 OneNET 产品 ID 和 authorization。

### 预期硬件现象

- 本次仅修改小程序云端读取、设置下发和页面展示逻辑，不直接修改 CC2530 或 STM32 程序。
- 完成真实 OneNET 配置后，小程序应能显示终端1、终端2的温湿度与报警状态。
- 用户修改 `temp_limit`、`humi_limit` 或 `alarm_enable` 后，小程序应向 OneNET 下发设置命令，由 STM32 网关接收并执行。
- 若任一终端超过阈值且报警总开关开启，小程序对应终端卡片应显示“报警”；正常时显示“正常”。

### 预期串口输出

本次小程序端不直接读取串口。后续 STM32 网关联调时，建议输出类似以下日志，便于确认云端设置已下发到硬件侧：

```text
ONENET SET temp_limit=35,humi_limit=80,alarm_enable=1
NODE1 temperature=28,humidity=42,alarm=0
NODE2 temperature=31,humidity=68,alarm=0
```

### 当前状态

- 小程序端：已完成双终端 OneNET 页面、数据结构和 API 封装第一版。
- OneNET 配置：仍需填写真实产品 ID 与 authorization。
- 硬件端：本次未修改、未下载验证。
- STM32 集成：本次仅保留联调预期，尚未实物验证。

## 2026-07-09 追加：调整云层顺序与遮挡

### 变更文件/路径

- `miniprogram/pages/index/index.wxss`
- `CHANGELOG.md`

### 改了什么

- 根据界面预览反馈，取消厚云层置顶方案，避免顶部标题区被厚云压住。
- 将云层重新调整为：顶部淡远景细云、中下部云带、底部厚云。
- 降低顶部远景云透明度，并下压厚云和云海，给居中的温度数字留出更干净的蓝天空间。

### 为什么改

- 厚云放在顶部后，标题和状态胶囊附近显得拥挤，温度区域中部也被云带横向切开，整体不够协调。
- 天气 App 风格需要核心读数区域更干净，云层更多承担氛围和纵深，而不是抢视觉中心。

### 如何验证

- 已确认 WXSS 云层位置规则更新完成。
- 仍需在微信开发者工具或真机中观察顶部标题、温度数字和底部信息卡是否被云层遮挡。

### 预期硬件现象

- 本次仅调整小程序云层样式，不改变 CC2530、STM32、OneNET 数据链路和硬件控制逻辑。

### 预期串口输出

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
```

### 当前状态

- 小程序视觉层：云层已改为顶部轻薄、底部厚重的顺序。
- 硬件端：本次未修改、未实物验证。
- STM32/OneNET 联调：仍需填入真实配置并结合硬件验证。

## 2026-07-09 追加：使用最新 cloud.png 并上移厚云层

### 变更文件/路径

- `miniprogram/pages/index/index.wxss`
- `miniprogram/assets/images/cloud-far.png`
- `miniprogram/assets/images/cloud-bank.png`
- `miniprogram/assets/images/cloud-near.png`
- `CHANGELOG.md`

### 改了什么

- 使用 `C:\Users\hz\Desktop\cloud\cloud.png` 作为最新云素材源。
- 从素材中直接裁取 `cloud-far`、`cloud-bank`、`cloud-near` 三段，并保留真实 alpha 透明通道，替换小程序内现有三层云资源。
- 按用户要求将 `cloud-near.png` 代表的厚云层从底部移动到顶部显示。
- 调整三层云的 WXSS 尺寸和位置：顶部厚云、中部细云、底部云海，增强上方云层压进来的沉浸感。

### 为什么改

- 最新 `cloud.png` 已经按云层类型整理好，且透明通道有效，比之前灰底拼版和 JPG 抠图更适合小程序天气背景。
- 用户希望把底部厚云放到最上面，形成更明显的顶部云层视觉。

### 如何验证

- 已确认 `cloud-far.png`、`cloud-bank.png`、`cloud-near.png` 均为 RGBA PNG，且 alpha 通道有效。
- 已确认临时预览图已清理，`miniprogram/assets/images/` 只保留页面需要的背景和三张云层图。
- 仍需在微信开发者工具或真机中观察顶部厚云是否遮挡温度、状态标签和标题。

### 预期硬件现象

- 本次仅替换小程序视觉素材和云层位置，不改变 CC2530、STM32、OneNET 数据链路和硬件控制逻辑。

### 预期串口输出

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
```

### 当前状态

- 小程序视觉层：已使用最新 `cloud.png` 重新生成三层云，并将厚云层移动到顶部。
- 硬件端：本次未修改、未实物验证。
- STM32/OneNET 联调：仍需填入真实配置并结合硬件验证。

## 2026-07-09 追加：替换新版云素材

### 变更文件/路径

- `miniprogram/pages/index/index.wxss`
- `miniprogram/assets/images/cloud-far.png`
- `miniprogram/assets/images/cloud-bank.png`
- `miniprogram/assets/images/cloud-near.png`
- `CHANGELOG.md`

### 改了什么

- 使用 `C:\Users\hz\Desktop\cloud\Generated Image July 09, 2026 - 4_51PM (1).png` 作为新版云素材源。
- 从该素材拼版中分别裁取并抠出远景细丝云、中景云带和底部厚云，替换小程序现有三张透明 PNG 云层。
- 去除了源图右侧蓝色示例块、灰色背景和右下角角标，仅保留云体。
- 根据新版云层比例调整 WXSS 尺寸和位置：远景云位于上部，中景云带位于中下部，近景厚云压在主卡底部。

### 为什么改

- 新版素材的云形更自然，层次更完整，适合天气 App 式沉浸背景。
- 相比上一版从普通照片中抠出的云，新素材更接近 UI 背景云带，边缘和体积感更稳定。

### 如何验证

- 已确认 `cloud-far.png`、`cloud-bank.png`、`cloud-near.png` 均为 RGBA PNG，且 alpha 通道有效。
- 已确认小程序仍通过原路径 `/assets/images/cloud-*.png` 引用云层，无需调整 WXML。
- 仍需在微信开发者工具或真机中观察新版云层的明显程度、循环动画衔接和文字可读性。

### 预期硬件现象

- 本次仅替换小程序视觉素材和云层位置，不改变 CC2530、STM32、OneNET 数据链路和硬件控制逻辑。

### 预期串口输出

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
```

### 当前状态

- 小程序视觉层：已替换为新版三层透明云素材。
- 硬件端：本次未修改、未实物验证。
- STM32/OneNET 联调：仍需填入真实配置并结合硬件验证。

## 2026-07-09 追加：天气 App 化沉浸布局

### 变更文件/路径

- `miniprogram/pages/index/index.js`
- `miniprogram/pages/index/index.wxml`
- `miniprogram/pages/index/index.wxss`
- `CHANGELOG.md`

### 改了什么

- 将顶部主视觉从小型仪表盘卡片改为更接近天气 App 的沉浸式上半屏背景，温度读数居中放大，云层可视面积更大。
- 标题从“空气检测面板”调整为“智能环境管家”，避免在没有 PM2.5、CO2、TVOC 等空气质量传感器时名不副实。
- 将顶部 Tab 文案调整为“演示预览 / 云端实时”，降低普通用户理解成本。
- 为温度、湿度、光照增加状态标签：如“舒适”“偏干”“光线充足”“昏暗”等，把原始数据转成用户可理解的环境评价。
- 光照卡片弱化 `ADC` 技术单位，改为“原始值”并增加“暗/亮”刻度提示。
- 根据温度、湿度和光照派生情景色调：高温偏暖，低温、潮湿或光线暗时偏冷偏深。
- 数据链路模块保留给答辩和技术展示，但改为更紧凑的辅助卡片。
- LED 和报警器开启时，控制卡片和图标分别出现黄色/红色反馈，增强交互的物理感。

### 为什么改

- 用户反馈顶部卡片太小，影响云朵观赏性；同时页面仍偏开发者仪表盘，需要向普通用户视角转换。
- 天气类界面的核心应是情景化背景和核心读数，而不是让节点、模式、原始 ADC 抢走视觉中心。

### 如何验证

- 已通过 `node --check miniprogram/pages/index/index.js` 语法检查。
- 已确认 `app.json`、`pages/index/index.json`、`sitemap.json` 可正常 JSON 解析。
- 已确认 WXML 中新增的状态标签、控制卡状态类和云层引用存在。
- 仍需在微信开发者工具或真机中观察顶部沉浸感、云层明显程度、文字可读性和开关反馈动画。

### 预期硬件现象

- 本次仅修改小程序数据派生展示和视觉布局，不改变 CC2530、STM32、OneNET 数据链路和硬件控制逻辑。
- LED 或报警器开关切换后，云平台下发逻辑保持不变；小程序本地会同步显示对应控制卡状态反馈。

### 预期串口输出

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
```

### 当前状态

- 小程序视觉层：已从仪表盘卡片进一步改为天气 App 化沉浸布局。
- 数据体验：已加入温湿度、光照的人类可读状态评价。
- 硬件端：本次未修改、未实物验证。
- STM32/OneNET 联调：仍需填入真实配置并结合硬件验证。

## 2026-07-09 追加：增强云层与软化卡片

### 变更文件/路径

- `miniprogram/pages/index/index.wxss`
- `miniprogram/assets/images/cloud-far.png`
- `miniprogram/assets/images/cloud-bank.png`
- `miniprogram/assets/images/cloud-near.png`
- `CHANGELOG.md`

### 改了什么

- 裁掉三张透明云 PNG 的多余透明边，让云体在顶部色卡中更早、更明显地出现。
- 提高远景云、云带、近景云的可见度，并调整云层尺寸和位置，让主卡片中下部形成更明显的天气 App 云海效果。
- 将标题、温度、节点信息从纯白硬卡片改为半透明玻璃拟态卡片，降低突兀感并保留文字可读性。
- 将页面背景和普通内容卡片调整为淡蓝灰体系，减弱阴影和硬边框，使湿度、光照、数据链路、控制区更贴合顶部天气视觉。

### 为什么改

- 用户反馈云不明显，且信息卡片过于突兀、影响观感。
- 原云图存在较多透明留白，视觉上会让云层显得很淡、很远。

### 如何验证

- 已确认三张云图仍为 RGBA PNG，alpha 通道有效。
- 已确认小程序 JS 和 JSON 基础结构未受影响。
- 仍需在微信开发者工具或真机中观察云层明显程度、卡片融合度和暗光可读性。

### 预期硬件现象

- 本次仅调整小程序视觉样式和云层素材，不改变 CC2530、STM32、OneNET 数据链路和控制逻辑。

### 预期串口输出

```text
ID=0001,T=28,H=42,L=520,MODE=RUN
```

### 当前状态

- 小程序视觉层：云层更明显，顶部与下方卡片风格已软化统一。
- 硬件端：本次未修改、未实物验证。
- STM32/OneNET 联调：仍需填入真实配置并结合硬件验证。

## 2026-07-10 追加：双终端页面配置与 DevTools 校验

### 变更文件/路径

- `project.config.json`
- `miniprogram/pages/index/index.json`
- `CHANGELOG.md`

### 改了什么

- 恢复 `miniprogram/pages/index/index.json`，页面标题设置为“双终端监测”，避免页面配置缺失影响微信开发者工具编译。
- 将根目录 `project.config.json` 的 `appid` 从 `touristappid` 同步为现有小程序配置中的 `wx44068f33cecdc4ca`，保证从 `C:\Users\hz\Desktop\applet` 打开项目时与 `miniprogram/project.config.json` 使用同一 AppID。
- 使用 UTF-8 方式确认 `app.json` 和页面配置中的中文标题实际内容正常，PowerShell 中看到的乱码属于控制台编码显示问题。

### 为什么改

- 当前项目同时存在根目录配置和 `miniprogram` 内部配置，AppID 不一致会导致微信开发者工具从不同目录打开时行为不同。
- 页面配置在上一次中断时被删除，必须恢复后才能继续编译验证。

### 如何验证

- 已通过 `node --check miniprogram/pages/index/index.js`、`node --check miniprogram/utils/api.js`、`node --check miniprogram/utils/config.js` 语法检查。
- 已确认 `miniprogram/app.json`、`miniprogram/pages/index/index.json`、`miniprogram/sitemap.json`、`project.config.json`、`miniprogram/project.config.json`、`miniprogram/project.private.config.json` 均可正常 JSON 解析。
- 已确认 WXML 中 `/assets/images/cloud-far.png`、`/assets/images/cloud-bank.png`、`/assets/icons/alarm.svg` 等资源路径对应文件存在。
- 已尝试通过微信开发者工具 CLI 打开和预览项目；GUI 进程已启动，但 `open`、`auto`、`preview`、`quit` 命令均超时未返回。
- 已查看微信开发者工具日志，发现主要错误为请求 `servicewechat.com` 失败及 `connect ECONNREFUSED 127.0.0.1:80`，未发现明确的小程序源码编译错误。
- 已确认系统代理指向 `127.0.0.1:7890` 且 `clash-win64` 正在监听，PowerShell 访问 `https://servicewechat.com/wxa-dev-logic/ideoptconf?appid=wx44068f33cecdc4ca` 返回 200；DevTools 自动化通道仍需在工具界面中重新打开或手动处理。

### 预期硬件现象

- 本次仅修改小程序工程配置和页面配置，不改变 CC2530、STM32、OneNET 数据链路和硬件控制逻辑。
- 设备 Test222 接入 OneNET 且物模型数据正常时，小程序首页应显示终端1、终端2温湿度与报警状态；超过阈值时对应终端卡片进入报警样式。

### 预期串口输出

```text
temperature_1=28,humidity_1=42,alarm_1=0
temperature_2=31,humidity_2=68,alarm_2=0
temp_limit=35,humi_limit=80,alarm_enable=1
```

### 当前状态

- 小程序代码侧：JS/JSON 静态校验通过，页面配置已恢复。
- 微信开发者工具：GUI 可启动，但 CLI 自动化命令超时；需要在 DevTools 界面内重新打开项目或处理自动化服务卡住问题。
- 硬件端：本次未修改、未实物验证。
- STM32/OneNET 联调：仍需填入真实 OneNET `productId`、`authorization` 并结合 Test222 设备验证。

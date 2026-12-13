# 《俄区生活》Windows 构建与验证

## 本机试玩

本轮入口为 [RusLife.exe](../Build/Playtest/Windows/RusLife.exe)。复制整份 `Build\Playtest\Windows` 可以保留运行库、游戏内容、Node 服务和模型。第一轮完整打包结果在 `Build\Windows`。两个桌面程序使用同一份个人存档，切换前请退出前一个程序。

源工程为 [RusLife.uproject](../Unreal/RusLife/RusLife.uproject)。使用 UE 5.9、Visual Studio 2022 的 MSVC 14.44 和 Windows SDK 10.0.26100。引擎安装在 `D:\Unreal\UE_5.9`，工具链位于 `D:\BuildTools2022`。独立程序以 Win64 Shipping 配置构建，使用 DirectX 12。无需从编辑器启动游戏。

## 本地服务

客户端启动打包的 Node 可执行文件，以随机端口和每次启动独立的令牌连接本机回环地址。SQLite 存储进度、结算凭据和费用记录。退出再进时以数据库中的位置和最新操作版本为准。老存档会在载入时迁移到版本 2。启动前放入 `import.json` 的流程见[试玩指南](俄区生活试玩指南.md)。

语音和文本使用相同的角色与剧情规则。首选离线路径为 Whisper、Qwen 和 Windows 俄语语音。首次自由问答需要加载模型。Windows 语言包里的 Irina 和 Pavel 分担配音，声调和速度随角色设置。人物会共享声音。声学包络驱动本地口型，ElevenLabs 返回时间对齐时用俄语字母估算嘴型。只有用户主动选择 cloud 且配置了密钥后才使用云端。未配置俄语语言包时保留字幕。

在项目目录使用 PowerShell 配置可选服务。

```powershell
& .\Build\Playtest\Windows\RusLife\Service\server\credentials.ps1
```

本地设置目录为 `%LOCALAPPDATA%\RusLife`。凭据文件受 Windows 用户 DPAPI 保护，不随安装目录拷贝。费用根据每次调用前的估算控制，实际价格由服务商决定。切回 local 后重启即可停止云端对话。录音、存档及模型响应均可能包含个人信息，请勿随试玩包转发自己的数据目录。

## 构建顺序

在工作区执行以下命令。已经装配并保存的角色和材质可以复用，常规构建只需第一组。

```powershell
npm ci
npm test
npm run build
& .\tools\Build-Unreal.ps1 -Mode Shipping
& .\tools\Build-Unreal.ps1 -Mode Shipping -Playtest
```

完整构建会先编译编辑器，再使用 RunUAT 完成资源烘焙、IoStore 打包和归档。编辑器正在使用项目 DLL 时，请先保存工作并退出编辑器。Playtest 选项将现有归档的 Engine、Content 和运行库与更新的游戏二进制文件组合，并重新打包服务和模型。更改材质、蓝图、插件或引擎配置后，需要重新执行完整构建。

如需从本机 MetaHuman Creator Core Data 生成缺少的角色，在全量打包前执行以下步骤。重新绑定或请求纹理可能使用当前登录 Epic 账号的云端资源。

```powershell
& .\tools\Build-Unreal.ps1 -Mode Editor
& .\tools\Assemble-Cast.ps1 -Mode all
& .\tools\Build-Assets.ps1
```

每个角色单独启动编辑器进程，避免前一角色的临时面部骨架污染下一次装配。原始角色保留在 `Content/CastSource`，进入包的是 `Content/MetaHumans` 内的装配结果。`Body-Motion.py` 绑定待机、行走和跑步动画。`Street-Surfaces.py` 与 `Fabric.py` 生成地面、树叶和骨骼服装材质。当前模型权重、推理运行库和许可文本从 `.local/models` 复制。工作区以外的新机器需要自行准备相同依赖或复制完整的试玩包。

## 验证

实机测试工具设置独立的 `GAME_DATA_DIR`，在 `.local/qa/UE-日期-时间` 输出数据。每次测试单独运行，以免多个渲染进程影响性能。自动路线不会使用真实麦克风，也不会发起付费请求。

```powershell
& .\tools\Test-Unreal.ps1 -Playtest -Seconds 48
& .\tools\Test-Unreal.ps1 -Playtest -Story -Seconds 320
& .\tools\Test-Unreal.ps1 -Playtest -Seconds 1800
& .\Build\Playtest\Windows\RusLife\Service\node.exe tests/offline.mjs Build/Playtest/Windows/RusLife/Service
& .\Build\Playtest\Windows\RusLife\Service\node.exe tests/spoken-roundtrip.mjs
```

- 短测以 1920 × 1080 渲染街道、拱门、店内、列娜近景、咖啡馆和住宅入口。抓图会令单帧变慢。
- Story 使用角色移动组件和位置交互提示，从地铁步行出发。对话通过游戏同一条 WebSocket 通道发送。结算预期为 1850 − 69 − 90 + 240 + 400 = 2331 卢布。最后一行写入 `route.txt`。
- 30 分钟测试关闭截图，循环切换六段镜头，三位 NPC 轮流问候并接收一句追问。它度量游戏渲染及本机语音缓存，不代表云端延迟。对测试目录运行 `tools/Report-Unreal.ps1 -Directory <目录>` 可生成统计文件。
- `cast.csv` 记录实际加载的身体、脸和动画，`frametimes.csv` 记录约一秒的帧率窗口及最慢一帧，`resources.csv` 记录工作集、独立显存和共享显存，`speech.csv` 记录从请求到游戏创建播放组件。该时间不含系统缓冲和扬声器输出。
- 离线模型验证使用自带俄语音频及本机合成的试音片段。另需真人验证录音设备、识别不同口音的效果、提示适配和对话时机。
- `spoken-roundtrip.mjs` 使用临时服务、真实 WebSocket 和五句合成俄语输入，记录识别文本、俄语回复与首包时间。要复现[实机验证](实机验证.md)中的并发测试，在另一个终端先运行 `& .\tools\Test-Unreal.ps1 -Playtest -Seconds 95`，约 10 秒后再运行此脚本。这项测试单独进行，不与 30 分钟性能测试混用。

## 当前边界

本次覆盖首个开放街区和跨日故事。道路、建筑、店内道具与车辆使用程序化几何，远景和路人复用资产。电车乘车交互按站点结算，汽车属于环境交通。坐下使用座椅视角。路人有角色身份和短对话记忆，主要人物有长期关系和事件记录。完整日程、每名路人的独立外貌、电影级面部表演、自然语言理解准确度、全城六区和创业经营的 3D 版本仍需继续制作。

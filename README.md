# 俄区生活 · Светлоград

这是一个 Windows 单人 3D 试玩工程。玩家从地铁口走到八号楼，在杂货店用俄语取钥匙、买东西、和店主约好搬货。第二天再来，店主会记得昨天的约定。

## 试玩

本机可直接打开 [RusLife.exe](Build/Playtest/Windows/RusLife.exe)。复制试玩版时请带上整个 `Build/Playtest/Windows` 目录。发布包和本机模型单独存放，克隆仓库后需自行构建。

- 走近人物按 **E**。按住 **V** 说俄语，或按 **Enter** 打字。按 **H** 查看可用提示。
- [试玩指南](docs/俄区生活试玩指南.md) 介绍第一晚的路线、存档位置、麦克风与可选语音服务。
- [实机验证](docs/实机验证.md) 收录实机截图、双日剧情路线、语音样本和性能测量条件。

## 开发

[Unreal 工程](Unreal/RusLife/RusLife.uproject) 负责场景、人物、输入和声音。`server/` 和 `src/` 实现本机服务、俄语对话、游戏规则与 SQLite 存档。使用 Node.js 24，在仓库根目录运行以下命令。

```powershell
npm ci
npm run build
npm test
```

`npm run build` 只做 TypeScript 类型检查。生成游戏、更新已有试玩包或复现实机测试，请看 [Windows 构建与验证](docs/Windows构建.md)。接手任务或准备新计划书时先读 [agent.md](agent.md)。

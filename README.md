# GTAinRussian · 新西伯利亚科学城

本项目是以 Академгородок 为场景的 Windows 单人步行与驾驶试玩。工程目前只有 `L_Akadem` 一张地图。从林间别墅下楼，到车库驾驶黑色 G 63，沿海洋大街前往大学、科技园和商业区。

**[启动本机试玩](Build/AkademLocal/Windows/RusLife.exe)** · [操作指南](docs/科学城试玩指南.md) · [地标图](docs/科学城地标.jpg) · [首圈路线](docs/科学城首圈.png)

- 在车门旁按 F 上下车，按 E 开关车库门和院门，按 I 点火。M 打开地图，1 至 7 选目的地，8 或 9 选首圈或长圈，0 取消。按 M 返回驾驶，跟随转弯提示开回别墅。
- 车辆停稳后按 F5 保存。个人存档使用 `Akadem_v1_A` 和 `Akadem_v1_B` 双槽。
- [Unreal 项目](Unreal/RusLife/RusLife.uproject) 使用 UE 5.9、C++ 和 Chaos Vehicles。用 `tools/Build-Unreal.ps1 -Mode Shipping` 构建，运行 `tools/Test-Akadem.ps1 -Test Smoke -Launcher` 可检查启动与存读档。
- 构建和运行都需要本机的 `Hero_v05.akhead`。源照片、私人模型、含人物的验证截图和试玩包只保留在本机。克隆仓库不会包含这些文件。

早期《俄区生活》的技术和验证文档已经删除,因为同学们对游戏本身的兴趣比学习俄语更大。

![alt text](docs/实机数据/我与别墅.png)
![alt text](docs/实机数据/我与学校.png)
![alt text](docs/实机数据/与科技园和商场.png)

# 苍弧 · 潮汐台 / Azure Arc

**Unreal Engine 5.9 · C++ · Blender · Python｜AI 协作开发的单人动作游戏原型**

![三段连斩与命中反馈](Shots/Cut.png)

[实机演示（MP4，无声）](Shots/AzureArc.mp4) | [动作优化前后对比（MP4）](Shots/Compare.mp4)

## 项目亮点
- UE C++ 第三人称训练场：镜头运动、三段连招、输入缓冲、攻击取消、闪避/突进冷却、目标锁定、命中与伤害反馈、靶子重生。
- Blender 原创 Sora 角色，17 根骨骼、7 个动作片段；Python 导出二进制网格/骨骼动画，UE 程序化网格运行时加载。
- 相同脚本化按键序列回放，对比动作迭代；验证连击、伤害、血量与冷却。原型本机已构建并运行，见 [QA 回放记录](QA.md)。

| 键位 | 功能 |
| --- | --- |
| WASD / 鼠标 / 滚轮 | 移动、转镜头、调整距离 |
| 左键 / J | 三段连招、预输入或长按续招 |
| Shift / 右键 | 方向闪避或后撤，取消攻击 |
| E / Tab | 破浪斩、锁定/解除锁定 |
| R / Esc | 重置、退出 |

## 本地运行
1. Windows 安装 UE 5.9、Visual Studio C++ 游戏开发工作负载、兼容 Windows SDK；需要导出模型时另装 Blender。
2. 双击 AzureArc.uproject，根据提示构建模块，在编辑器按 Alt+P。也可设置 UE_ROOT 环境变量指向 UE 5.9 安装目录后运行 Build.cmd / Play.cmd。
3. Blender 打开 Art/Sora.blend；执行 Art/export.py 重新导出 Content/ArcData/Sora.arc。保持七个动作标记和骨骼名称。
4. 回放验证：在仓库根目录 PowerShell 中运行：

    & "$env:UE_ROOT\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\AzureArc.uproject" -game -ArcTest -NoSplash -NoLiveCoding -NoP4 -d3d11 -windowed -ResX=1440 -ResY=810

## 工程结构
- Source/AzureArc/ArcGame.cpp：Moves 动作参数表、StartMove、Strike、Tick、Animate、DrawFX、HUD。
- Art/：Blender 源文件及 Python 动作/导出。
- Content/ArcData/：角色和字形数据。Content/Arc/M_Ink.uasset：程序化网格材质。
- Shots/：本机演示与对比素材。另见 [角色](Shots/Sora.png)、[闪避](Shots/Evade.png)、[破浪斩](Shots/Surge.png)。

## 范围与素材
这是 AI 辅助的教育/求职作品，不是商业游戏。靶子不会反击，闪避仅做位移/动作取消；未实现敌方攻击判定、多端兼容性或性能基准。
此展示包仅收录已运行的原创 Sora 版本；不含第三方 VRoid 模型及试验材质、引擎/SDK、构建缓存、账号配置或原始日志。字形图集是本机引擎字体的渲染输出，不分发字体源文件。原始工程未修改。未经授权的第三方资产不得加入。

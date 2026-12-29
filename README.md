# 苍弧 · 潮汐台 / AzureArc

**Unreal Engine 5.9 · C++ · Blender · Python｜第三人称动作战斗原型**

![新版海上庭院战斗场景](Shots/Library.png)

[新版实机演示（无声 MP4）](Shots/Library.mp4) · [同场景动作对比](Shots/LibraryCompare.mp4) · [庭院演示](Shots/Shrine.mp4) · [验证记录](QA.md)

## 最新版（2026-12-29）
- 从单靶训练扩展为三敌海上庭院战斗：敌人巡逻、近远程攻击、范围预警、受击、生命/能量、击倒与复活。
- 三种武器（太刀、重剑、长枪）及三连招；闪避、格挡反击、突进、追星突刺、星潮技能；输入缓冲、冷却、目标锁定与命中反馈。
- 原创 Sora 与 VRoid 示例角色 Shino 可切换；分别使用程序化网格及蒙皮数据。Quaternius CC0 动画重定向，结合工程内动作、脚部定位、武器方向和特效。
- 新版 Blender 导出日志记录 Sora 17 骨骼 / 7561 顶点，Shino 159 骨骼 / 22837 顶点 / 31211 三角形；既有本机 UE 构建与脚本回放完成，详见 QA.md。60 帧/秒是视频播放规格，不是性能实测。

| 键位 | 功能 |
| --- | --- |
| WASD / 鼠标 / 滚轮 | 移动、旋转镜头、调整距离 |
| Tab | 锁定最近敌人或解锁 |
| 1 / 2 / 3 | 太刀 / 重剑 / 长枪 |
| 左键 / J | 连招（点按或长按） |
| Shift / 右键 | 闪避或后撤 |
| 空格 | 格挡反击 |
| E / F / Q | 破浪斩 / 追星突刺 / 星潮技能 |
| V / R / Esc | 切换角色 / 重置 / 退出 |

## 本地运行
1. Windows 安装 UE 5.9、Visual Studio C++ 游戏开发工作负载及兼容的 Windows SDK。
2. 双击 AzureArc.uproject，并按提示构建模块；打开编辑器后 Alt+P。也可设置 UE_ROOT 指向 UE 5.9 后运行 Build.cmd / Play.cmd。
3. 已提供运行时模型数据及材质；不需要重新生成即可尝试运行。若编辑角色动作，使用 Blender 5.3.1 打开 Art/Sora.blend 或 Art/Shino.blend。设置 BLENDER_EXE 指向 Blender 可执行程序后运行 UpdateModel.cmd / UpdateShino.cmd。
4. 如需重建动作片段，在 Dev/MotionTools 执行 npm ci 与 node unpack.cjs；如需重建 Shino 纹理图集，在工程根目录创建 Dev 后使用 Python（NumPy、Pillow）运行 Art/maps.py，再由 Blender 执行动作生成脚本。重生成脚本可能覆盖相应 .blend，请先备份。详见 [使用说明](使用说明.md)。

## 工程结构
- Source/AzureArc/ArcGame.cpp / Shrine.inl：战斗状态、输入、判定、特效、HUD、庭院程序化场景。
- Source/AzureArc/ShinoSkin.cpp：角色蒙皮运行时加载。
- Art/：Blender 源文件、动作重定向、导出脚本、动作许可与角色来源。
- Content/ArcData/：运行时角色与字形数据；Content/Arc/：材质及角色图集。
- Shots/：新版和历史演示素材。
- Dev/MotionTools/：仅保留可复现的动作转换脚本及依赖清单；不包含下载的依赖或开发日志。

## 素材与范围
- [Shino（pixiv / VRoid）](https://vroid.pixiv.help/hc/ja/articles/360013482714) 官方示例明确采用 CC0；[模型来源](Art/Models/模型来源.md)。
- [Quaternius Universal Animation Library](https://quaternius.itch.io/universal-animation-library) 与 [Library 2](https://quaternius.itch.io/universal-animation-library-2) 的标准动作素材为 CC0；[来源及许可清单](Art/Library/来源.md)。Shino 和 Quaternius 素材不声称为项目原创。
- 项目是学习/展示原型，不是商业游戏。尚未重新在干净电脑完整构建，也未做跨设备、长期稳定性和真实性能基准验证。
- 公开整理版不含引擎、SDK、构建缓存、账号配置、私人日志和未确认授权的外部素材；保留原工程。

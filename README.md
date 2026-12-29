# 苍弧 · 潮汐台 / AzureArc

**Unreal Engine 5.9 · C++ · Blender · Python｜第三人称动作战斗原型**

![新版海上庭院战斗场景](Shots/Library.png)

[步法与受击演示 · 10 秒](Shots/Footwork.mp4) · [剑术实机 · 13 秒](Shots/Library.mp4) · [动作适配前后对比 · 半速](Shots/LibraryCompare.mp4) · [验证记录](QA.md)

## 这次更新

按 **Tab** 锁定敌人，用 **A / D** 横移，再按 **S** 后撤。角色会保持面向敌人，按实际移动距离调整步伐。受到攻击时，上半身会做出反应，脚下仍可移动。

两名角色各有 **18 段动作、744 帧**。其中 11 段来自 Quaternius 的 CC0 动作库，包括剑术连招、格挡、突进和受击。其余 7 段为工程内制作的左右横移、后退、长枪三连和闪避。[查看动作与素材来源](Art/Library/来源.md)

## 战斗与操作

庭院里有两名近战敌人和一名远程敌人。金圈接近红圈边缘时按空格格反，或用方向键配合 Shift 闪避。切换太刀、重剑和长枪可改变出招速度和攻击范围。击破敌人回复生命，能量满 100 时可按 Q 释放三波冲击。

| 键位 | 功能 |
| --- | --- |
| WASD / 鼠标 / 滚轮 | 移动、旋转镜头、调整距离 |
| Tab | 锁定最近敌人或解锁 |
| 1 / 2 / 3 | 太刀 / 重剑 / 长枪 |
| 左键 / J | 连招（点按或长按） |
| Shift / 右键 | 闪避或后撤 |
| 空格 | 格挡反击 |
| E / F / Q | 破浪斩 / 追风刃 / 星潮爆发 |
| V / R / Esc | 切换角色 / 重置 / 退出 |

## 在 Windows 上运行
1. Windows 安装 UE 5.9、Visual Studio C++ 游戏开发工作负载及兼容的 Windows SDK。
2. 双击 AzureArc.uproject，并按提示构建模块。进入编辑器后按 Alt+P。场景在开始游戏时生成。也可设置 UE_ROOT 指向 UE 5.9 后运行 Build.cmd 和 Play.cmd。
3. 已提供运行时模型数据及材质；不需要重新生成即可尝试运行。若编辑角色动作，使用 Blender 5.3.1 打开 Art/Sora.blend 或 Art/Shino.blend。设置 BLENDER_EXE 指向 Blender 可执行程序后运行 UpdateModel.cmd / UpdateShino.cmd。
4. 如需重建动作片段，在 Dev/MotionTools 执行 npm ci 与 node unpack.cjs；如需重建 Shino 纹理图集，在工程根目录创建 Dev 后使用 Python（NumPy、Pillow）运行 Art/maps.py，再由 Blender 执行动作生成脚本。重生成脚本可能覆盖相应 .blend，请先备份。详见 [使用说明](使用说明.md)。

## 工程结构
- Source/AzureArc/ArcGame.cpp / Shrine.inl：战斗状态、输入、判定、特效、HUD、庭院程序化场景。
- Source/AzureArc/ShinoSkin.cpp：角色蒙皮运行时加载。
- Art/：Blender 源文件、动作重定向、导出脚本、动作许可与角色来源。
- Content/ArcData/：运行时角色与字形数据；Content/Arc/：材质及角色图集。
- Shots/：新版和历史演示素材。
- Dev/MotionTools/：仅保留可复现的动作转换脚本及依赖清单；不包含下载的依赖或开发日志。

## 素材与测试范围
- [Shino（pixiv / VRoid）](https://vroid.pixiv.help/hc/ja/articles/360013482714) 官方示例明确采用 CC0；[模型来源](Art/Models/模型来源.md)。
- [Quaternius Universal Animation Library](https://quaternius.itch.io/universal-animation-library) 与 [Library 2](https://quaternius.itch.io/universal-animation-library-2) 的标准动作素材为 CC0；[来源及许可清单](Art/Library/来源.md)。Shino 和 Quaternius 素材均保留原作者信息。
- 本项目用于学习和展示。尚未重新在干净电脑完整构建，也未做跨设备、长期稳定性和真实性能基准验证。
- 公开整理版不含引擎、SDK、构建缓存、账号配置、私人日志和未确认授权的外部素材；保留原工程。

# Gwen 美术工程

这里收录 Gwendolyn Pallas Tiffany 桌面版 v0.1.3.6 的角色设计、原画、动作、星海珠和光幕。点击图片可查看原尺寸。

<table>
<tr>
  <td align="center"><a href="./character/Standing-soft.png"><img src="./character/Standing-soft.png" width="188" alt="Gwen 正面站立"></a><br>站立</td>
  <td align="center"><a href="./character/read.png"><img src="./character/read.png" width="188" alt="Gwen 坐下阅读"></a><br>阅读</td>
  <td align="center"><a href="./character/Sleep-01.png"><img src="./character/Sleep-01.png" width="188" alt="Gwen 抱尾小憩"></a><br>抱尾睡觉</td>
  <td align="center"><a href="./character/Ring.png"><img src="./character/Ring.png" width="188" alt="Gwen 举起金铃"></a><br>摇铃</td>
</tr>
</table>

## 角色与模型

| 内容 | 工程入口 |
| --- | --- |
| 角色设定 | [三视图](./design/GPT-Dragon-views-v03.png) · [背面细节](./design/GPT-Dragon-back-detail.png) · [招手](./design/GPT-Dragon.png) |
| 角色原画 | [当前站立定稿](./character/Standing-soft.png) · [摸头](./character/pat.png) · [合书](./character/CloseBook.png) · [抬头](./character/LookUp.png) · [全部素材](./character/) |
| 站立图绘制 | [独立衣袖与龙尾](./standing/sleeves/source/final.cpp) · [发束与遮挡](./standing/hair/source/compose.cpp) |
| 网格与动作 | [网格和参数定义](./rig/src/rig.py) · [图集布局](./rig/src/atlas.cpp) · [动作曲线导出](./rig/src/motions.py) |
| 模型成品 | [Dragon.model3.json](./model/Dragon.model3.json) · [Dragon.moc3](./model/Dragon.moc3) · [贴图和 34 份动作文件](./model/) |

三视图记录角色设计。桌宠站立和飞行使用后续修订的 `Standing-soft.png`。模型由 C++ 与 Python 脚本生成，包含 35 个网格、48 个参数和 7 组父级变形网格。可编辑源文件为绘制代码、参数、原画和矢量图，工程中没有 PSD 或 Cubism Editor 的 `.cmo3` 文件。

## 抬手与翻掌

[74 张完整原画](./lift/frames/)均为 820 × 820 的透明 PNG。以下按时间顺序选取四帧。

<table>
<tr>
  <td align="center"><a href="./lift/frames/01.png"><img src="./lift/frames/01.png" width="188" alt="第 1 帧，起手"></a><br>01</td>
  <td align="center"><a href="./lift/frames/23.png"><img src="./lift/frames/23.png" width="188" alt="第 23 帧，翻掌"></a><br>23</td>
  <td align="center"><a href="./lift/frames/46.png"><img src="./lift/frames/46.png" width="188" alt="第 46 帧，抬起前臂"></a><br>46</td>
  <td align="center"><a href="./lift/frames/74.png"><img src="./lift/frames/74.png" width="188" alt="第 74 帧，掌心向上"></a><br>74</td>
</tr>
</table>

- [绘制代码](./lift/source/)按整张画布处理肩、手臂、衣袖和发丝。手掌翻转集中在 [turn](./lift/source/turn/)，后半段抬手和褶皱变化在 [reach](./lift/source/reach/)。
- [肩肘腕坐标](./lift/tracking/joints-01-74.csv)、[五指轨迹](./lift/tracking/fingers-01-74.csv)和[袖口曲线](./lift/tracking/curves-01-74.csv)记录每帧的姿势。坐标以画布左上角为原点。
- [动画打包工具](./lift/strand.cpp)用左手原画生成另一侧动作，分别处理肩部位置、头发和翅膀的遮挡。两侧各 74 帧，共同写入 [lift.wd](./runtime/lift.wd)。

## 星海珠与光幕

[![星海珠及三道星环的希腊语铭文](../images/instrument.png)](./instrument/A4-Greek-ink-2048.png)

[法器分层 SVG](./instrument/layers/A4-Greek-ink-layers.svg) · [掌心悬浮构图 SVG](./instrument/Dragon-stellar-palm.svg) · [构图预览](./instrument/Dragon-stellar-palm.png) · [星环几何](./instrument/src/geometry.h) · [铭文处理](./instrument/src/inscription.h)

两个分层 SVG 内嵌了高分辨率图像。若 GitHub 无法直接预览，请下载后在矢量编辑器中打开。星环的空间关系、材质与铭文由 [C++ 绘制工具](./instrument/src/)控制。

| 页面 | 星盘 | 双弦 |
| --- | --- | --- |
| 额度 | [face1.svg](./dials/face1.svg) | [face3.svg](./dials/face3.svg) |
| 任务 | [face4.svg](./dials/face4.svg) | [face6.svg](./dials/face6.svg) |
| 时钟 | [face7.svg](./dials/face7.svg) | [face8.svg](./dials/face8.svg) |

[完整矢量底图](./dials/)还包含独立的月面、时针、分针、秒针，以及模型保留的两张晶片底图。任务文字、额度和时间由程序运行时绘制。

## 重新生成素材

直接[编译 Gwen](../BUILD.md)使用仓库中现成的模型和贴图。若要重绘或验证美术工程，在 Windows x64 安装构建指南中的工具链、Python 3.10 或更高版本，并使用 PowerShell 7.4 或更高版本在**仓库根目录**运行命令。

仅重建模型或某组动作时，可以按需选择一个步骤。

```powershell
./art/rebuild.ps1 -Part Model -Verify
./art/rebuild.ps1 -Part Frames -Verify
./art/rebuild.ps1 -Part Lift -Verify
```

完整重建还需 Node.js 22.12 或更高版本、npm 和本机的 Palatino Linotype 字体。字体用于法器上的希腊语铭文。测试环境使用 Node.js 24 和 Python 3.13。

```powershell
npm ci --prefix art --ignore-scripts --no-audit --no-fund
./art/rebuild.ps1 -Part All -Verify
```

| `-Part` | 读取和生成的内容 |
| --- | --- |
| `Standing` | 按衣袖、尾巴、头发的顺序合成站立图 |
| `Instrument` | 检查星环的交叠关系，绘制法器、铭文和悬浮构图 |
| `Model` | 从角色与法器原画生成图集、模型、动作、图标和网格索引 |
| `Frames` | 生成 74 张全身图，验证时检查手指和衣袖的连续性 |
| `Lift` | 从完整帧和角色图集生成两侧动画包 |
| `Dials` | 将光幕和时钟的 12 个 SVG 导出为透明 PNG |
| `All` | 依次运行以上步骤，后续步骤会使用本次生成的素材 |

输出写入 `check/art-output/`，与仓库目录结构对应。中间文件保存在 `check/art-work/`。脚本会保留原始文件。加上 `-Verify` 会把输出与定稿逐项比对，字体、工具链和系统渲染环境的差异可能影响结果。

修改素材时可省略 `-Verify`，先检查输出，再将本次需要的文件复制回对应目录。例如，修改 [额度页星盘](./dials/face1.svg) 后运行以下命令即可在新编译的程序中查看。

```powershell
./art/rebuild.ps1 -Part Dials
Copy-Item ./check/art-output/art/runtime/face1.png ./art/runtime/face1.png
./build.ps1
```

### 第三方组件

[模型读写模块](./rig/codec/)包含 image2live2d 的 `moc3_binary.py` 和 `moc3_emit.py`，随附其 [Apache License 2.0](./rig/codec/LICENSE)。矢量图导出使用 [package.json](./package.json) 中列出的 sharp 和 resvg-js。

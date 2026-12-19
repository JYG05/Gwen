# 在 Windows 上构建 Gwen

这里是 Gwen 独立桌面版 v0.1.3.6 的 C++17 源码。只想使用桌宠，可以直接[下载 Windows 版](https://github.com/JYG05/Gwen/releases/download/v0.1.3.6/Gwen-v0.1.3.6-windows-x64.zip)，按[使用指南](./GUIDE.md)运行。

## 准备工具

- Windows x64 和 PowerShell 7.4 或更高版本（`pwsh`）。
- MSYS2 的 UCRT64 工具链、zlib 和 SQLite 头文件。Gwen 运行时通过 Windows 自带的 `winsqlite3.dll` 查询本地数据。
- 运行 `-Tests` 时需要 Python 3，使用标准库即可。

在 MSYS2 UCRT64 终端中安装依赖。

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-binutils mingw-w64-ucrt-x86_64-zlib mingw-w64-ucrt-x86_64-sqlite3
```

## 编译

在 PowerShell 7 中打开源码根目录。如果 MSYS2 安装在其他位置，请相应调整第一行路径。

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
./build.ps1
```

生成的程序位于 `dist/WhiteDragon.exe`。构建脚本不会安装它，也不会替换正在运行的 Gwen。

默认构建直接使用仓库中的 [模型与动画](./art/model/) 和 [运行资源](./art/runtime/)，无需下载发布包，也无需安装 Node.js。要修改原画、动作或光幕，请参阅[美术工程指南](./art/README.md)。

### 可选的发布版资源对照

如果想对照 v0.1.3.6 的原始资源，可以指定该版 Windows ZIP。脚本会核对压缩包和程序的 SHA-256，仅读取其中的素材。这个选项会跳过工作区里修改过的贴图和动画。检验自己修改的美术效果时，请使用默认构建命令。

```powershell
./build.ps1 -ResourceZip "$HOME\Downloads\Gwen-v0.1.3.6-windows-x64.zip"
```

## 测试与预览

```powershell
./build.ps1 -Tests -Previews
```

两个选项可以单独使用，也可以和 `-ResourceZip` 一起使用。

- `-Tests` 运行桌宠动作、窗口、法器、右键菜单和模拟任务测试。测试使用临时数据库和模拟会话，无需登录 Codex。请在有桌面会话的 Windows 环境运行。
- `-Previews` 使用示例数据生成 9 张预览图，保存在 `inspect/view1.png` 至 `inspect/view9.png`。

## 从哪里读代码

| 想了解的功能 | 入口 |
| --- | --- |
| 窗口、命中区域和鼠标交互 | [main.cpp](./src/pet/main.cpp) |
| 角色动作和任务反馈 | [motion.h](./src/pet/motion.h) · [codex-motion.h](./src/pet/codex-motion.h) |
| 法器唤出、旋转与光幕 | [stellar.h](./src/pet/stellar.h) · [halo.h](./src/halo.h) |
| 右键菜单和 Codex 任务入口 | [context-menu.h](./src/pet/context-menu.h) · [codex-menu.h](./src/pet/codex-menu.h) |
| 本地任务同步与未读状态 | [reader.h](./src/reader.h) · [receipts.h](./src/receipts.h) · [task-events.h](./src/task-events.h) |
| 模型、动画和光幕 | [美术工程](./art/README.md) · [重建脚本](./art/rebuild.ps1) |
| 构建和资源校验 | [build.ps1](./build.ps1) · [prepare-resources.ps1](./tools/prepare-resources.ps1) |
| 动作自检和模拟数据 | [selftest.h](./src/pet/selftest.h) · [fixtures.py](./tools/fixtures.py) |

## 对照发布版

在 GCC 15.1.0、Binutils 2.44、zlib 1.3.1、SQLite 3.50.1 的 UCRT64 环境中，从此版本源码构建的 `WhiteDragon.exe` 与发布包内程序逐字节一致。其他工具链版本可能生成不同的文件。

```powershell
Get-FileHash ./dist/WhiteDragon.exe -Algorithm SHA256
```

v0.1.3.6 程序本身的 SHA-256 为 `8e60973549fbd04f39640f58d970e3ff8a778f5e56484bd22925a5ef77ecea89`。如需校验整个 ZIP，请使用 [SHA256SUMS.txt](https://github.com/JYG05/Gwen/releases/download/v0.1.3.6/SHA256SUMS.txt)。

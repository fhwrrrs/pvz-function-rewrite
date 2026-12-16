PlantsVsZombies-decompilation
this is a decompilation of the game plants vs zombies version 1.0.0.1051 this project used to be a project by user kopie https://github.com/rspforhp

## Binary-verified fixes

This fork contains fixes corrected against Plants vs. Zombies 1.0.0.1051. See [已经修改的反汇编项目 bug 合集](./已经修改的反汇编项目bug合集.md).

## 构建说明（仅源码，不含游戏资源）

本仓库只包含源代码与工程文件，**不包含**游戏资源（`images/`、`compiled/`、`data/`、`reanim/`、`particles/`、`sounds/`、`properties/`、`main.pak`）以及运行时二进制（`bass.dll`、`DynamicContentLib.dll`、`XLayout.dll` 等）。

### 编译

- 环境：Visual Studio 的 MSBuild（Win32/x86 工具集 + Windows SDK）。已在 VS Build Tools（MSVC）下实测通过。
- 命令：

```
msbuild PlantsVsZombies.sln /p:Configuration=Debug /p:Platform=x86
```

- 产物：`SexyAppFramework\DebugVS2005\LawnProject.exe`
- 克隆后可直接编译，**不需要** `main.pak`，也不需要任何游戏素材或额外的 `.lib`。

### 运行

`main.pak` 等资源只在运行时需要：把编译出的 `LawnProject.exe` 放到含 `main.pak`、`properties/`、`images/`、`compiled/`、`sounds/` 等资源的目录（与 `bass.dll`、`DynamicContentLib.dll`、`XLayout.dll` 同级）。游戏资源取自 Plants vs. Zombies 1.0.0.1051 原版。

### Build (English)

Source-only repository. Game assets (`main.pak`, `images/`, `sounds/`, ...) and runtime DLLs are NOT included. Build with `msbuild PlantsVsZombies.sln /p:Configuration=Debug /p:Platform=x86` (Win32). `main.pak` is not required to compile; it is only needed at runtime.

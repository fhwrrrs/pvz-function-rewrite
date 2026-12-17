# 一次 GitHub Actions 运行，生成 Windows 与 Linux 两包

这是只在云端本地准备的评审草案。**尚未提交、推送、触发 Actions 或发布。** 不要把 Linux 补丁直接应用到 Windows 源码工作树。

## 同一源码、两份产物

| 同一次运行内的 job | 构建方式 | 产物 |
| --- | --- | --- |
| Windows x86 | 固定 `windows-2022` 运行器系列，使用其 VS 2022 的 v143 和原解决方案配置。原命令：`msbuild PlantsVsZombies.sln /p:Configuration=Debug /p:Platform=x86`。不应用 Linux 补丁。 | `pvz-windows-x86-<提交>.zip`，包含未修改的原产物 `LawnProject.exe`、说明、许可与构建指纹。 |
| Linux x86-64 | 固定 `ubuntu-24.04` 运行器系列。从同一已检出提交导出到临时目录，仅在那里核对并应用已验证的第二阶段 Linux 补丁，再用原生 C++ 编译。 | `pvz-linux-x86_64-<提交>.tar.gz`，包含 ELF、启动器、说明、许可与构建指纹。 |

两个 job 都核对 Actions 为这次运行指定的同一个 `github.sha`。解包后核对 Windows 与 Linux 的 `BUILDINFO.txt` 中 `source_commit`、`source_tree` 和 `reviewed_source_sha256` 应相同。最后一个字段按 Git 中原始文件内容计算，不依赖本地是 SHA-1 还是 SHA-256 Git、也不受 Windows CRLF 影响。Linux 另外记录 `linux_patch_sha256`。若审阅后的原代码或 Windows 项目发生变化，两个 job 都会停止，不能静默在未审阅的新源码上换补丁。

## Windows 保留与已知缺项

- 上游 `README.md` 指定的原构建命令、`PlantsVsZombies.sln`、`Debug|Win32`、工具集 `v143` 和原输出目录不变；CI 只读取原有的 `SexyAppFramework/DebugVS2005/LawnProject.exe`、检查其 PE x86 标记，再原样复制进 ZIP。
- 已审阅的上游快照没有既有 GitHub workflow、MSI 或 Windows 安装包脚本。这里的 ZIP 是给原 exe 的外层封装，不是 MSI，也不冒充未提供的用户现有私有打包工具。若用户有自己的 Windows 安装器/打包脚本，应保留其现有配置，提供脚本后再接入这一个 Windows job。新文件不会覆盖其他工作流。
- **两个包均不含游戏资源、运行时第三方 DLL 或存档。** Windows 仍需要自己合法拥有的原资源及对应 DLL，Linux 需要自有的 `main.pak`、`properties/` 与系统运行库。Linux 测试版无 Direct3D、只在 CPU 提供可选原 3D 视觉效果；不与 Win32 共享关内快照。

## 如何审阅和启用

本归档是仓库目录覆盖层，不是独立可运行游戏包。只将其中 `.github/workflows/pvz-dual.yml` 和 `ci/pvz-dual/` 添加到持有已审阅源码的仓库。**不需要把 `pvz-linux.patch` 应用到仓库根目录**；它是 Linux job 的输入，Windows 不读它。现有工作流如有同名，请勿覆盖，另选文件名。

负责人批准后，把这些文件推到新分支，向 `main` 开 PR。普通 `pull_request` 触发会在打开、更新或重新打开且包含打包文件改动时检查 PR；不需要先合并。也可在工作流已存在于默认分支后，从 Actions 手工点 **Run workflow**。PR 模式两项都使用同一个 PR 测试合并提交；手动模式两项都使用所选分支的同一提交。

正常成功时，在**同一次运行**的 Artifacts 下下载两个包。权限为 `contents: read`，不保存 checkout 凭据、不提交、不发布 Release、不部署，也不上传现有游戏档。仅把各自刚编出的单个归档作为运行产物保留 7 天。Windows 与 Linux job 可独立报错，但必须两项都成功才算双包完成。

运行器写死发行系列而非 `*-latest`；GitHub 托管镜像会在同一系列内更新，不承诺编译器补丁版本或归档的逐字节可重现。外部 Actions 按提交固定。

## 本地复现和验收边界

在干净检出的审核分支，可先用 `python3 ci/pvz-dual/verify-source.py` 检查内容指纹；Linux 安装 `build-essential binutils libsdl2-dev zlib1g-dev libpangocairo-1.0-0`，再运行 `bash ci/pvz-dual/linux/package.sh /新输出目录`，不需要游戏素材。可选用 `SDL_ROOT` 指向单独已有的 SDL2 头文件前缀。GitHub 方案只使用自己的干净检出，不须复制你的 Windows 文件或存档。

上游配置、托管平台和动作的依据：[原仓库](https://github.com/fhwrrrs/pvz-function-rewrite)、[Windows 2022 工具清单](https://github.com/actions/runner-images/blob/main/images/windows/Windows2022-Readme.md)、[手动触发](https://docs.github.com/en/actions/managing-workflow-runs-and-deployments/managing-workflow-runs/manually-running-a-workflow)、[checkout 固定提交](https://github.com/actions/checkout/commit/3d3c42e5aac5ba805825da76410c181273ba90b1)、[upload-artifact 固定提交](https://github.com/actions/upload-artifact/commit/cf430e030ddbb5b0abf93d22962f4752f3646cd9)。

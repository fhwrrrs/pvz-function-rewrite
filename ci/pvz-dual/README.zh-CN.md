# GitHub Actions：一次运行生成 Windows Release 和 Linux 包

| Job | 方式 | 产物 |
| --- | --- | --- |
| Windows x86 | VS 2022 v143 的 `Release\|x86` 应用，编译为 `/O2`、`/MT`、`NDEBUG`，不启用 `_DEBUG`；不应用 Linux 补丁。 | `pvz-windows-x86-<提交>.zip` |
| Linux x86-64 | 从同一提交导出到临时目录，应用隔离的 Linux 补丁后原生构建。 | `pvz-linux-x86_64-<提交>.tar.gz` |

原来的 `Debug|x86` 应用与输出路径保留，Windows ZIP 只使用 `ReleaseVS2005\LawnProject.exe`。Release 保留正常片尾音乐、活跃时长统计和资源 XML 回退；Debug 专用键、Beta 标记和诊断断言不启用。两包都不包含额外游戏资源、第三方运行 DLL、PDB、存档或实玩工具。用户应自备合法资源和运行库；Linux 不读旧 Windows 32 位关内快照。

两包 `BUILDINFO.txt` 的 `source_commit`、`source_tree`、`reviewed_source_sha256` 必须相同；Linux 另记录补丁哈希。Windows 校验实际 MSVC 编译开关和 Release 专用编译契约，并在无素材的隔离目录启动程序检查早期崩溃。该 smoke 不能验证玩法、声音或存档。两种归档在上传到 Actions 前都验文件白名单、可执行架构及哈希。

## 下载或发布

等两个 job 都成功，再从同一次运行下载两个 Artifacts。要发布正式程序包，请先在目标标签对应的**准确提交**上运行工作流（不要用 PR 的临时合并提交替代），在该提交的检出根目录复核：

```bash
python3 ci/pvz-dual/verify-packages.py \
  --windows /路径/pvz-windows-x86-提交.zip \
  --linux /路径/pvz-linux-x86_64-提交.tar.gz
```

核验时保留 CI 原本的文件名；可额外用 `--windows-sha256` 和 `--linux-sha256` 传入 Actions 记录的归档摘要。仅将通过检查的两个程序包及对应 SHA-256 清单作为 Release 附件，注明资源依赖。工作流只有只读权限，不自动建标签、合并代码或发布 Release。

## 本地构建

`python3 ci/pvz-dual/verify-source.py` 校验源码指纹。Windows 可在 VS 2022 环境用 PowerShell 执行 `./ci/pvz-dual/windows/package.ps1 -OutputDir <输出目录>`；Linux 安装 `build-essential binutils libsdl2-dev zlib1g-dev libpangocairo-1.0-0` 后运行 `bash ci/pvz-dual/linux/package.sh <输出目录>`。Linux 的补丁只应用在临时目录，不要应用到 Windows 工作树。

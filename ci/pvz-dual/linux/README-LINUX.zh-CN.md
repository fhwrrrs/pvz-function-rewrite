# Linux x86-64 原生程序包（第二阶段测试版）

本包只含程序、脚本、许可与构建信息，不含游戏数据、存档或自动通关程序。
把自己合法拥有的原版 main.pak 和 properties/ 放到 pvz-linux、run.sh 的同级目录，再在图形终端运行 ./run.sh。也可传资料目录：./run.sh "/路径/游戏资料"。
只有 main.pak 不够：至少需要原 properties/partner_logo.jpg，建议从之前自有的 7z 归档提取整个原 properties/，无需执行其中任何 EXE。缺文件会显示对应路径。
运行需 SDL2、GdkPixbuf、Pango/Cairo、libstdc++、zlib、libsndfile 和 libopenmpt。具体软件包名随发行版而不同。若系统 libc 版本较旧，请在目标系统重编。
默认软件渲染；Original 3D Effects 在 CPU 上重现原 3D 选项下的部分视觉效果，不是 Direct3D/GPU 加速。不同桌面的窗口、音频和绝对像素一致性未全面验证。
Linux 独立新档默认在 ~/.local/share/pvz-linux/（可用 PVZ_HOME 指定），不兼容 Windows 32 位关内快照。
使用 sha256sum -c SHA256SUMS 检查程序。BUILDINFO.txt 的 source_commit 和 source_tree 与同一次工作流的 Windows 包一致；只有 Linux 构建临时目录使用记录的补丁。

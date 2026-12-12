# 有道词典笔 ROOT 工具 — Win10 源码编译包（rc-v0.4.3）

本包内含完整 C 源码、一键编译脚本 build.bat、内置编译工具链与全部运行依赖，并附带已编译好的 mtp.exe。
在 Win10/Win11 电脑上解压后可直接运行 mtp.exe；也可双击 build.bat 自行重新编译，无需安装任何其他软件。

## 目录结构

| 文件 / 目录 | 说明 |
| --- | --- |
| build.bat | 一键编译脚本（自动选用编译器） |
| toolchain/ | 内置便携编译工具链（w64devkit-mini，含 gcc） |
| src/mtp_main.c | TUI 主程序：横幅、菜单、提示语全部明文，可直接改文案后重新编译 |
| src/mtp_text.c | 明文文案表：注入/固化/X8 的全部输出语，可直接改文案后重新编译 |
| src/mtp_core.c | 注入核心（加密保护：MTP 协议常量、目标路径、字符串解密引擎、USB 动态加载层） |
| src/mtp_adb.c | ADB 固化与 X8 解锁（加密保护：载荷脚本、远端路径、命令序列、指纹算法） |
| src/obf_data.h、src/obf_idx.h | 密文表：核心与固化用到的敏感串，运行时逐条解密、用后不复存 |
| libusb-1.0.dll | USB 访问库 v1.0.29（运行时由 mtp.exe 从自身目录动态加载） |
| adb.exe / AdbWinApi.dll / AdbWinUsbApi.dll | ADB 功能所需（菜单 2/3/4 使用） |

## 编译步骤

1. 解压本包到任意目录（建议路径不含空格）。
2. 双击 build.bat（或在命令行运行）。
3. 看到 BUILD OK: mtp.exe 即成功，mtp.exe 生成在本目录
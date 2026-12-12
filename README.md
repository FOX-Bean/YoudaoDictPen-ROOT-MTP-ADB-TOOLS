## 有道词典笔[全系列] root 刷写与固化工具

##### 目前[2026/12/12]，该方法生效中

### 郑重声明：本工具完全免费，仅限对嵌入式设备感兴趣的个人研究与探索使用，严禁大规模传播，本工具未损害网易有道公司任何利益

### 仓库内为项目源码，如果你需要成品刷写与固化 root 工具请前往 Release 界面

#### [点击跳转 Release](https://github.com/FOX-Bean/YoudaoDictPen-MTP-WINUSB-ADB-TOOLS/releases/tag/Release)

## 操作文档

### 具体步骤 [非X8系列]

#### 前提：让你的设备不开启 ADB 调试（如果开启请关机重启），即仅 MTP 模式

	- 打开 Zadig，点击 Options，点击 List All Devices，之后下拉找到 DictPen，点击它
	- 使用 Zadig 换驱动到 WinUSB(v6.1.7600.16385)，点击 Replace Driver
	- 稍等 1 分钟换完驱动，就可以关闭 Zadig 了,并且最好重新插拔线以刷新驱动
	- 启动 mtp.exe
	- 根据 mtp.exe 的输出指示做
	- root 后运行 cmd : adb shell 以确认是否进入 root shell
	- 一般情况会出现 [root@YoudaoDictionaryPen-xxx:/ … … ]#，这就是成功的标志，至此成功进入了 ROOT
	- 如果想换回正常 MTP 驱动 （一般不需要） 可以打开设备管理器（Win 键输入“设备管理器”），点击进入
	- 在里面找到 DictPen，右键找到卸载设备（注意要勾选"同时卸载驱动"），卸载，重新插拔线即可恢复 MTP 驱动

### 具体步骤 [X8系列]

	- 打开 ADB 调试，启动 mtp.exe
	- root 后运行 cmd : adb shell 以确认是否进入 root shell （X8系列不支持固化操作）
	- 一般情况会出现 [root@YoudaoDictionaryPen-xxx:/ … … ]#，这就是成功的标志，至此成功进入了 ROOT

## 教程结束

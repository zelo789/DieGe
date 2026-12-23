<div align="center">

# DieGe · 叠格桌面

**把 Windows 桌面分成几个可以拖动、折叠的格子。文件留在原处。**

A lightweight, portable Windows desktop organizer built with C++17 and Win32.

[![Windows build](https://github.com/zelo789/ZHUOMIANZHENGLI/actions/workflows/windows.yml/badge.svg)](https://github.com/zelo789/ZHUOMIANZHENGLI/actions/workflows/windows.yml)
[![Release](https://img.shields.io/github/v/release/zelo789/ZHUOMIANZHENGLI?color=3561cb)](https://github.com/zelo789/ZHUOMIANZHENGLI/releases/latest)
[![License](https://img.shields.io/badge/license-MIT-17836a)](LICENSE)

[**下载 Windows x64 单文件**](https://github.com/zelo789/ZHUOMIANZHENGLI/releases/latest/download/DieGe.exe) · [发布说明与校验值](https://github.com/zelo789/ZHUOMIANZHENGLI/releases/latest) · [编译和测试](docs/BUILD.md)

<img src="docs/demo.png" width="720" alt="五个桌面分区，左列为游戏、AGENT、文件，右列为文件夹与应用">

<sub>使用内置演示数据和示例图标渲染。实际图标取自 Windows。</sub>

</div>

## 开始使用

1. 把 `DieGe.exe` 保存到固定目录，双击运行。无需安装或管理员权限。当前版本面向 Windows 11 x64。
2. 按 **Win + D** 回到桌面。默认的五个格子会显示在主屏幕，分别收纳游戏、AI 工具、文件、文件夹和其他应用。
3. 双击图标打开，拖到其他格子改组。右键图标可以恢复自动分类，也可以在资源管理器中定位原文件。

**如何恢复原桌面**　分区模式会暂时隐藏 Windows 的原生桌面图标，包括回收站和此电脑。右键托盘图标，选择「恢复原桌面图标」或「退出叠格并恢复桌面」。如果程序异常中断，重新运行后正常退出，或在桌面右键菜单的「查看」中切换「显示桌面图标」。

## 让常用项目更好找

| 想做什么 | 操作 |
| --- | --- |
| 把工作和娱乐分开 | 点格子标题栏的「···」新建格子。支持 5 个默认格子和最多 5 个自定义格子。 |
| 留出桌面空间 | 拖标题移动格子，拖右下角缩放，双击标题折叠。滚轮可翻看更多项目。 |
| 常用目录直接上桌面 | 选择「映射文件夹」，格子显示所选本地目录的顶层内容。解除映射保留原文件。 |
| 快速找文件 | 按 **Ctrl + Alt + 空格** 呼出快捷面板，再按 **Ctrl + F** 搜索。快捷键被占用时，单击托盘图标。 |
| 图标过期或分类不准 | 在快捷面板按 **F5** 刷新图标。手动改组优先于自动分类，按文件路径记忆。 |

<div align="center">
<img src="docs/panel.png" width="548" alt="叠格的快捷面板，显示五组图标和搜索控件">
</div>

## 运行与数据

- **轻量运行。** 使用 Windows 的目录变更通知和本地图标缓存。桌面切换时短暂检查窗口顺序，空闲时无需反复扫描目录。
- **分类范围。** 读取个人及公共桌面、已映射目录的顶层可见项目。按文件名、扩展名和部分本地 `.url` 快捷方式的目标字段分类。不会全盘索引。映射格子不支持跨组拖拽。
- **本地保存。** 设置、手动分类路径和映射目录写在 `%LOCALAPPDATA%\DieGe\layout.txt`，图标缩略图保存在同目录的 `icons-v2.bin`。程序无需登录，不内置遥测。Windows 解析快捷方式图标时可能访问该快捷方式指定的位置。
- **开机启动可选。** 按 **Win + R**，输入 `shell:startup`，把指向程序的快捷方式放进去。移除该快捷方式即可取消自启动。
- **卸载。** 先从托盘退出，再删除程序和自行创建的启动快捷方式。若要同时清除分组及缓存，可移除上述设置目录。

格子模式依赖 Windows 资源管理器，其他桌面管理软件或自定义系统外壳可能影响显示。建议只运行一款桌面整理工具。公开发布的可执行文件未做代码签名，可在发布页校验 SHA-256 或自行编译。

## 开发与反馈

[构建说明](docs/BUILD.md) · [更新记录](CHANGELOG.md) · [提交问题](https://github.com/zelo789/ZHUOMIANZHENGLI/issues/new/choose)

反馈时请用虚构文件名描述复现步骤。请勿上传真实桌面截图、配置、缓存或含个人路径的日志。

项目源码使用 [MIT 许可证](LICENSE)。构建所用运行库的许可声明见 [第三方说明](third_party/README.md)。

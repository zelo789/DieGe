# 编译与测试

使用 Windows x64、PowerShell 7 和 Zig 0.13.0。构建脚本通过 Zig 的 C++ 前端和资源编译器生成一个 Win32 图形应用。运行发布版无需 Zig、Python 或额外安装图形框架。

## 生成可执行文件

把 [Zig 0.13.0](https://ziglang.org/download/) 的可执行文件所在目录加入 PATH，在仓库根目录执行以下命令。

```powershell
zig version
./src/build.ps1
Get-FileHash -Algorithm SHA256 ./DieGe.exe
```

如果使用独立工具链目录，可以传入编译器路径。

```powershell
./src/build.ps1 -Zig 'C:\Tools\zig\zig.exe'
```

生成物为根目录的 `DieGe.exe`。第一次编译需要构建运行库，后续构建复用 `cache/`。编译脚本不会运行发布版或切换桌面图标。

## 运行测试

```powershell
./tools/test.ps1
```

也可以给测试脚本传入同样的 `-Zig` 参数。运行测试需要具备 Windows 窗口与图形功能的环境。

| 测试 | 覆盖内容 |
| --- | --- |
| `test_classify.cpp` | 文件类型、词边界、中文名称、快捷方式提示及误判样例 |
| `test_layout.cpp` | 多组屏幕尺寸和项目数量下的边界、间距、重叠和排列顺序 |
| `src/verify.h` | 临时目录变化、开关格子、拖拽、映射、配置恢复、图标缓存和窗口层级 |

`Verify.exe` 仅由测试构建生成。它用临时目录、合成文件和程序绘制的图标生成演示图，模拟打开操作，不会拿真实桌面生成预览，也不会注册托盘或快捷键。测试产物位于 `build/test-output/`。测试使用隐藏窗口模拟桌面层级，真实 Explorer 版本的行为仍需手动验证。

更新预览时，检查本轮生成的 `regions.png` 和 `home.png`，确认内容来自测试样例后再分别替换 `docs/demo.png` 和 `docs/panel.png`。请勿用真实桌面截图替代。

## 代码入口

- `src/main.cpp`、`start.h` 和 `events.h` 处理启动、窗口消息及目录通知。
- `src/desktop.h` 与 `classify.h` 管理项目列表、自动分类和手动覆盖。
- `src/boardlayout.h` 计算格子排布，`boards.h` 与 `surface.h` 处理桌面交互和图标恢复。
- `src/icons.h`、`iconcache.h` 与 `paint.h` 负责图标获取、缓存和绘制。

## 持续集成

[Windows 工作流](../.github/workflows/windows.yml) 使用 Windows x64 环境和固定版本的编译器包。它只构建程序和执行测试，不上传测试目录或截图。发布时只从审核过的文件清单生成下载包。

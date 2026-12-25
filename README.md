# PUBG 外服神秘小工具

> 切换 PUBG 区服时区 + 清理本地缓存的 Windows 小工具。Win32 原生 C++，无第三方依赖，单文件绿色 exe。

<p align="center">
  <img src="docs/screenshots/theme-panel.png" width="420" alt="浅色主题与主题面板">
</p>

<p align="center">
  <img src="docs/screenshots/light.png" width="300" alt="浅色主题">
  &nbsp;&nbsp;
  <img src="docs/screenshots/dark.png" width="300" alt="深色主题">
</p>

## 下载

不想自己编译的话，到 [Releases](../../releases) 页面下载编译好的 `PUBG-Switch.exe` 即可（Windows 10/11 x64）。

## 功能

- **点一下就切服**：点击区服行 → 先清缓存，再切系统时区；切完实时显示「当前时区」
- **自动清缓存**：删除 `CohCache` / `Dists` / `Logs` / `Crashes` / `IntegrityCheck`
  - 保留 `Config`（画质、按键、灵敏度）、`Demos`（对局录像）和着色器预编译缓存
  - 游戏正在运行时会先询问是否结束 `TslGame.exe`
- **12 套撞色主题**：浅色 6 套 + 深色 6 套，标题栏、按钮、弹层全部跟随主题
  - 浅色：晨白 · 蓝橙 / 薄荷 · 蜜桃 / 雾紫 · 柠檬 / 奶油 · 莓红 / 青瓷 · 赤陶 / 雪松 · 琥珀
  - 深色：午夜 · 电蓝 / 石墨 · 霓虹 / 深空 · 紫绿 / 深海 · 珊瑚 / 墨绿 · 铜金 / 深夜 · 紫粉
  - 主题选择保存在 `HKCU\Software\SyliveXia\PubgSwitch`（`Theme`，DWORD）
- **原生观感**：自绘标题栏与圆角窗口、双缓冲无闪烁、悬停高亮；实时时钟每秒刷新
- **单文件 exe**：静态链接 CRT，内嵌图标，管理员清单随 exe 生效

## 区服对照

| 按钮 | 官方区 | 时区 ID | 锚点 | 说明 |
| --- | --- | --- | --- | --- |
| 欧服 | EU | `W. Europe Standard Time` | 柏林 UTC+1 | |
| 俄服 | RU | `Russian Standard Time` | 莫斯科 UTC+3 | 想用加里宁格勒可改成 `Kaliningrad Standard Time` |
| 美服 | AMER | `Pacific Standard Time` | 洛杉矶 UTC-8 | 想用东部时区可改成 `Eastern Standard Time` |
| 南美服 | AMER | `E. South America Standard Time` | 圣保罗 UTC-3 | |
| 北京时区 | AS | `China Standard Time` | 北京 UTC+8 | 即亚服 / 东南亚时间，用于恢复国内时区 |
| 只清缓存 | — | — | — | 只清缓存，不改时区 |

> 说明：公开资料显示 PUBG PC 现役大区为 AS / SEA / AMER / EU / RU（32.1 版本起 KR/JP 并入 AS、OC 并入 SEA、NA+SA 合并为 AMER）。本工具通过调整系统时区锚点配合加速器节点来切换区服，并非官方功能。

## 使用

1. 打开加速器，选好目标区服（节点要对应）
2. 双击 `PUBG 区服切换.exe`，UAC 弹窗点「是」
3. 点击对应区服行，等底部状态卡显示「【完成】时区已切换到 …」
4. 启动游戏；打完后点 **北京时区** 即可恢复

## 构建

需要 **Visual Studio 2022 Build Tools**（勾选「使用 C++ 的桌面开发」）或 VS 2022，以及 Windows 10/11 SDK。

```bat
build.bat
```

脚本会通过 `vswhere` 自动定位 `vcvars64.bat`；也可以直接在 *x64 Native Tools Command Prompt for VS 2022* 里运行。产物为 `PUBG-Switch.exe`。

<details>
<summary>等价的手动命令</summary>

```bat
rc /nologo /fo app.res app.rc
cl /nologo /utf-8 /O2 /MT /EHsc /W3 main.cpp app.res /Fe:"PUBG-Switch.exe" ^
   /link /SUBSYSTEM:WINDOWS /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'"
```

</details>

## 目录结构

```
.
├─ main.cpp               GUI 主程序（Win32 + GDI，自绘界面、双缓冲）
├─ app.rc / app.ico       图标资源
├─ build.bat              构建脚本
├─ docs/screenshots/      README 截图
└─ legacy/
   └─ console_main.cpp    旧版命令行实现，仅作参考，不再编译
```

## 调试参数（可选）

| 参数 | 作用 |
| --- | --- |
| `--test` | 无界面自检：清一遍缓存并写日志到 `%TEMP%\pubg_switch_test.log` |
| `--test --action=N` | 同上，并把时区切到第 N 个区服（0 北京 / 1 欧服 / 2 俄服 / 3 美服 / 4 南美） |
| `--shot=path.bmp` | 把主窗口截图存为 BMP（`path.bmp#panel` 同时截主题面板） |
| `--theme=N` | 临时使用第 N 套主题（不写入注册表） |

## 免责声明

- 本项目为个人作品，与 KRAFTON / PUBG 官方无任何关联。
- 程序会**修改 Windows 系统时区**（需要管理员权限）并**删除游戏缓存目录**，请自行评估风险；因使用本工具造成的任何问题由使用者自行承担。
- 图标仅用于个人学习交流，版权归原作者 / 权利人所有；如介意可自行替换 `app.ico`。
- 软件按「现状」提供，不附带任何明示或暗示的担保。

## License

[MIT](LICENSE) © Sylive_Xia

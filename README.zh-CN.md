# Torii 中文分支（EZ-Flash Omega DE）

[English README](README.md)

当前预发布版本：**v1.0.0-zh.beta.2** · [下载](https://github.com/MaWenJin/torii-kernel-zh/releases) · [发布说明](CHANGELOG.md)

这是 [ErikBavenstrand/torii-kernel](https://github.com/ErikBavenstrand/torii-kernel) 的一个个人 fork，基于上游 v1.0.0（提交 `8a43cdf75247bc1b49cac6afeeb45e0e47ddbf7f`）。本分支主要补全简体中文体验，并修复中文 NOR 游戏名、启动进度条和游戏内菜单的显示问题。

> [!WARNING]
> 本仓库不是 EZ-Flash 或 Torii 上游作者的官方发布。Torii 只适用于 **EZ-Flash Omega DE**；目前仅支持黑色 Revision B（LX16，FPGA firmware 7）。旧版 Revision A（LX9）会导致黑屏，蓝色 EZODE-B 不受支持，请勿刷写。这是社区测试版本，刷机前请先备份 SD 卡，并阅读下方的刷机提示。

![简体中文菜单预览](docs/media/zh-CN-preview.png)

## 本分支改动

- **简体中文语言包**：新增 `lang/zh-CN.ini`，并提供 WenQuanYi Bitmap Song 的 12px 正文字体与 16px 标题字体子集。字库覆盖界面文本、GB2312 一级常用汉字、全部 GB2312 符号和字体源文件中的其他中文标点。
- **中文符号字库修复（v1.0.0-zh.beta.2）**：补全字库子集中遗漏的 92 个 GB2312 符号（包括全角感叹号 `！`、全角数字和字母），并用 U+2014 的字形补上源字体缺少的 U+2015；同时加入源字体已有的其他中文标点与全角符号，避免中文文件名或文本中的这些字符显示为方块。
- **NOR 中文游戏名修复**：官方 EZ-Flash 内核写入 NOR 列表的文件名使用 CP936/GBK，而 Torii 的 FatFs 和菜单使用 UTF-8。本分支在读取旧 NOR 列表时转换为 UTF-8，并把转换后的列表写回；已经被旧版 Torii 迁移过、但内部仍保留 GBK 字节的列表也会修正。
- **启动进度条与游戏内菜单修复**：游戏启动会覆盖 PSRAM，原来的语言包字体随之丢失，导致进度条和游戏内菜单中的中文显示为方块。现在启动前会在 RAM 中保留一份只包含启动文案、游戏名和显示名所需字形的小型字体子集；游戏内菜单的 1bpp 预渲染路径也会使用脚本字形。
- **CP936 映射表压缩**：完整 CP936 映射使用连续的 Unicode 段存储，既保留原有映射，又让内核能够放进 1 MB 内核区。
- **测试**：新增 NOR 名称转换、启动字体子集和游戏内文字渲染的主机测试，并更新了相关语言包测试。
- **关于页面**：说明改为中文分支，版本号同步为发布版本，源代码和许可证链接指向本仓库。

更详细的变更记录与本次发布说明见 [CHANGELOG.md](CHANGELOG.md)。

## 已验证环境

维护者已在 EZ-Flash Omega DE 上实际测试本分支构建，中文 NOR 游戏名、启动进度条和游戏内菜单显示正常。

本分支的一次本地构建使用 devkitARM 16.1.0（不是上游固定的 r54/GCC 10.1 工具链）生成 `ezkernelnew.bin`，并通过主机测试；正式发布或长期分发时，建议使用上游的 Docker/devkitARM r54 环境重新构建。构建产物没有提交到 Git 仓库。

## 安装与刷机

本仓库只提交源码，不提交 `dist/ezkernelnew.bin`。发布时由 GitHub Actions 构建并附到 [Releases](https://github.com/MaWenJin/torii-kernel-zh/releases) 页面。下载发布页的 `ezkernelnew.bin`（以及中文语言包 `torii-lang.zip`），也可以按下文的「构建」自行生成。

1. 把下载的 `ezkernelnew.bin` 复制到 SD 卡根目录。
2. 关闭 GBA，在开机时按住 **R** 进入 `EZ-FLASH UPDATE MODE`，确认更新。
3. 解压 `torii-lang.zip`，把其中的 `zh-CN.lng` 复制到 SD 卡的 `/torii/lang/`，然后在 **Settings → System → Language** 中选择「简体中文」。若自行构建，也可使用 `dist/lang/zh-CN.lng` 或 `just lang` 生成的 `dist/torii-lang.zip`。
4. 更新完成后正常开机。旧的 NOR 列表会在第一次读取时转换为 UTF-8；如果列表仍显示旧内容，可再进入一次菜单查看。

刷机时请注意：

- 使用充足电量，最好连接电源；不要只靠快没电的电池。
- 更新过程中不要拔 SD 卡、不要关机。
- 如果首次启动 Torii 时出现 FPGA 固件更新提示，请在更新完成前保持供电。FPGA 固件写入中断可能导致卡无法启动；相关说明见 [omega-de-hardware.md](docs/research/omega-de-hardware.md) 和 [recovery.md](docs/recovery.md)。
- 建议保留一份官方 `ezkernelnew.bin`，并提前准备恢复用的 `DE.BIN` 和读卡器。

## 构建

构建依赖和完整说明与上游相同，见 [README.md](README.md#building-from-source)。简要步骤：

```bash
just build    # 生成 dist/ezkernelnew.bin
just test     # 主机测试、模拟器测试和黄金截图
just size     # 检查 ROM 与 GBA 内存余量
```

`dist/ezkernelnew.bin` 是生成的刷机文件，已被 `.gitignore` 忽略；不要把它直接提交进源码仓库。语言包生成命令为：

```bash
just lang
```

中文语言包的 WenQuanYi Bitmap Song 子集可用 `just wenquanyi` 从固定 SHA-256 的源 BDF 重新生成。

## 已知限制

- 中文字库覆盖界面文本、GB2312 一级常用汉字、全部 GB2312 符号和字体源文件中的其他中文标点；超出该范围的生僻字仍可能显示为方块。
- 游戏内菜单中的运行时动态文本（例如自定义金手指名）如果包含启动文案和游戏名之外、且不在启动字体子集中的汉字，仍可能显示为方块。固定菜单项、启动进度条、状态行和当前游戏名已覆盖。
- 仅支持上游支持的板卡范围；旧版 Revision A（LX9）和蓝色 EZODE-B 不在支持范围内。
- 本分支的中文构建是本仓库维护者的测试版本，不是 EZ-Flash 官方发布。

## 与上游同步

如果你要在自己的 clone 中合并上游更新：

```bash
git remote add upstream https://github.com/ErikBavenstrand/torii-kernel.git
git fetch upstream
git switch main
git merge upstream/main
```

本仓库当前基于上游 v1.0.0（`8a43cdf75247bc1b49cac6afeeb45e0e47ddbf7f`），中文改动已合并到 `main`。

## 致谢与许可

本分支基于 Torii 和 EZ-Flash 的开源工作：

- 上游项目：[ErikBavenstrand/torii-kernel](https://github.com/ErikBavenstrand/torii-kernel)
- 中文字体：WenQuanYi Bitmap Song，GPL v2（含字体嵌入例外），详见 [assets/fonts/wenquanyi/README.md](assets/fonts/wenquanyi/README.md) 和 [assets/fonts/wenquanyi/LICENSE.txt](assets/fonts/wenquanyi/LICENSE.txt)
- 第三方组件与许可：[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)

Torii 自身的代码采用 Apache 2.0；发布二进制还包含 GPL/LGPL 代码，因此按 GNU GPL 3 或更高版本分发。Torii 与 EZ-Flash 没有隶属或背书关系。

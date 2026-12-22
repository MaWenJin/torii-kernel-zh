#!/usr/bin/env bash
# Print release notes: how to install, then the newest section of
# CHANGELOG.md without its heading. Used by .github/workflows/release.yml.
set -euo pipefail

cat <<'NOTES'
## 安装

这是社区维护的 Torii 简体中文分支测试版，不是 EZ-Flash 或 Torii 上游的官方发布。
仅适用于 **EZ-Flash Omega DE**；已在黑色 Omega DE Revision B（LX16）、FPGA 固件 7
上测试。旧版 Revision A（LX9）和蓝色 EZODE-B 不支持，请勿刷写。

1. 把 `ezkernelnew.bin` 复制到 SD 卡根目录。
2. 关闭 GBA，在开机时按住 **R** 进入 `EZ-FLASH UPDATE MODE`，确认更新。
3. 解压 `torii-lang.zip`，把其中的 `zh-CN.lng` 复制到 SD 卡的 `/torii/lang/`
   （目录不存在就新建），然后在 **Settings → System → Language** 中选择「简体中文」。
4. 如需 Pokémon Emerald（USA, Europe）金手指，解压 `torii-cheats.zip`，把其中的
   `.cht` 文件复制到 `/torii/cheats`，并按 ROM 路径改名
   （`/GBA/Emerald.gba` 对应 `/torii/cheats/GBA/Emerald.cht`）。

刷机时请保持充足电量，更新过程中不要拔卡或关机。如果更新停在 `Bad NOR ID`，
说明卡带的 kernel NOR 是统一扇区 S29GL064A（ID `0x220C`），EZ-Flash 的 loader
不会在其上安装任何内核（包括官方内核）。更多说明见
[README.zh-CN.md](https://github.com/MaWenJin/torii-kernel-zh/blob/main/README.zh-CN.md)
与 [docs/recovery.md](https://github.com/MaWenJin/torii-kernel-zh/blob/main/docs/recovery.md)。

NOTES
# The publish job downloads the build's files here first
if [ -f dist/ezkernelnew.sym ]; then
  id=$(sed -n 's/^; torii build id //p' dist/ezkernelnew.sym)
  cat <<NOTES
Build ID \`$id\`：每次启动的日志行末尾都会输出它。\`ezkernelnew.sym\` 和
\`ezkernelnew.elf\` 保存本次构建的符号；\`just logs PATH --tag ${GITHUB_REF_NAME:-TAG}\`
可用它们还原崩溃转储中的地址。

NOTES
fi
cat <<'NOTES'
## 变更

NOTES
awk '/^## /{n++; next} n == 1' CHANGELOG.md | sed '/./,$!d'

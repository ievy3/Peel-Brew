<div align="center">

[English](README.md) · [한국어](README.ko.md) · **简体中文**

<img src="docs/images/peel-brew.png" width="260" height="260" alt="Peel Brew">

# Peel Brew

[![正式版 v0.1.0](https://img.shields.io/badge/正式版-v0.1.0-2ea44f)](https://github.com/ievy3/Peel-Brew/releases/tag/v0.1.0) [![GitHub 下载](https://img.shields.io/github/downloads/ievy3/Peel-Brew/total?label=GitHub%20下载)](https://github.com/ievy3/Peel-Brew/releases) ![游戏 43 款](https://img.shields.io/badge/%E6%B8%B8%E6%88%8F-43-f46a06) [![许可证 GPL-3.0-or-later](https://img.shields.io/badge/%E8%AE%B8%E5%8F%AF%E8%AF%81-GPL--3.0--or--later-1f6feb)](LICENSE)

面向 RG DS Plus 和 RG DS 的小型自制软件商店：查找开源的任天堂 3DS 自制游戏，下载后在 Peel 3DS 中游玩。
在 v0.1.1-dev 及更早的版本中，它叫 Peel Brew 3DS。

**[v0.1.0 · 正式版](https://github.com/ievy3/Peel-Brew/releases/tag/v0.1.0)** · BananaOS 0.8.0

**[下载 ZIP · AArch64 · 2.6 MiB](https://github.com/ievy3/Peel-Brew/releases/download/v0.1.0/Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip)** · [安装](#安装) · [使用说明](docs/manual.zh-CN.md)

<img src="docs/screenshots/device/02-discover.png" width="260" alt="游戏列表（英文界面）"> <img src="docs/screenshots/device/05-progress.png" width="260" alt="下载（英文界面）"> <img src="docs/screenshots/device/08-library.png" width="260" alt="库（英文界面）">

</div>

- **共收录 43 项**：20 款自制游戏和 23 款移植版。
- 所有文件都通过 HTTPS 从开发者自己的 GitHub 发布页下载，并且必须与我们记录的 SHA-256 一致才会安装。
- 每一项都标明兼容性（可游玩、部分可用、无法运行、未测试），以及测试时的版本、设备和日期。
- 游戏列表可在线更新，无需重新安装应用即可看到新游戏和新版本。
- 绝不替换或删除您自己的文件。不在后台运行，也不会自动启动任何程序。
- 支持英语、韩语、简体中文和繁体中文。

本应用不包含模拟器，也不包含游戏。不支持商业游戏文件、CIA 安装和安装脚本。

## 移植版

移植版有单独的标签页。大多数移植版**需要您自有正版游戏中的文件**。商店会在下载前说明需要哪些文件，但不提供这些文件，也不提供其下载链接。
我们未能实际游玩的移植版会标为“未测试”。

## 为什么有些游戏没有收录

我们审核了 Universal-DB、多个 wiki 以及其他公开列表中的游戏。只要符合以下任何一条，就不会收录：

| 原因 | 说明 |
|---|---|
| **没有明确的许可证** | 开发者没有允许再分发，或条款不明确。可以免费下载，不等于可以自由再分发。 |
| **包含商业游戏的数据** | 文件中含有取自商业游戏的图像、声音、关卡或代码。 |
| **指向未经授权的文件** | 程序或其说明会引导用户获取未经权利人许可的游戏文件。 |
| **照搬商业游戏** | 沿用了商业游戏的名称、角色或独特设计。移植版标签页另当别论：那里列出的是需要您自备原版游戏的程序。 |
| **素材来源不明** | 即使代码有许可证，也没有说明图像、音乐、音效或字体的来源。 |
| **没有可供安装的官方文件** | 开发者的 GitHub 发布页中没有 `.3dsx`：只有 CIA 或压缩包、论坛附件、网盘文件，或由他人上传的副本。 |
| **同一版本的文件会变动** | 开发者不更新版本号就替换文件，因此无法使用固定的校验值。 |
| **无法运行，或测试不足** | 在 Peel 3DS 中无法运行，或我们未能确认可以实际游玩。移植版则可能以“未测试”收录。 |
| **不是完整的游戏** | 属于演示、编辑器或未完成的原型，或需要本设备没有的硬件。 |

没有收录并不代表游戏质量不好。只要开发者添加许可证、注明素材来源，或发布 `.3dsx` 文件，大多数游戏都可以重新审核。
以上是我们自己对许可证的理解，不构成法律意见。

**致开发者和权利人：** 如果有关您作品的内容有误，或您希望将其移除，请提交 issue。

## 安装

[下载 ZIP](https://github.com/ievy3/Peel-Brew/releases/download/v0.1.0/Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip)，把它解压到 SD 卡 1 的根目录，或通过 SSH 安装，详见[使用说明](docs/manual.zh-CN.md)。
之后“Peel Brew”会出现在其他商店应用旁边（v0.1.1-dev 及更早的版本显示为“Peel Brew 3DS”）。游戏保存在 `roms/3ds/Homebrew`，显示在 Peel 3DS 的列表中，而不是 BananaOS 菜单中。

有些游戏在缺少 `3ds/dspfirm.cdc` 时会停止运行或没有声音。安装这类游戏时，如果该文件不存在，应用会在 Peel 的 SD 文件夹中创建一个空文件。
除 `roms/3ds/Homebrew` 和应用自己的文件夹外，这是应用写入的唯一文件。

已在 RG DS Plus、BananaOS 0.8.0 和 Peel 3DS 0.2.10 上测试。尚未在 RG DS 和 BananaOS 0.8.1 上测试，声音也未经检查。
另见[测试结果](docs/test-results.ko.md)和[截图](docs/screenshots/README.ko.md)（均为韩语）。

## 构建

在 WSL 或 Linux 中进行，需要 `g++-aarch64-linux-gnu`，以及 FreeType、libpng、libdrm 和 libcurl 的 arm64 头文件：

```
python3 scripts/pbdb.py all              # 游戏数据：获取、许可证、链接、校验值、图片、生成
python3 scripts/pbdb.py publish          # 把列表复制到 database/online，推送后商店会从那里读取
bash scripts/build.sh device             # aarch64 程序
bash tests/run.sh                        # 下载与存储检查（address sanitizer）
bash scripts/build.sh host && bash scripts/render.sh build/render      # 所有界面，4 种语言，2 种屏幕尺寸
python3 scripts/package.py /root/build/peel-brew/device/peel-brew      # release/*.zip 和 SHA256SUMS
```

## 致谢

由 **NP** 制作。感谢：

- **所有收录游戏和移植版的开发者。** 他们的名字、许可证和源代码仓库列在 [THIRD_PARTY.md](THIRD_PARTY.md) 中，应用内也会显示每位开发者。
- **[Universal-Team](https://github.com/Universal-Team/db)**：Universal-DB 是本游戏列表的起点。
- **[BananaLinux](https://github.com/Bananalinux/BananaLinux)**：BananaOS，以及这里使用的 MIT 许可的显示、文字和输入代码。
- **[Azahar](https://github.com/azahar-emu/azahar)**：Peel 3DS 所基于的模拟器。
- **[Noto CJK](https://github.com/notofonts/noto-cjk)**：Noto Sans KR 字体（OFL-1.1）。
- **[devkitPro](https://devkitpro.org/)** 和 3DS 自制软件社区：他们的工具让这些游戏成为可能。

> Data from Universal-DB by Universal-Team.
> Compatibility information and additional metadata are maintained by the Peel Brew project.
> Peel Brew is an independent project and is not affiliated with Universal-Team.

占位图、状态图、页面顶部的图片，以及仓库中没有可用图片的游戏的图标和商店图片，均为本项目制作：
要么是不含原作标志或角色的全新绘图，要么是游戏运行时的截图。绘制的商店图片上注明了并非游戏截图。

## 许可证

Peel Brew 的代码和美术素材采用 MIT 许可证（[LICENSE](LICENSE)）。`database/` 中的游戏列表使用了 Universal-DB 的数据，
采用 GNU GPL 第 3 版或更高版本（[database/LICENSE](database/LICENSE)）。游戏、来自各游戏仓库的图片以及第三方组件适用各自的许可证。
本项目与任天堂、BananaOS、Azahar 以及所收录游戏的开发者均无关联。游戏名称归各自的权利人所有。

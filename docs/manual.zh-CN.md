# Peel Brew 使用说明

[English](manual.md) · [한국어](manual.ko.md) · **简体中文**

本说明适用于 0.1.0 版。Peel Brew 是在 RG DS Plus 和 RG DS 的 BananaOS 上使用的自制软件商店应用。
请从[发布页](https://github.com/ievy3/Peel-Brew/releases/tag/v0.1.0)下载 ZIP。

## 安装

### 通过 SD 卡安装
1. 关闭设备，把 SD 卡 1 连接到电脑。
2. 把 `Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip` 解压到卡上数据分区的最上层，也就是 `roms` 文件夹所在的位置。
3. 把卡插回设备并开机，**Peel Brew** 会出现在 Peel 3DS 旁边（v0.1.1-dev 及更早的版本显示为 **Peel Brew 3DS**）。

在 v0.1.1-dev 及更早的版本中，商店叫 **Peel Brew 3DS**。从这些版本更新后，第一次打开商店时，旧的菜单项会消失。
如果菜单中仍然显示，请返回系统列表，再重新打开 Apps。

### 通过 SSH 安装
在 BananaOS 设置中开启 SSH，然后在电脑上运行以下命令。请把“设备地址”换成设备上显示的地址。

```
ssh root@设备地址 "cat > /data/pb.zip && cd /data && python3 -m zipfile -e pb.zip . && rm pb.zip && sync" < Peel-Brew-3DS-v0.1.0-BananaOS-aarch64.zip
```

如果菜单中没有出现该应用，请刷新菜单或重启设备。

### 卸载
删除文件夹 `store/apps/peelbrew`、文件 `store/tiles/Peel Brew.sh`、`store/tiles/media/box` 和 `store/tiles/media/label` 中的
`Peel Brew.png`，以及设置文件夹 `peel-brew`。
v0.1.1-dev 及更早的版本使用的文件名是 `Peel Brew 3DS.sh` 和 `Peel Brew 3DS.png`。已下载的游戏会保留在 `roms/3ds/Homebrew` 中。

## 操作

| 按键 | 功能 |
|---|---|
| 方向键、左摇杆 | 移动。左右每次翻一页 |
| A | 选择、下载 |
| B | 返回、取消。在“发现”首页则退出 |
| X | 搜索 |
| Y | 排序和筛选 |
| L / R | 切换标签页 |
| START | 菜单 |
| 触摸 | 点一下选中，再点一下打开。拖动可滚动 |

## 下载游戏
1. 在**发现**中选择游戏，上屏会显示简介、版本、大小、许可证以及 Peel 3DS 兼容性。
2. 按 A。如果有两张卡，请选择保存到哪一张。也可以在设置的“默认下载位置”中指定默认的卡。
3. 只有确认下载的文件与我们审核过的文件一致后，才会保存到 `roms/3ds/Homebrew`。
4. **打开 Peel 3DS**，游戏就会出现在游戏库中。它不会出现在 BananaOS 菜单中。

下载过程中随时可以按 B 取消，未下载完的文件会被删除。游戏不会自动启动。

## 移植版

“移植版”标签页列出的是把其他平台的商业游戏移植到 3DS 的程序。大多数**需要原版游戏的文件**才能运行。

1. 下载之前，商店会显示需要哪款游戏、哪些文件以及放置位置。下载的只是程序本身。
2. 把您自有正版游戏中的文件放到 SD 卡 1 的 `peel/save/Azahar/sdmc` 下。如果文件夹不存在，请自行创建。
   即使程序保存在 SD 卡 2，原版文件也要放在 SD 卡 1。
3. 如需再次查看说明，请选择已下载的移植版，打开“所需原版文件”。

缺少原版文件时，有些移植版会显示提示，有些则只有黑屏。按 `MENU + START` 可返回 Peel 3DS 的游戏库。

有些游戏在缺少 `3ds/dspfirm.cdc` 时无法运行或没有声音。下载这类游戏时，应用会在 SD 卡 1 的 `peel/save/Azahar/sdmc/3ds` 中创建这个**空文件**。
如果文件已经存在，则不会改动。删除游戏后，这个文件仍会保留。

商店不提供原版游戏文件，也不协助寻找。Bugdom 和 Cro-Mag Rally 是经许可重新完整发布的游戏，因此不需要其他文件。

## 更新游戏列表
- 打开商店时，应用会检查 GitHub 项目页面上是否有新列表，如有则下载并切换。无需重新安装应用即可看到新游戏和新版本。
- 如需立即检查，请在设置的**游戏数据库**中选择“立即检查”。也可以在同一处关闭“打开商店时检查”。
- 没有网络或新列表有问题时，会继续使用现有列表。关闭应用后检查也会停止。
- 商店应用有新版本时会提示一次。应用不会自行更新，请下载新的 ZIP，并按首次安装的方式安装。

## 浅色主题
在设置的**主题**中选择“深色”或“浅色”。更改立即生效，下次打开应用时也会保留。

## 菜单音效
移动、选择和返回时会发出与 Peel 3DS 相同的短音效。音量跟随 Peel 3DS 设置中的**菜单音量**；设为 0% 时两个应用都会静音。在 BananaOS 中关闭声音时，商店也不会发声。

## 游戏图片
如果游戏的仓库中没有我们可以使用的图片，我们会自己制作。能够运行的游戏使用实际游戏画面的截图；没有原版文件而无法游玩的移植版则使用新绘制的图片，
并标有 `PEEL BREW ART, NOT A SCREENSHOT`（Peel Brew 绘图，并非游戏截图）。

## 兼容性

| 标记 | 含义 |
|---|---|
| 🟢 可游玩 | 我们已在设备上实际游玩并确认 |
| 🟡 部分可用 | 可以游玩，但存在问题，具体内容见游戏简介下方 |
| 🔴 无法运行 | 无法启动或无法游玩 |
| ⚪ 未测试 | 尚未测试 |

## 库
- **已安装**：通过本应用下载的游戏。可以删除，Peel 3DS 中的存档会保留。
- **自有文件**：您自己添加的文件。应用不会更改或删除它。
- **已修改**：下载后内容发生变化的文件。为安全起见，应用不会删除它。

## 疑难解答
- **“无法验证连接的安全性”**：设备的时间不正确。请连接 Wi-Fi，稍等片刻，待时间自动校准。
- **看不到 SD 卡 2**：卡上需要有 `roms` 文件夹。
- 最近一次运行的日志保存在 `/data/peel-brew/app.log`。

---
Data from Universal-DB by Universal-Team.
Compatibility information and additional metadata are maintained by the Peel Brew project.
Peel Brew is an independent project and is not affiliated with Universal-Team.

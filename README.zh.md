[English](README.md) | [日本語](README.ja.md) | **中文** | [한국어](README.ko.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md)

*本文是英文 README 的译文；两者有出入时，以英文版为准。*

# DEsk

**v0.3 (BETA)** —— 让书桌成为你自己的，也有了玩的地方：书架旁的游戏空间，你的游戏像盒装游戏一样立在电视下面；不止一张书桌；一张设计图，可以重新安排后面立着的东西，按你的方式组装控制面板、时钟和书架，还能选择台灯、书桌和前门；窗口的角上有了更多选项；外壳设置（Shell Settings）从目录页开始；有更新的 DEsk 时，信箱里会来一封信。v0.2 带来了计算器、笔记本、变成相机的 Print、变成旧手机的画中画、触摸和笔，以及分成四个区的控制面板。详见 [RELEASE-NOTES.md](RELEASE-NOTES.md)。

主页： https://fyzugx.github.io/DEsk/ —— 亮点介绍、可以在浏览器里试用的书桌、安装步骤和常见问题。

我建了一个 Discord 服务器！
你也可以在这里报告错误、提出新功能的想法！
链接： https://discord.gg/bscPSCsram

> **DEsk** 是把 **D**esktop **E**nvironment（桌面环境）和 **desk**（书桌）合成的一个词，
> 这个名字来自 Reddit 社区。它以前叫 DeskWM：
> 现在命令改成了 `desk`、`desk-session`、`desk-settings` 等，
> 为 DeskWM 做过的设置（它的设置、数据、`DESKWM_*` 变量）
> 会自动沿用过来。

一款写实拟物风格的 Linux Wayland 桌面 —— 就是 iOS 6
那种风格，屏幕上的一切都画得像真东西一样。
在这里，桌面就是一张书桌。

窗口是胡桃木书桌上的一张张纸。程序坞是一个抽屉，
你的应用归档在书桌后面书架上的活页夹里，
通知寄到信箱，系统控制是嵌在书桌后部的一块面板。
房间经过光线追踪，一盏台灯照亮了这一切。

![书桌：纸上的两个程序、时钟、左后方的控制面板和右后方的信箱](docs/screenshots/desk.jpg)

> **状态：测试版。** DEsk 每天都在作者的机器上使用，并且
> 经过了仔细的检查（见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
> 第 9 节），但现在还很早期：难免有粗糙的地方，
> 也难免会有变化。你的设置和数据会沿用到以后的版本。

<a id="install"></a>
## 安装

下载最新版本：打开
[Releases 页面](https://github.com/fyzugx/DEsk/releases)，下载后解压（或者
克隆这个仓库）。然后在它的文件夹里，运行对应你系统的那一行：

**Debian 13**

```sh
sudo sh scripts/install_debian.sh
```

**Ubuntu 24.04 / 26.04**（以及 Linux Mint、Pop!_OS）

```sh
sudo sh scripts/install_ubuntu.sh
```

**Arch Linux**（以及 EndeavourOS、Manjaro、CachyOS）

```sh
sudo sh scripts/install_arch.sh
```

**Fedora 43 / 44**（以及 Nobara）

```sh
sudo sh scripts/install_fedora.sh
```

**openSUSE Tumbleweed**（以及 Slowroll）

```sh
sudo sh scripts/install_opensuse.sh
```

然后注销，在登录界面选择 **DEsk**。

**NixOS**：社区维护的 flake 在 `packaging/nix`；它的 README
说明了怎样把它加到你的系统里。

- 它会先列出要安装的东西，征得你同意后再装。`--yes` 采用建议的
  答案；`--no-apps` 只安装 DEsk，不装推荐的程序。
- 第一次登录时会把房间绘制一次：有 GPU 时几秒钟，没有 GPU
  时更久。之后就会立刻启动。
- 要更新，获取新版本后再运行同一行即可。你的设置
  会保留。
  用安装程序装的 DEsk，在有更新的版本发布时，信箱里还会收到一封信：
  信角背面的 **Update** 会打开一个终端，
  从 GitHub 上 DEsk 的发布中下载它，检查它的 SHA-256（确认它
  完整无损），并用你当初用过的选项运行它的安装程序（密码
  会在那里询问）。外壳设置里也有 **现在查找更新的 DEsk** 和
  **Update**，它的“有新版 DEsk 时告诉我”可以关掉每天的
  检查；从 github.com 读取的只有发布列表。
- 出了问题？见[报告问题](#reporting-a-problem)。

### 卸载

注销 DEsk，然后在另一个桌面（或文本控制台）中，进入
你当初安装时所在的文件夹：

```sh
sudo sh scripts/uninstall.sh
```

它会先列出要删除的东西，征得同意后再删：DEsk 的程序和文件、
登录界面上的“DEsk”、它对整台机器的设置
（`/etc/xdg/desk`），以及安装程序为它构建的 wlroots
（`/opt/desk-wlroots`，在 Ubuntu、Arch 和部分 Fedora 上；`--keep-wlroots`
会保留它）。安装程序从你的发行版装来的软件包会留下，
因为别的程序可能也在用；你自己的一切也都会留下：要
连这些也删掉，运行 `rm -rf ~/.config/desk ~/.local/share/desk
~/.local/state/desk ~/.cache/desk`。

更多选项、手动构建以及在窗口中运行 DEsk，见
[构建](#build)和[运行](#run)。

## 书桌上有什么

这里没有一样东西只是书桌上某样物品的符号。就像 iOS 6 的写实
拟物风格那样，每一样都画得像真的放在那里的东西 ——
它的材质、照在它上面的光、它的影子，还有用久了的磨损。

- **窗口是纸。** 每个窗口都放在一张米白色的纸上，有真实的纤维、
  厚度和一个折起的角。把指针停在角上，角就会
  掀起来，露出背面印着的东西：**折起**（最小化：像信一样
  折好留在书桌上，就像放下的纸一样压在窗口下面），
  **展开 / 复原**（最大化和还原），以及 **丢掉**（关闭：
  揉成一团扔掉）。
  拖动边缘，会从纸后面拉出更多的纸。
  角背面这些的下面还有：**放上镇纸**（这张纸保持在
  其他纸的上面）、**描图纸**（可以透过它看）、**收藏**（放进
  书架的收藏里）和 **复印**（把上面的内容保存下来，并放到
  剪贴板）。外壳设置的“窗口的角”决定角的样子：
  “卷起翻开”，翻回到纸上，即原本的样子；“简洁”，标记放在
  纸的标题上；或“经典”，和 v0.1 一样。程序的第一个窗口
  会出现在它上一个窗口关闭的位置。
- **抽屉就是程序坞。** 拉一下黄铜把手（或按 `Super+D`）。
  有窗口放下来盖住了把手？点击它的下边缘，它就会从
  把手上抬起；再点一下就放回去。
  抽屉里放着你放进去的东西：任何应用，或折起的窗口。刚装好
  时里面有 DEsk 的标准程序（见下文）和一把能打开
  外壳设置的螺丝刀。
- **书架上放着你的应用**（`Super+A`，或“所有应用”（ALL APPS）牌子）。
  每个类别是一本活页夹，它的纸从一个环上呈扇形展开。
  拿起一张纸，它就会被带到书桌上，应用的窗口
  在纸上打开。这一排的末尾立着一本 **“所有应用”索引书**：
  从 A 到 Z 的每个程序，带有书边索引，页面顶部有一行
  可以输入（支持通过 IBus 的输入法）。
- **游戏空间** 在书架右边的墙上（时钟下方的“游戏”
  牌子，或 `Super+G`）：一台电视，下面是一个矮架，
  你的游戏像盒装游戏一样立在上面 —— 包括你装的游戏启动器里的游戏，
  以及你放到那里的任何程序。取出一个盒子，它会像书一样打开
  （你玩了多久、你自己写的笔记）；把它的光盘拿到
  游戏机上，你就进入电视，游戏占满整个屏幕，而
  后面的书桌就休息。单按 Super 键就会退出来，点击
  电视又会回去。外壳设置的“游戏”可以设置电视、其他屏幕、
  画面撕裂和可变刷新率，以及一个按键通话键。
- **信箱是通知中心**（`Super+N`）。信上显示
  发件人和主题，取出的信放在书桌上，你
  可以把它拿到任何地方，或点击它把它收起来。
  在信的角上，“阅读”会把它在信箱前展开；有两封
  或更多时，“全部丢掉”会把它们全部扔掉；把“勿扰”卡片挂在
  信箱上，信来时就不会有声音。有更新的 DEsk 时，会有一封
  信告诉你，信上的 Update 会替你运行安装程序（DEsk 每天一次
  从 github.com 读取它的发布列表，不发送任何东西；
  外壳设置里可以关掉）。
- **控制面板**（`Super+C`）是一台嵌在书桌后部的真空管时代的机器：
  真实的仪表、音量旋钮、网络和蓝牙
  拨杆、一个调房间台灯的推子，还有一个调屏幕自身
  背光的推子（在笔记本电脑上通过 logind；亮度键也能用），
  一把解锁电源按钮的钥匙，以及下面一张张纸条形式的
  系统托盘（放不下时，滚轮可以让这一排滑动）。
- **台历、便笺和时钟** 立在架子上。
  台历带有一本记计划和待办的笔记本，便利贴可以撕下来
  贴到那一天上。便笺也是同样取下来，在上面
  书写（那里也能用 IBus）；它的纸绕着线圈翻过去。时钟
  在分钟旁边小小地显示秒，下面有两盏灯，只在
  相机或麦克风使用时亮起。
  时钟的按键能显示的页面中有“闹钟”，台历
  笔记本里的一天可以记五件以上的待办。
- **前门在真实的世界里。** 锁屏的门带着
  当时的光线 —— 根据你所在时区的城市算出的太阳，
  黄昏时亮起的门廊灯 —— 如果你允许它向 open-meteo.com 查询
  那个城市的天气（只发送纬度和经度），还会有
  天气：雨水让砖墙变暗、从灯前划过，雪
  积在朝上的地方，雾，闪电。在一年中的某些日子，
  门和时钟还会为你准备一些特别的东西 —— 这没有
  设置项；是什么，到那天你就会看到（把你的生日告诉外壳设置，
  那也是其中一天）。按 Esc 可以停止。
- **光。** 房间（书桌、架子、控制台、信箱）在
  GPU 上光线追踪（GLES 3），没有 GPU 时退而用 CPU 追踪，并按屏幕
  尺寸缓存。画在上面的一切都由同一盏台灯照亮。登录时房间
  从黑暗中开始，随着房间准备，台灯渐渐亮起，同时时钟
  用发光的红色数字显示进度。
- **尺寸以点为单位。** 屏幕更大，书桌就更大，而不是东西
  更大。
- **不止一个屏幕。** 书桌在一个屏幕上；其他每个屏幕都显示
  从书桌延伸出去的更多桌板，可以放窗口。
  新窗口出现在指针所在的屏幕上，“展开”和全屏
  占满窗口所在的屏幕，在那里折起的窗口
  折好放在那个屏幕的前沿，而书桌所在屏幕上的
  任何动作 —— 抽屉、转向书架 —— 都不会移动其他屏幕上的东西，
  也不会让它们够不着。拿掉一个屏幕时，它上面的
  窗口会放到剩下的屏幕上。
- **不止一张书桌**，在你需要时（外壳设置的“书桌”）：最多
  四张，并排放着，每张在屏幕左边缘有一个皮革标签。
  点标签、按 `Super+1` 到 `4`，或三指划过空的书桌，这一排
  就会带着所有的纸一起滑动，而后面立着的东西留在
  原处。
- **触摸板是一只手。** 三指对指针下的窗口
  做手在触摸屏上做的事 —— 甩到一边就放在
  那半边，向下就折起，向上窗口就铺开，合拢就
  扔掉 —— 四指则转向抽屉、书架、
  控制面板和信箱。双指捏合交给程序，用来缩放。
- **把它变成你自己的。** 外壳设置的“布局”会打开设计图：书桌
  画在一张张盖在它上面的蓝图纸上。把控制面板、
  时钟或信箱搬到另一个的位置；组装控制面板
  （它的盖子、开关、部件和大小，以及你自己的按钮），
  还有时钟（外壳、显示和按键）；给活页夹排序和上色，
  选择书架下层立着什么，其中可以有放着
  你自己照片的相框；把抽屉变长或变深。在
  图签上签名，书桌就会按那样建造。外壳设置还能移动
  台灯（右前方、左前方或中间），把书桌做成木材、金属、
  塑料或石材，并选择前门。
- **X11 应用** 通过 Xwayland 运行，自己画边框的窗口
  也放在纸上。
- **锁屏就是前门**（`Super+L`，或 logind）：你在夜里走
  到门前，近得伸手就能摸到，它用 3D 追踪，有自己的
  灯和柔和的影子。你的照片和名字在挂在
  门上的牌子上，密码从黄铜牌输入，钥匙在旁边；按
  Return（或点击钥匙）时，你会凑上前转动钥匙。放你进去时，
  钥匙转一圈，门打开，你穿过门走进房间，在
  书桌前坐下；不让进时，钥匙转不动。锁定是同样的过程
  倒过来 —— 走出房间，关上门，转动钥匙 —— 通过
  `Super+L` 或控制面板上的蓝色“锁定”按钮。和登录时一样
  用 PAM 检查。
- **七种语言。** DEsk 自己印出的一切，以及
  程序的名字，都有英语、日语、简体中文、韩语、
  西班牙语、法语或德语：跟随区域设置，或者写 `language = en | ja | zh |
  ko | es | fr | de`，放在 `~/.config/desk/shell.conf` 里（或用外壳设置
  应用），并且实时切换。台历印得就像当地出售的台历一样，
  中文和韩文使用各自版本的 CJK 字体。

## 标准程序

DEsk 是打算像 GNOME 或 KDE 那样作为完整桌面安装的，所以它
为书桌的每项工作选了一个标准程序：终端、网页
浏览器、文件管理器和文本编辑器。抽屉里的东西和
`Super+Enter` 会打开它们。每项工作用下面最先找到的那个：

1. `app.terminal`、`app.browser`、`app.files`、`app.editor`，写在 `shell.conf` 中
   （一个 `.desktop` id），
2. 按 freedesktop.org 顺序的默认应用列表：
   `~/.config/desk-mimeapps.list`（仅 DEsk）、`~/.config/mimeapps.list`
   （外壳设置的“默认程序”，即 xfce4-mime-settings，写入的那个），以及
   系统文件夹中的同样两个，最后是
   随 DEsk 安装的 `desk-mimeapps.list` —— 和 xdg-open
   与 GIO 给出的答案相同，
3. 标准组合，经典 GTK 程序优先：Xfce Terminal、Firefox
   ESR、Thunar、DEsk 的笔记本（Notepad）（然后是 MATE Terminal、Caja、Mousepad 等），
4. 归在正确类别下的任何程序。

## 导览

| | |
| --- | --- |
| ![一个窗口折下来的角，背面有“折起”、“展开”和“丢掉”](docs/screenshots/corner.jpg) | ![拉出在书桌下的抽屉，绿色毛毡上放着五样东西](docs/screenshots/drawer.jpg) |
| 每个窗口的角：折起、展开、丢掉。 | 抽屉：程序坞。 |
| ![一个折成小包、留在书桌上的窗口](docs/screenshots/folded.jpg) | ![书架：八本活页夹、“所有应用”书、台历、便笺、时钟和信箱](docs/screenshots/bookcase.jpg) |
| 一个折起的窗口，放在书桌上其他窗口的下面。 | 书桌后面的书架。 |
| ![“所有应用”书翻在 A 到 D](docs/screenshots/book.jpg) | ![“所有应用”书在搜索“term”](docs/screenshots/book-search.jpg) |
| “所有应用”，从 A 到 Z 的每个程序…… | ……还有一行可以输入。 |
| ![控制面板：仪表、拨杆、音量旋钮和电源键](docs/screenshots/control-panel.jpg) | ![打开的信箱，里面有信](docs/screenshots/post-box.jpg) |
| 控制面板。 | 信箱：通知。 |
| ![翻到十月的台历，旁边是贴着便利贴的活页夹](docs/screenshots/calendar.jpg) | ![外壳设置的“系统”标签页：每一行都写着它打开的程序](docs/screenshots/shell-settings.jpg) |
| 台历和它的便利贴。 | 外壳设置。 |

## 文档

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) —— DEsk 是怎样构建的：
  程序、合成器、光线追踪的房间、线程、文件。
- [docs/MODDING.md](docs/MODDING.md) —— 修改 DEsk：文字和语言、
  设置、借用的程序、声音、房间、书桌上的东西。
- [docs/CONFIGURATION.md](docs/CONFIGURATION.md) —— 每一个设置、文件和
  环境变量。
- [RELEASE-NOTES.md](RELEASE-NOTES.md) —— v0.3 及之前各版里有什么，
  以及已知还不能用的地方。

## 作为桌面

DEsk 画出书桌；在上面做的工作，交给已有的自由软件来完成。
它靠借用达到完整，并在自己做的和借用的之间
划了一条清楚的界线：

| | DEsk 自己做的 | 两者兼有：DEsk 画出来，别的程序干活 | 借用的 |
| --- | --- | --- | --- |
| 是什么 | 画成房间的一部分、当作房间里的东西来操作的；只有合成器才能做的 | | 程序、系统设置面板、后台助手 |
| 例子 | 纸一样的窗口、抽屉、书架、时钟、控制面板、信箱、前门、台历和便笺、计算器、笔记本（一个文本编辑器）；键盘、指针及其按键（也包括音量键和媒体键）、屏幕及其电源、记住屏幕的排列、进入空闲、锁屏；外壳设置 | 音量旋钮和静音（PipeWire/PulseAudio）、亮度（logind）、Wi-Fi 和蓝牙拨杆、信箱（书桌就是通知守护进程）、托盘的纸条（小程序自己的项目）、时钟的“音乐”页（MPRIS）、截图（整个屏幕和最前面的窗口用 grim；Print 相机从定格的屏幕中自己裁切）、录像（书桌交出屏幕的帧，ffmpeg 制成视频）、输入法（连接 IBus 的桥） | 网络连接、蓝牙设备、声音设备、显示器排列、打印机、其他程序的外观、默认程序、磁盘、polkit 代理、密钥环、portal —— 还有程序本身 |

遇到新情况的规则：画成房间一部分的东西、只能在合成器里
做到的事，以及在那个世界里有一席之地的书桌工具（计算器、笔记本），自己做，
同时保留借用的程序供选择；
否则就找一个在 wlroots 合成器下
原样就能用的现有程序，自己做只是最后的
手段。KDE 的系统设置和 kcmshell（在 Plasma 之外不能用）、
Xfce 和 MATE 只支持 X11 的对话框，以及 Xfce 的显示和
外观对话框（需要 xfsettingsd，而 xfsettingsd 启动时会用 Xfce 的默认值覆盖
GSettings）都不使用。

```sh
sudo sh scripts/install_debian.sh     # DEsk and the whole set (install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh)
sh scripts/install-desktop.sh         # only the programs (shows them, then asks for sudo)
sh scripts/install-desktop.sh --extras   # and the office suite, mail...
```

`install-desktop.sh` 支持 apt、dnf、pacman 和 zypper。在 Debian 和
Ubuntu 上，同样的一套也是一个软件包：
`equivs-build packaging/debian/desk-desktop.equivs`。

| 用途 | 装什么 |
| --- | --- |
| 终端、文件、文本 | Xfce Terminal、Thunar（带 tumbler 和 thunar-volman）、DEsk 的笔记本（Notepad）（也会装 Mousepad） |
| 网页 | Firefox（Debian 上是 Firefox ESR，Ubuntu 上是 snap 版） |
| 图片、文档、音乐和视频 | Ristretto、Atril、Parole |
| 工具 | Engrampa、GNOME Disks |
| 网络、蓝牙、声音 | NetworkManager 及其小程序和编辑器、Blueman、PipeWire、pavucontrol |
| 显示器、外观、默认程序 | Xfce 的显示设置（xfce4-display-settings，通过 DEsk 的 `desk-display-settings` 打开；没有时用 wdisplays）、nwg-look（Ubuntu 24.04 和 Fedora 上是 GNOME Tweaks）、Xfce 的 MIME 设置 |
| 打印 | system-config-printer、CUPS |
| 通知 | udiskie（挂载 U 盘，并送来一封信）、poweralertd（电量低；Arch 上是 batsignal；Fedora 和 openSUSE 上没有）、package-update-indicator（更新；Debian 和 Ubuntu） |
| 照料机器 | Disk Usage Analyzer（baobab）、LXQt 的日期时间和用户（在 Debian 和 Ubuntu 上带翻译 lxqt-admin-l10n；openSUSE 上没有）、Mugshot（你的名字和照片）、Seahorse（密码和密钥；装了 KWallet 的地方由它保管密码，不加 gnome-keyring，Debian 和 Ubuntu 上用 KWallet Manager 代替 Seahorse）、GNOME 的 Software（添加和删除程序）、Déjà Dup（备份）、Xfce Task Manager、CPU-X（关于这台电脑）—— 每个都有七种语言；没装的话，就打开以前用的那个（QDirStat、gnome-packagekit、Back In Time、hardinfo2）；Fedora 上没有 Mugshot |
| 密码 | MATE 的 polkit 代理、GNOME Keyring |
| 底层组件 | xdg-desktop-portal（wlr、gtk）、Xwayland、xdg-user-dirs、xdg-utils、wl-clipboard、grim、ffmpeg、curl |
| 外观 | Qt 的 GTK 平台主题，让 Qt 程序和 GTK 程序看起来一致 |
| 输入和字体 | IBus（日语还有 Mozc）、Noto（CJK、emoji）、URW base 35、Klee One（Arch、Fedora 和 openSUSE 上没有） |
| `--extras` | LibreOffice（用 GTK 绘制）、Thunderbird、Galculator、Xfce Task Manager、Simple Scan |

Xfce 和 MATE 的经典 GTK 程序排在前面，因为书桌的纸正是为
这种窗口裁的 —— 一条菜单栏、朴素的工具和
文档本身 —— 而且它们轻巧、启动快，不用改就能在 Wayland 上
运行。GTK 3 会通过 KDE 的
server-decoration 协议向合成器要边框，所以它们放在 DEsk 的纸上，带着纸上印的
标题，没有 GTK 标题栏。带标题栏组件（header bar）的窗口（GNOME 的程序、
Firefox）保留自己的边框，放在一圈纸边里面。

外壳设置（`desk-settings`）的“外壳”标签页放着 DEsk 自己的设置 —— 窗口、
东西的大小、画多少、语言、时钟、你的生日和
天气、屏幕什么时候
关闭以及那时是否锁定书桌；它的“系统”
标签页上则是一行行打开借用程序的条目（网络、蓝牙、声音、显示器、打印机、其他
程序的外观、默认程序、磁盘、磁盘用量、颜色配置文件、
输入法、日期和时间、名字和照片、用户、密码和密钥、
添加和删除程序、备份、电脑正在做什么，以及
体验指数），外观经典的程序优先，每行都有该程序
自己的图标和名字 —— “显示器（wdisplays）”—— 这样你就能看出是什么在
负责这项设置。程序没装的那一行会印得很淡，并写出
要装的软件包，用的是这个发行版里的名字。两个标签页像文件夹的索引标签一样
立在纸上，每个口袋里有一本线圈本，
表单的每一部分各占一页，每页边上
贴着一张便利贴；抓住一张便利贴，纸就会绕着线圈翻到那一页，就像在
台历上一样（也可以用 Page Up 和 Page Down）。切换标签页（点击、Ctrl+Tab 或
Ctrl+Page Up/Down）时，另一本本子会从下方被拉出文件夹，
窗口打开时本子也会这样升上来。你的设置保存在
`~/.config/desk/shell.conf` 里，外壳设置会在你第一次
修改某项时写入它（你也可以自己写）；在那之前，生效的是机器的默认值
（`/etc/xdg/desk/shell.conf`，来自安装程序）和 DEsk 自己的默认值。每一个
设置都在 [docs/CONFIGURATION.md](docs/CONFIGURATION.md) 里。

作为会话启动时（`desk-session`，从登录界面），DEsk 会告诉
D-Bus 和 systemd 它的显示在哪里，运行 XDG 自启动项
（跳过那些会和它冲突的，比如另一个通知
守护进程或 X 的屏幕锁），并启动认证代理、
密钥环、输入法和网络小程序，每样都用已安装的那个自由
程序。输入法的候选词出现在
正在输入的文字下方 —— 在程序的窗口里和在书桌自己的页面上都一样 ——
也不会抢走按键。没人在书桌前时，它会关闭
屏幕（默认先锁定），允许视频播放器让屏幕保持亮着，并且
支持 wlr-output-management（wdisplays、wlr-randr、kanshi），为每一组屏幕记住
显示工具设置的排列；在那里关闭的屏幕
也能在那里重新打开。注销、重启
和关机会先请每个窗口关闭，这样有未保存
工作的程序可以先询问；不肯关闭的窗口会让它暂停，并被放到
最前面。

外壳设置还能设置只有 Wayland 合成器才能设置的东西：轻触点击、
自然滚动、指针速度和左手按键（通过 libinput），
键盘布局、第二种布局及切换到它的键，以及按键
重复 —— 立即应用到已插上的设备。

书桌画多少也是一项设置，即“图形”：“超高”（房间追踪得
更精细，GPU 能做时还更宽，移动时也不画得更粗糙），
“高”（原本的样子，默认）、“中”、“低”，
以及“2D 后备”—— 给没有 GPU 的机器或在 CPU 上
渲染的虚拟机：没有阴影，没有淡入淡出、模糊或动画，移动时不做
光线追踪，房间只追踪一次，又小又简单。在没有 GPU 的两个 CPU 核心上，
第一次启动从将近十分钟缩短到大约
十五秒，一帧从 2 ms 降到 0.5 ms。安装程序会快速看一下
这台机器（`desk-index --suggest`：图形或处理器，花
几秒钟，还有线程和内存，以及处理器
画一张纸折起来要多久），为它选好等级，作为机器的
默认值（`/etc/xdg/desk/shell.conf`）；每个用户自己的选择优先。

当屏幕由处理器绘制时 —— 没有 GPU、没有 3D 的虚拟机、
没装驱动的 GPU —— 除非你自己选了等级，书桌都会以“2D 后备”运行，
并且告诉你：信箱里来一封信（检查显卡
驱动，或虚拟机的设置），外壳设置里“图形”旁边出现一行
红字。“2D 后备”是关掉了效果的同一张书桌，不是
另一套；它的房间每个像素追踪一个采样并柔化；上面要读的
东西 —— 文字、数字、按钮、表针 —— 在每个等级都以屏幕自身的
分辨率绘制，只有房间按等级缩小。而第一次
启动要从零开始追踪房间，会在书桌中央留一封信，
说可能要一两分钟，有些机器上更久，并且
这期间书桌可以照常使用。

它力求在旧机器上也保持轻快。在一台被限制到
大约 2010 年笔记本电脑速度的机器上测量（两个核心各用四分之一，2 GB，房间
不用 GPU）：之后的登录不到半秒就显示书桌，
1.4 秒亮灯；最初那一次要在处理器上追踪房间，
会在七秒内先显示柔和的初始画面和灯光，
而不是在黑暗中等一分半钟；在“低”下折起一张纸
每帧花 5 ms。追踪好的房间在更新后保留，移动中的
纸按等级画得更细或更粗（“高”时完整，“低”时一半）。

书桌上的程序也为它换了装：DEsk 自己的图标，画得
像放在书桌上的真东西，就像 iOS 6 那样 —— 马尼拉
纸板文件夹里夹着纸，一张折了角的打字稿，一封
用蓝墨水签名的信，一本账簿，装在片框里的幻灯片，拍立得照片，
从封套里滑出来的唱片，电影场记板，一个封了胶带的纸箱代表
压缩包，一叠穿孔卡片代表程序，一块木活字代表
字体，一个能看穿的铁丝废纸篓，一个代表网络的黄铜地球仪，一个
装在铝壳里的硬盘 —— 带着纸、卡纸、木头和
拉丝金属的纹理以及它们投下的影子；还有一套纸、墨水和
黄铜的 GTK 主题，适用于 GTK 3 和 GTK 4（GTK 4 的那套由 VKOWinHecker201 制作）。它们设置
在 DEsk 自己的一层 dconf 里，盖在用户的设置之上，所以同一台机器上的
另一个桌面会保持它自己的外观。

用 libadwaita 做的程序（大多数 GNOME 程序，比如 Files 和
Calculator）不跟随 GTK 主题。要让它们也放到纸上，把这一
行加到 `~/.config/gtk-4.0/gtk.css` 里（之后它会在你使用的每个桌面中生效；
删掉这一行即可撤销；如果 DEsk 安装时用了别的
`--prefix`，路径就在那个前缀下）：

    @import url("file:///usr/local/share/themes/DEsk/gtk-4.0/paper.css");

书桌上有东西卡住时：按两次 Ctrl+Alt+Del，会把书桌自己的一切
收起来再全部重画（窗口保持原样）；
按三次则注销。`desk-ctl reset` 和 `desk-ctl logout` 在
终端或另一个 VT 中做同样的事。

### DEsk 体验指数

`desk-index` 按书桌对机器的要求给它打分，就像
Windows 体验指数那样：处理器、内存、2D 图形（书桌自己的
绘制）、3D 图形（房间的着色器，与 CPU 的结果对照检查）和
磁盘，每项 1.0-9.9，显示在黄铜边框的仪表上；基础分取最低的那项。
`desk-index --text` 在终端里打印同样的内容。

## 系统要求

最简单的方法是用你的发行版的安装程序（见下文），它会
装好一切。要自己构建：

- wlroots 0.18（Debian 13 自带，Fedora 43 及以后为 `wlroots0.18`，openSUSE
  Tumbleweed 为 `wlroots-0_18`；
  Ubuntu 24.04 只有 0.17，Ubuntu 26.04 只有 0.19，Arch 只有 0.20，所以
  安装程序会从 0.18.3 的发布版构建到 `/opt/desk-wlroots`，通过运行路径
  只供 DEsk 使用）
- wayland、wayland-protocols、xkbcommon、cairo、pixman、fontconfig、libdrm、PAM
- libsystemd（可选）：通知守护进程和系统托盘。
  用 `-Dpost=disabled` 构建可以不要它们。
- libpulse（可选）：书桌的声音（`-Dsound=disabled`）
- libinput（可选）：触摸板和鼠标设置
- EGL、GLES、gbm（可选）：在 GPU 上对房间做光线追踪。没有它们时
  由 CPU 来做。
- Xwayland 和 xcb（可选）：只支持 X11 的应用。
- 字体：URW base 35（`fonts-urw-base35`）和 Noto CJK
  （`fonts-noto-cjk`）；便笺用 `fonts-klee`。
- 运行时：截图用 `grim`，录像用 `ffmpeg`，门口的天气用 `curl`。

### 最低和推荐配置

在削减了 CPU、GPU 和内存的条件下测量（`systemd-run` 的 CPUQuota 和
MemoryMax、`taskset`；嵌套运行，1440x900，每次都做同样的手动操作）。
房间追踪完成后，即使只有一个核心、没有 GPU 也没有掉帧；
一帧大约 2 ms。只有第一次登录会追踪房间：有
GPU 时 6-9 秒，没有时几分钟，因为房间是用预先做好的图片
拼起来的（之后会缓存）。

| | 最低 | 推荐 |
| --- | --- | --- |
| CPU | 2 个 x86-64 核心（1 个也能用） | 4 核或更多 |
| 内存 | 4 GB（DEsk 本身没有 GPU 时约 370 MB，有 GPU 时 530-700 MB，在 1920x1080 的“超高”下最多约 900 MB） | 8 GB 或更多 |
| GPU | 不需要（第一次登录会很久） | 支持 GBM 的 OpenGL ES 3.0（Mesa 的 Intel、AMD、Nouveau；VMware 的 SVGA3D） |
| 屏幕 | 800x600（整个房间会缩小；小标签会变得非常小） | 1366x768 或更大（1440x900 是设计时的尺寸） |
| 磁盘 | 约 1.5 GB（`--bare`；`--no-apps` 会加上外壳设置要打开的程序） | 装全套时 2.5-3 GB |
| 系统 | Debian 13、Ubuntu 24.04 / 26.04 LTS、Arch Linux、Fedora 43 / 44、openSUSE Tumbleweed | 同左 |

内存是 DEsk 本身在使用 10-40 分钟后占用的量（嵌套运行，
屏幕在 CPU 上合成；2026-12-02）。它在几分钟内
趋于平稳，并一直保持在那里。

<a id="build"></a>
## 构建

```sh
meson setup build
meson compile -C build
```

<a id="run"></a>
## 运行

在你当前的会话里，作为一个窗口：

```sh
./build/desk -s foot
```

要作为独立的会话、从登录界面（GDM、SDDM、LightDM、
Plasma Login Manager）选择，请使用对应你系统的安装程序
（[安装](#install)）。五个安装程序都接受同样的选项：

```sh
sudo sh scripts/install_debian.sh              # or install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh
sudo sh scripts/install_debian.sh --no-apps    # DEsk, what it needs and what Shell Settings opens
sudo sh scripts/install_debian.sh --bare       # DEsk and what it needs, no programs (containers)
sudo sh scripts/install_debian.sh --prefix /opt/desk
sudo sh scripts/install_debian.sh --no-boot-screen   # leave the computer's start as it is
```

`sh scripts/install_session.sh` 会自己选出合适的那个，并把它
输出的内容保存在 `~/.local/state/desk/install.log`。每个安装程序做的事都一样
（能识别 Mint、Pop!_OS、EndeavourOS、Manjaro、CachyOS 和 Nobara 等衍生发行版）：
软件包、在 `build-install` 中做发布构建、PAM 文件、登录项、
DEsk 的开机画面，以及清除旧名字 DeskWM 留下的东西
（会先询问）。开机画面是一个 Plymouth 主题 `desk-clock`：电脑启动时，
书桌的时钟在黑暗中计数。在 Plymouth 已经显示
启动画面的机器上，第一次就会切换到它（`--no-boot-screen` 只会把它
装上）。
外壳设置“系统”标签页要打开的每个程序都会安装，不管有没有 `--no-apps`，
最后 `desk-settings --check` 会列出每一行打开什么（或
哪个软件包能装上它）。
在其他发行版上，请安装所需的依赖，然后运行 `scripts/install.sh`。
或者从 TTY 运行：`desk-session`。

要更新，获取新的副本，用同样的方式再运行一次
安装程序（它会说 "this updates it"）：已安装的会被替换，上一次的构建
会被重用（不能重用时就重新构建），你的设置和追踪好的
房间都会保留。安装程序输出的所有内容也保存在
`~/.local/state/desk/install.log`（最后一次运行的）里 —— 如果它中途停下，这就是要看、
或要发送的东西。用于传给别人的副本带有 SHA256SUMS，
安装程序在构建前会用它检查每个文件：在传递途中
损坏的副本会说出哪些文件有误并停下（请重新复制一次；如果新复制的
也损坏，就要怀疑机器的内存或磁盘 —— memtest86+）。日语
区域设置会在建议的程序中加上 Mozc 输入法；IBus 本身
对所有人都会安装，但只在需要用输入法输入的语言下运行，
或者在设置了输入法时运行。

在新的屏幕尺寸下第一次启动时，会花一点时间对
房间做光线追踪，用的是绘制屏幕的那块 GPU：先是书桌，然后是书架、
控制面板和信箱，每个的画面一好就可以转过去看，
最后是转向它们的镜头移动影片（影片做好之前，
转向那个视角是直接切换的）。每个部分做好就会缓存，所以
中途中断的第一次启动会从停下的地方继续。DEsk 运行时输出的内容
保存在 `~/.local/state/desk/session.log`（上一次会话的在
`session.log.old`）；其中 `desk: room:` 开头的行说明房间是在什么上追踪的，
以及每个部分花了多久 —— 如果启动很慢，就发送这个。GPU
在用来追踪房间之前，会先在子进程里试一次；试不过的
会说明原因（`failed its trial: ...`），然后由处理器来追踪房间 ——
即使选了“超高”，也用“高”的质量，因为“超高”
只能由 GPU 来追踪。

## 按键

| 按键 | |
| --- | --- |
| `Super+Enter` | 终端 |
| `Super+Q` / `Alt+F4` | 关闭当前焦点窗口 |
| `Super+M` | 折起 / 展开当前焦点的纸 |
| `Super+D` | 打开 / 关上抽屉 |
| `Super+A` | 抬头看书架 |
| `Super`（单按） | 与 `Super+A` 相同，条件是按下又松开，中间没有别的按键、点击或滚轮（按住不超过一秒半，不在窗口要求接管所有按键时，不在前门，也不在书桌上的东西正在输入时）。外壳设置的“键盘和指针”可以关掉它 |
| 按住 `Super` 片刻 | 按键卡片：按 shell.conf 中的设置，把书桌的快捷键（包括你自己的）印在一张卡片上；松开它就放下 |
| `Super+C` | 控制面板 |
| `Super+N` | 信箱 |
| `Super+G` | 游戏空间；在游戏中时，退到墙前，再按一次回去（手柄的主页键也可以） |
| `Super+F` | 让当前焦点窗口占满整个屏幕，再按恢复（游戏） |
| `Super+Left` / `Super+Right` | 把当前焦点窗口放到它所在屏幕的左 / 右半边；再按同一个键就放回去（或在屏幕左右边缘松开窗口） |
| `Alt+Tab`（按住 Alt） | 把所有窗口，包括折起的，铺在书桌上，每个都标上程序的图标和名字；`Tab` 和 `Shift+Tab` 按最近使用的顺序轮流选择，方向键选向那个方向的下一个，或者用指针指向一个。松开 Alt（或按 `Enter`，或点击）就切过去，`Esc`（或点击书桌）把它们放回去。快速按一下 `Alt+Tab` 会回到前一个窗口，不铺开 |
| `Super+Tab` / `Alt+F1` | 轮换窗口（占满整个屏幕的会先回到它的纸上）；折起的，在书桌上或抽屉里的，轮到时会展开 |
| `Esc` | 回到书桌 |
| 亮度键 | 屏幕背光（没有背光时调台灯） |
| 音量、静音和媒体键 | 混音器和正在播放的播放器（与时钟的“音乐”页相同） |
| `Print` | 把相机举到眼前，屏幕定格在原来的样子，透过取景器看 —— 屏幕在黑暗中略微缩小，边缘是玻璃，下面是取景器的绿色显示：拖出一个区域，光就会落在上面，松开就按下快门。屏幕下方的相机有模式转盘（区域、窗口、屏幕：指向一个并点击）、自拍定时器（2 或 10 秒，期间屏幕归你使用），以及一个把它放下的电源拨杆。`Enter` 或空格键是快门按钮；`Esc` 或右键放弃 |
| `Shift+Print` | 录像：举起装着磁带的相机（点击它背面的插槽放入或取出磁带）。按快门就开始录制区域、窗口或屏幕，连同声音，时钟显示已经录了多久；再按一次 Print，或点击时钟的表盘，就停止。保存为 Videos/Screencasts 中的 .mp4 |
| `Ctrl+Print` / `Alt+Print` | 整个屏幕 / 最前面窗口的截图。正在录像时，按任何 Print 都会停止录像 |
| `Super+Shift+S` | 与 `Print` 相同：把相机举到眼前（其他桌面用这个键截取屏幕的一部分） |
| `Super+L` | 锁屏：前门；输入密码，按 Enter（或点击钥匙） |
| `Super+1` ... `Super+4`, `Super+Ctrl+Left` / `Right` | 另一张书桌：一排书桌连同所有的纸一起滑动，而控制面板、时钟、信箱和“所有应用”牌子留在原处（或者点击屏幕左边缘它的皮革标签，或者三指划过空的书桌） |
| `Super+Shift+Ctrl+Left` / `Right` | 把最前面的窗口搬到前一张或后一张书桌，你也一起过去：书桌从它下面经过时，它停在原处（或者在标签上松开窗口：窗口过去，你留下） |
| `Super+Esc` / `Alt+Esc` | 注销（先请窗口关闭） |

书桌的快捷键可以在 `shell.conf` 里改：`shortcut.<action> = <keys>`，
例如 `shortcut.terminal = Ctrl+Alt+t`（`none` 表示不设按键）。动作的名字和
按键的写法见 docs/CONFIGURATION.md 的 "The desk's keys" 一节。
快捷键的按键，按下和松开都不会传给任何窗口（它的修饰键会）。

你自己的按键可以启动程序：`launch.<keys> = <program>`，写在 `shell.conf` 里，
值是桌面文件 id 或命令行（docs/CONFIGURATION.md 的 "Your own keys
for programs"）。

### Ctrl 的作用

| 位置 | 按键 | |
| --- | --- | --- |
| 书桌上的计算器 | `Ctrl` + 滚轮 | 放大 / 缩小，每格十分之一（或拉它的角） |
| 在计算器上输入时 | `Ctrl+C` / `Ctrl+V` | 复制显示的数字 / 粘贴一个数字 |
| 透明桌垫下的照片（先掀起它的角） | `Ctrl` + 滚轮 | 放大 / 缩小，每格 6%；只用滚轮则每格旋转 3 度 |
| 同上，在触摸屏上 | 在按住照片的手指旁再放一根手指 | 分开或合拢，放大或缩小；转动，照片就跟着转 |
| 任何地方 | `Ctrl+Print` | 整个屏幕的截图（`Alt+Print`：最前面的窗口） |
| 便笺 | `Ctrl+N` / `Ctrl+Home`, `Ctrl+End` | 一张新纸 / 第一张、最后一张 |
| 笔记本 | `Ctrl+N` / `Ctrl+PageUp`, `Ctrl+PageDown` | 新的一页 / 翻页 |
| 笔记本 | `Ctrl+S` / `Ctrl+Shift+S` / `Ctrl+O` / `Ctrl+E` | 保存 / 另存为 / 打开 / 导出 PDF |
| 笔记本 | `Ctrl+Z` / `Ctrl+Y` (`Ctrl+Shift+Z`) | 撤销 / 重做（打的字和写的字按同一个顺序） |
| 笔记本 | `Ctrl+F` / `Ctrl+H` / `Ctrl+G` (`Ctrl+Shift+G`) | 查找 / 替换 / 查找下一个（上一个） |
| 笔记本 | `Ctrl+T` / `Ctrl++`, `Ctrl+-`, `Ctrl+0` | 打字机字或手写 / 文字放大、缩小、恢复原样 |
| 笔记本 | `Ctrl+W` / `Ctrl+Q` | 关闭 / 全部关闭 |
| 前门 | `Ctrl+U` | 清除已输入的密码 |
| 任何地方 | `Ctrl+Alt+Del` 两次 / 三次 | 让书桌恢复正常 / 注销 |
| 登录会话 | `Ctrl+Alt+F1`..`F12` | 切换 VT |

<a id="reporting-a-problem"></a>
## 报告问题

最快的方法：在终端里运行这个（任何桌面或控制台都行 —— DEsk
不必启动），然后附上它写出的文件 `~/desk-report.txt`：

```sh
desk-report
```

它会收集 DEsk 的版本、你的 Linux、你的显卡及其
驱动和接在上面的屏幕、上一次会话的日志，以及
DEsk 是否崩溃过，并去掉你的用户名、主文件夹、机器名和
网络地址。发送前请通读一遍。也请说明
你做了什么、发生了什么。

没有它的话（较旧的 DEsk，或没有安装的），请手动附上：

- `~/.local/state/desk/session.log`（如果问题出在上一次会话，还有 `session.log.old`）
  —— DEsk 运行时输出的内容；
- 如果安装程序停下了，终端里它的最后几行（或者
  `~/.local/state/desk/install.log`，如果它是通过
  `install_session.sh` 运行的）。

两者都是纯文本；发送前请看一遍。如果书桌卡住了，
在终端（或另一个 VT）里运行 `desk-ctl reset`，会重画一切，
而不关闭你的窗口。

## 它是怎么做出来的

DEsk 是在 AI 的帮助下构建的。大部分代码和文档
由 Claude（Anthropic 的 AI 模型）在作者的指导下编写：
作者决定 DEsk 应该是什么、看起来怎样，在
真实的机器上测试它，并审查了加进来的内容。尽管如此，仍然欢迎
报告问题和提交补丁。

## 许可证

[MIT](LICENSE)

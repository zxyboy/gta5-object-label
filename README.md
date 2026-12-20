# ObjectLabel

单机 GTA V 模组。人物靠近物体、商店或车库时，在它上方显示英文名。

第一行是可读的英文，例如 `Bench`、`Trash Bin`、`ATM`。第二行默认只有距离，例如 `3.1 m`。`prop_bench_01a` 这种模型属性名默认不显示，按 `F9` 才会出现。对准画面中间的物体会用黄色高亮。游戏没有“每个道具的英文单词”这种接口，所以模组用模型名做对照，再写成英文。载具如果没写进名单，会尽量用英文型号名（例如 `Adder`），不会改用游戏语言里的中文译名。

这是 Script Hook V 的 `.asi` 插件，给单机用，不用于 FiveM。

## 按键

| 按键 | 作用 |
| --- | --- |
| F7 | 开关 |
| F8 | 切换：物体 / 物体+载具 / 全部 / 仅载具 / 仅可捡起的道具 |
| F9 | 显示或隐藏模型名 |
| F10 | 显示或隐藏不认识的物体 |
| F11 | 重新读入模型名、词典、设置、收藏和忽略单词 |
| F2 | 只显示看得见的物体，或穿墙显示全部（默认只显示看得见的） |
| F3 | 在暂停地图上显示或隐藏自定义图标。默认关闭。F4 留给 Native Trainer |
| Insert | 在状态栏左侧展开或收起按键帮助。默认收起，状态栏始终显示 |
| F12 | 把当前驾驶的车、飞机或船存成这个主角的默认载具。改装会一起保存 |
| Page Up | 叫车，从附近开过来 |
| Page Down | 叫直升机或飞机，飞到身边停下 |
| Home | 叫游艇或船，开到离你最近的水面 |

只显示看得见的物体时，插件从镜头向每个物体打一条射线，被墙、地形、关着的门或其他物体挡住的不显示。玻璃不算遮挡。每帧最多测 20 个物体，结果沿用约 0.25 秒，所以刚进门时标签会晚一瞬出现。穿墙模式下状态栏会写 `through walls`。设置保存在 `ObjectLabel.ini` 的 `line_of_sight`。
| `-` / `=` | 缩短或加长感应距离，每次 5 米，也可以用小键盘加减 |
| `[` / `]` | 减少或增加同时显示的数量，每次 5 个。载具、物体、武器共用这一个数量 |
| `E`、鼠标侧键，或手柄 Back | 黄字对准时查出中文、词性、音标、单词等级，并朗读英文。窗口停在右侧，时间由 `word_seconds` 决定，默认 30 秒，让开右上角的金钱和通缉星，也让开右下角的武器 |
| `F5` 或手柄方向键左 | 关掉右侧的释义 |
| `F6` 或手柄方向键右 | 把当前查到的词收进收藏。窗口开着时才有效 |
| `Delete` 或手柄方向键下 | 把当前查到的名字和单词写入忽略名单。窗口开着时才有效。这些词不再画在画面上 |

`Labels` 状态栏固定在右侧单词卡上方，显示当前种类、感应距离、数量和 `Insert help`。按 Insert 在左下角小地图上方展开或收起按键说明，不会移动状态栏。这个开关写在 `show_help`，默认是 0。保存载具或重新加载时，提示出现在状态栏上方。物体名字会避开状态栏、帮助和单词卡。

默认 40 米，同时标 20 个。`distance` 和 `max_labels` 是当前值。`max_distance` 和 `max_labels_limit` 是上限，写 `0` 表示不封顶。标出的米数是人物到物体表面的空隙，碰上时是 0.0 m。走进去的那辆车、拿在手上的东西不会被标出来。距离从数字开头时，游戏会把这一行当成街区名（在草莓区就会多出 Strawberry），所以这一行按原样绘制。游戏画面本身画不了中文和音标，所以释义出现在屏幕右侧的单独窗口里，紧挨在金钱和通缉星下面，不再往下占到右侧提示的位置。`E` 和手柄 Back 仍然会传给游戏。手柄 Back 就是展开小地图的那个键：Xbox 上是 View（两个重叠的小方块），PlayStation 上多半是 Share 或触摸板。

## 安装

1. 安装和当前游戏版本匹配的 [Script Hook V](http://www.dev-c.com/gtav/scripthookv/)。
2. 安装 Visual Studio 2026 或 2022，勾选“使用 C++ 的桌面开发”。用 2026 时，CMake 要 4.2 或更新的版本。
3. 双击 `build.bat`。
4. 把下面五个文件复制到 GTA V 根目录，和 `ScriptHookV.asi` 放在一起：
   - `build\Release\ObjectLabel.asi`
   - `ObjectLabel.ini`
   - `ObjectLabel.models.txt`
   - `ObjectLabel.dict.txt`
   - `ObjectLabel.levels.txt`

进游戏后走近长椅、垃圾桶或自动柜员机，头顶应出现英文。启动记录写在同一目录的 `ObjectLabel.log`。

## 编译和测试

源文件在项目根目录的 `src/`。不进游戏也能检查英文名和设置文件：

- Windows：双击 `build.bat`。它会编译 `ObjectLabel.asi`，并运行 `objectlabel_tests.exe`。
- Linux 或 WSL：在项目根目录运行 `sh test.sh`。检查程序在 `build/host/objectlabel_tests`。这台机器没有 GTA，所以这一步只验证名字对照和 `ObjectLabel.ini`。
- 在 Linux 上交叉编译给 Windows 的插件：先安装 `g++-mingw-w64-x86-64`，再运行 `sh build-asi.sh`。产物是 `build/win/ObjectLabel.asi`。

游戏里的画面仍然要装进匹配 Build 号的传承版里看。Build 3725 配 Script Hook V v3725.0。

## 补充名字

内置名单来自 `gta-v-data`。载具、武器，以及资料里写了英文的行人，用那份英文。载具第二行再补厂商和级别，武器补种类，警察、动物这类行人补身份。`ObjectList.ini` 里的物体只有模型名，模组按单词生成英文。哈希对不上时，再用 `objectslocations` 里的坐标，0.8 米内对上的就用那个模型的英文；地图上的电台塔、报废车这类，用那份分类名。车库和室内店铺（24/7、武装店、服装店、理发店、纹身店）在感应距离内单独标出。门、车库门、店门靠着这些地点时，名字改成地点名。第二行还会带上所在区域。收音机靠着官方电台时，第二行写电台名。仍然对不上的显示 `Unknown object` 和哈希。把模型名写进 `ObjectLabel.models.txt`，一行一个，保存后一两秒内就会认，并且盖过内置名字：

```
prop_bench_01a = Park Bench
prop_my_prop
```

等号右边是你想看到的英文。只有左边时，模组会把模型名拆成英文。它先用内置的整词，再用离线词典把粘在一起的单词切开，例如 `prop_fireescape` 会显示成 `Fire Escape`。游戏里写错的拼法也会换成正常英文，例如 `prop_turnstyle_01` 是 `Turnstile`，`prop_elecbox_17_cr` 是 `Electrical Box`。编号、`lod`、`tool` 这类标记会丢掉。这里写的一行会盖过自动生成的英文。

## 不重启游戏更新文件

游戏开着时，可以改插件目录里的这些文件，保存后在游戏里按 `F11` 重新读入：

- `ObjectLabel.models.txt`：模型名对应的英文
- `ObjectLabel.dict.txt`、`ObjectLabel.items.txt`、`ObjectLabel.levels.txt`：中文释义、物品名和单词等级
- `ObjectLabel.ini`：设置
- `ObjectLabel.favorites.csv`：收藏
- `ObjectLabel.ignore.txt`：忽略的单词或名字。一行一个，`#` 开头是注释

不按 `F11` 时插件不碰这些文件。模型名在后台线程读入，读完后在两帧之间整体换上，游戏不卡顿。词典较大，只有它的文件改过时才重读。换好后状态栏会显示几秒 `Reloaded  N names  N words`，`ObjectLabel.log` 里也会记一行。已经打开的单词窗口保持原样，下一次查词时才用新词典。

## 中文释义

对准黄字后按 `E`、鼠标侧键或手柄 Back。窗口按单词列出等级、词性、中文和音标，并用 Windows 语音读出整句英文。等级是 A1、A2、B1、B2、C1、C2。词表来自 CEFR-J Wordlist 1.5（投野由纪夫，东京外国语大学投野研究室）和 Octanove Vocabulary Profile 1.0（CC BY-SA 4.0）。词典里没有等级的词不显示等级。

词典在 `ObjectLabel.dict.txt`，物品名在 `ObjectLabel.items.txt`，等级在 `ObjectLabel.levels.txt`，都和插件放在同一目录，离线使用。释义来自 ECDICT（MIT）。`ObjectLabel.items.txt` 是模型英文名去重后的中文，格式和词典一样。查词时先用整句对上物品名，再用词典查每个单词。已经在词典里的单词不会被物品名盖掉。没有词典文件时，窗口会写 `not in the offline dictionary`。窗口停留的秒数写在 `ObjectLabel.ini` 的 `word_seconds`，默认 30。写成 0 就一直留着，直到按 `F5`。对准别的黄字再查一次，会换成那个词并重新计时。同一个词再查一次，也重新计时。要提前收起，按 `F5` 或手柄方向键左。

窗口开着时按 `F6`，或手柄方向键右，把这几个词写入 `ObjectLabel.favorites.csv`。这就是导出的文件，用 Excel 或记事本打开即可。同一个词只收一次。已经收过的词，窗口会写“已收藏”。删掉表格里的那一行，再按 `F6` 可以重新收藏。

窗口开着时按 `Delete` 或手柄方向键下，把当前名字和其中的单词写入 `ObjectLabel.ignore.txt`。名字里含有这些词的标签不再画出来，暂停地图上的同名图标也不再出现。同一个词只写一次。这个文件也可以自己改，一行一个单词或名字，保存后按 `F11`。从文件里删掉某一行并再按 `F11`，那个词会重新显示。

## 设置

`ObjectLabel.ini` 里可以改默认距离、一次显示几个、以及启动时标哪些东西。`filter` 为 `0` 只标物体，`1` 加上载具，`2` 连人一起，`3` 只标载具，`4` 只标可捡起的道具。游戏里用按键改过的选项会写回这个文件。

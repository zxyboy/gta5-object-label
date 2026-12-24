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
| F11 | 重新读入模型名、词典、设置、收藏、忽略单词和复习进度 |
| F2 | 只显示看得见的物体，或穿墙显示全部（默认只显示看得见的） |
| F3 | 在暂停地图上显示或隐藏自定义图标。默认关闭。F4 留给 Native Trainer |
| Insert | 在状态栏左侧展开或收起按键帮助。默认收起，状态栏始终显示 |
| F12 | 把当前驾驶的车、飞机或船存成这个主角的默认载具。改装会一起保存 |
| Page Up | 叫车，从附近开过来 |
| Page Down | 叫直升机或飞机，飞到身边停下 |
| Home | 叫游艇或船，开到离你最近的水面 |

只显示看得见的物体时，插件从镜头向每个物体打一条射线，被墙、地形、关着的门或其他物体挡住的不显示。玻璃不算遮挡。射线分几帧取回结果，每帧最多新发 8 条，结果沿用约 0.25 秒，所以刚进门时标签会晚一瞬出现。穿墙模式下状态栏会写 `through walls`。设置保存在 `ObjectLabel.ini` 的 `line_of_sight`。
| `-` / `=` | 缩短或加长感应距离，每次 5 米，也可以用小键盘加减 |
| `[` / `]` | 减少或增加同时显示的数量，每次 5 个。载具、物体、武器共用这一个数量 |
| `E`、鼠标侧键、手柄 Back，或手柄方向键右 | 黄字对准时查出中文、词性、音标、单词等级，并朗读英文。窗口停在右侧，时间由 `word_seconds` 决定，默认 30 秒，让开右上角的金钱和通缉星，也让开右下角的武器。方向键右在窗口关上、或对准了另一个名字时查词；窗口开着且还是当前这个名字时，方向键右改为收藏或取消收藏 |
| `F5` 或手柄方向键左 | 关掉右侧的释义 |
| `F6` 或手柄方向键右 | 把当前查到的词收进收藏。已经收藏的，再按一次取消收藏。窗口开着、并且仍对准刚才那个名字时才有效 |
| `Delete` 或手柄方向键下 | 把当前查到的整句名字写入忽略名单。已经忽略的，再按一次从忽略名单移除，名字重新显示。窗口开着时才有效 |
| `H` 或手柄方向键上 | 查词窗口开着时，把当前整句名字加入或移出重点显示名单。窗口关着时，方向键上仍是联想 |
| `End` | 进入或离开联想。标签只显示距离，下面的尖角仍指向物品 |
| `\` 或按住 Back 再按方向键右 | 复习今天到期的收藏词 |
| `;` 或按住 Back 再按方向键下 | 找物品。对准对应物品后按 `E`、轻按 Back 或方向键右确认 |
| 按住空格或手柄 RB | 联想或复习时等“正在听”出现后说英文，松开后判断对错。查词窗口开着时，同样按住后说出当前单词，松开后检查发音 |

`Labels` 状态栏固定在右侧单词卡上方，显示当前种类、感应距离、数量、语音识别和 `Insert help`。语音识别显示 `parakeet` 表示正在用 Parakeet，显示 `sensevoice` 表示正在用 SenseVoiceSmall，显示 `whisper` 表示正在用 faster-whisper，显示 `qwen3` 表示正在用 Qwen3-ASR，显示 `deepgram` 表示正在用 Deepgram Nova-3，显示 `Windows` 表示正在用 Windows 自带英语听写。刚进游戏时可能先显示 `ASR ...`，检测完成后换成上面几个之一。按 Insert 在左下角小地图上方展开或收起按键说明，不会移动状态栏。这个开关写在 `show_help`，默认是 0。保存载具或重新加载时，提示出现在状态栏上方。物体名字会避开状态栏、帮助和单词卡。

默认 40 米，同时标 20 个。`distance` 和 `max_labels` 是当前值。`max_distance` 和 `max_labels_limit` 是设置上限，写 `0` 表示不限制设置值。受游戏绘制次数限制，每帧实际最多显示 110 个标签（含地点），优先保证焦点指向清晰。标出的米数是人物到物体表面的空隙，碰上时是 0.0 m。走进去的那辆车、拿在手上的东西不会被标出来。距离从数字开头时，游戏会把这一行当成街区名（在草莓区就会多出 Strawberry），所以这一行按原样绘制。游戏画面本身画不了中文和音标，所以释义出现在屏幕右侧的单独窗口里，紧挨在金钱和通缉星下面，不再往下占到右侧提示的位置。查词和练习时，手柄按键仍保留游戏原来的功能。普通查词时 `E` 仍然会传给游戏。手柄 Back 就是展开小地图的那个键：Xbox 上是 View（两个重叠的小方块），PlayStation 上多半是 Share 或触摸板。

## 练习

自由活动时开启标签，在步行状态下进入练习。按 `F5`、手柄方向键左或再次按模式快捷键退出。上车、被通缉、进入任务、切换人物、暂停或关闭标签也会退出。练习期间的世界标签只显示距离。

- 联想沿用 `F8` 当前分类。开始说话或看答案后锁定题目，转动镜头不会换题。答对会听到 Correct 和这个英文，答错会听到 Wrong 和正确答案。判分后按 `E` / Back 再对准其他物品。
- 复习按最早到期优先，每题只显示一种提示。旧收藏首次导入当天可练；新收藏次日到期。第一次、第二次到期答对，分别隔 2 天、4 天再考。第三次答对后保留收藏，停止复习。同日或未到期答对不增加次数。答错归零，次日重练；联想时会同时处理已收录的短语和组成单词。
- 找物品只从当前可见的已命名物体和可拾取道具出题，暂时不受 `F8` 分类和穿墙设置影响。按 `E` / Back / 方向键右确认，判分后再按一次下一题。找对会听到 Correct 和这个英文，找错会听到 Wrong 和要找的词。`Delete` / 方向键下跳过，不算错，也不播提示。目标连续 5 秒不在画面内会重新选题。

联想和复习优先使用本机 NVIDIA Parakeet TDT 0.6B v2 的 int8 ONNX 模型，由 sherpa-onnx 在 CPU 上识别。Parakeet 不可用时，退回 faster-whisper（默认 `small.en`，CPU int8）。识别结果会忽略 a/the、单复数和逐字母拼读，再用附近物品名做一次唯一匹配。识别在独立进程里完成，游戏通过 `127.0.0.1:17831` 取回单词。找不到这个进程时，退回 Windows SAPI 英语听写，需安装英语识别引擎并允许麦克风访问。没听清不计分，可以重试或按 `E` / Back / 方向键右看答案。手动判分或纠正语音结果用 `F6` / 方向键右（对）、`Delete` / 方向键下（错）。改判按本题开始时的进度重算。联想和找物品答错会自动收藏，改回正确时仅撤销本题误加的收藏。

## 安装

1. 安装和当前游戏版本匹配的 [Script Hook V](http://www.dev-c.com/gtav/scripthookv/)。
2. 安装 Visual Studio 2026 或 2022，勾选“使用 C++ 的桌面开发”。用 2026 时，CMake 要 4.2 或更新的版本。
3. 双击 `build.bat`。
4. 把下面这些文件复制到 GTA V 根目录，和 `ScriptHookV.asi` 放在一起：
   - `build\Release\ObjectLabel.asi`
   - `ObjectLabel.ini`
   - `ObjectLabel.models.txt`
   - `ObjectLabel.dict.txt`
   - `ObjectLabel.levels.txt`
   - `ObjectLabel.asr.txt`（运行过 `asr\setup.bat` 之后才会生成）

进游戏后走近长椅、垃圾桶或自动柜员机，头顶应出现英文。启动记录写在同一目录的 `ObjectLabel.log`。

## 本机语音识别

语音识别放在项目的 `asr` 文件夹，不装进游戏进程。`ObjectLabel.ini` 的 `asr` 不写或写成 `auto` 时，先用 Parakeet，再 SenseVoiceSmall，再 faster-whisper，再不行才用 Windows 听写。写成 `parakeet`、`sensevoice`、`qwen3`、`whisper`、`deepgram` 或 `windows` 则按这一项选择。`qwen3` 使用本地 Qwen3-ASR-0.6B，在 CPU 上运行。`deepgram` 使用云端 Nova-3，需要把 API key 写进 `ObjectLabel.deepgram.txt`，或设置环境变量 `DEEPGRAM_API_KEY`。改完后在游戏里按 `F11`。

1. 安装 Python 3.12、3.13 或 3.14。当前 faster-whisper 依赖的 onnxruntime 还没有 Python 3.15 安装包。
2. 双击 `asr\setup.bat`。它会创建 `asr\.venv`，安装 sherpa-onnx 和 faster-whisper，并下载 Parakeet int8、SenseVoiceSmall int8、Qwen3-ASR-0.6B 与 `small.en`。若只想用其中一套，可设置 `OBJECTLABEL_ASR_ENGINE=parakeet`、`sensevoice`、`qwen3` 或 `whisper`。
3. 把生成的 `ObjectLabel.asr.txt` 和插件一起复制到 GTA V 目录。这个文件只写 `asr` 文件夹的路径。
4. 进游戏后，联想或复习会自动启动识别进程。也可以先双击 `asr\start_asr.bat`。

识别进程只监听 `127.0.0.1:17831`。模型在 `asr\models`，不进 Git。若该进程没有起来，练习仍使用 Windows 内置英语听写。游戏里看右侧 `Labels` 状态栏：`parakeet` 是 Parakeet，`sensevoice` 是 SenseVoiceSmall，`whisper` 是 faster-whisper，`qwen3` 是 Qwen3-ASR，`deepgram` 是 Deepgram Nova-3，`Windows` 是系统听写。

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
- `ObjectLabel.review.csv`：复习进度。日期按本地年月日记录，格式 `YYYYMMDD`。重新加载会重建当前复习队列。
- `ObjectLabel.ignore.txt`：忽略的单词或名字。一行一个，`#` 开头是注释
- `ObjectLabel.highlight.txt`：重点显示的完整名字。一行一个，`#` 开头是注释

手动编辑这些文件后按 `F11` 读取；游戏内的收藏、忽略、设置和练习进度会随操作写入。模型名在后台线程读入，读完后在两帧之间整体换上。词典较大，只有它的文件改过时才重读。换好后状态栏会显示几秒 `Reloaded  N names  N words`，`ObjectLabel.log` 里也会记一行。已经打开的普通查词窗口保持原样，下一次查词时才用新词典。

## 中文释义

对准黄字后按 `E`、鼠标侧键、手柄 Back 或方向键右。窗口按单词列出等级、词性、中文和音标，并用 Windows 语音读出整句英文。窗口开着时按住空格或手柄 RB，等“正在听”出现后说出当前英文，松开后检查发音。和选中的名字一致时显示绿色对号和“发音正确”，并读出 Correct pronunciation 和这个英文。不一致时显示红色错号和“发音错误”，写出听到的内容，并读出 Wrong pronunciation 和正确英文。没听清可以再按住说一次。等级是 A1、A2、B1、B2、C1、C2。词表来自 CEFR-J Wordlist 1.5（投野由纪夫，东京外国语大学投野研究室）和 Octanove Vocabulary Profile 1.0（CC BY-SA 4.0）。词典里没有等级的词不显示等级。

词典在 `ObjectLabel.dict.txt`，物品名在 `ObjectLabel.items.txt`，等级在 `ObjectLabel.levels.txt`，都和插件放在同一目录，离线使用。释义来自 ECDICT（MIT）。`ObjectLabel.items.txt` 是模型英文名去重后的中文，格式和词典一样。查词时先用原来的名字整句查询 `ObjectLabel.items.txt`，不管这个名字有几个单词。然后再按原来的方式拆开，用词典查每个单词。已经在词典里的单词不会被物品名盖掉。没有词典文件时，窗口会写 `not in the offline dictionary`。窗口停留的秒数写在 `ObjectLabel.ini` 的 `word_seconds`，默认 30。写成 0 就一直留着，直到按 `F5`。对准别的黄字再查一次，会换成那个词并重新计时。同一个词再查一次，也重新计时。要提前收起，按 `F5` 或手柄方向键左。

窗口开着时按 `F6`，或手柄方向键右，把当前这条英文写入 `ObjectLabel.favorites.csv`。名字由多个单词组成时，收藏整句，例如 `Park Bench`，不拆成 `Park` 和 `Bench`。这就是导出的文件，用 Excel 或记事本打开即可。同一条只收一次。已经收过的，窗口会写“已收藏”，再按 `F6` 或方向键右会取消收藏。也可以删掉表格里的那一行，再按 `F11`。

窗口开着时按 `H`，或手柄方向键上，把当前整句名字写入 `ObjectLabel.highlight.txt`。已经在名单里的，再按一次移出。名单里的名字在画面上用 `highlight_color` 显示，并在前面加 `*`。默认颜色是 `80,220,255`，可在 `ObjectLabel.ini` 里改成别的 `R,G,B`，再按 `F11`。只有整句名字都在名单里才会变色。

窗口开着时按 `Delete` 或手柄方向键下，把当前整句名字写入 `ObjectLabel.ignore.txt`。多个单词只写这一句，例如 `trash bag`，不拆成 `trash` 和 `bag`。只有整句名字都在名单里才会隐藏；名单里只有 `table` 时，`Patio Lounger Table` 仍显示名字。默认 `ignore_show_box=1`，这些名字仍画出框和距离，不写单词。对准后按 `E` 或手柄方向键右，仍可像普通单词一样查看释义。已经忽略的，窗口会写“已忽略”，再按 `Delete` 或方向键下会从忽略名单移除，名字重新显示。暂停地图上的同名图标不再出现。若要完全不画，把 `ObjectLabel.ini` 里的 `ignore_show_box` 改成 `0`，再按 `F11`。同一个词只写一次。这个文件也可以自己改，一行一个单词或名字，保存后按 `F11`。从文件里删掉某一行并再按 `F11`，那个词会重新显示。

## 设置

`ObjectLabel.ini` 里可以改默认距离、一次显示几个、以及启动时标哪些东西。`filter` 为 `0` 只标物体，`1` 加上载具，`2` 连人一起，`3` 只标载具，`4` 只标可捡起的道具。游戏里用按键改过的选项会写回这个文件。

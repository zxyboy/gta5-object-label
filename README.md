# ObjectLabel

单机 GTA V 模组。人物靠近物体时，在物体上方显示英文名。

第一行是可读的英文，例如 `Bench`、`Trash Bin`、`ATM`。第二行是模型英文名和距离，例如 `prop_bench_01a   3.1 m`。对准画面中间的物体会用黄色高亮。游戏没有“每个道具的英文单词”这种接口，所以模组用模型名做对照，再写成英文。载具如果没写进名单，会尽量用英文型号名（例如 `Adder`），不会改用游戏语言里的中文译名。

这是 Script Hook V 的 `.asi` 插件，给单机用，不用于 FiveM。

## 按键

| 按键 | 作用 |
| --- | --- |
| F7 | 开关 |
| F8 | 切换：物体 / 物体+载具 / 全部 / 仅载具 |
| F9 | 显示或隐藏模型名 |
| F10 | 显示或隐藏不认识的物体 |
| `-` / `=` | 缩短或加长感应距离，也可以用小键盘加减 |

左上角会显示当前种类和距离。默认 8 米，最多同时标 6 个。走进去的那辆车、拿在手上的东西不会被标出来。

## 安装

1. 安装和当前游戏版本匹配的 [Script Hook V](http://www.dev-c.com/gtav/scripthookv/)。
2. 安装 Visual Studio 2022（含“使用 C++ 的桌面开发”）和 CMake。
3. 双击 `build.bat`。
4. 把下面三个文件复制到 GTA V 根目录，和 `ScriptHookV.asi` 放在一起：
   - `build\Release\ObjectLabel.asi`
   - `ObjectLabel.ini`
   - `ObjectLabel.models.txt`

进游戏后走近长椅、垃圾桶或自动柜员机，头顶应出现英文。启动记录写在同一目录的 `ObjectLabel.log`。

## 补充名字

不认识的物体显示 `Unknown object` 和哈希。把模型名写进 `ObjectLabel.models.txt`，一行一个，重启游戏后就会认：

```
prop_bench_01a = Park Bench
prop_my_prop
```

等号右边是你想看到的英文。只有左边时，模组会按单词把模型名拆开。

## 设置

`ObjectLabel.ini` 里可以改默认距离、一次显示几个、以及启动时标哪些东西。`filter` 为 `0` 只标物体，`1` 加上载具，`2` 连人一起，`3` 只标载具。游戏里用按键改过的选项会写回这个文件。

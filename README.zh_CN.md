[English](README.md) · **简体中文**

# 围棋死活挑战

角上的黑棋能活吗？从前田陈尔九段的棋题中精选 64 道，离线练习关键第一手。选好落点就能看到结果，答错了可以反复尝试。

![LVGL 界面预览：选择落点、重试与答对](assets/images/go-tesuji-play.png)

## 玩法

开机直接进入第 01 题，执黑先行。棋盘上方显示英文目标。live 表示做活，kill 表示杀白，ko OK 表示打劫即可。

按 UP 让红框向右移动，按 DOWN 向下移动，到边缘后会绕到另一侧。选中空交叉点后按 OK 判断。出现 Occupied 表示已有棋子，Incorrect 表示与题库答案不符，移动红框即可重试。

答对后红框变绿，显示 Correct。再按 OK 进入下一题。题号沿用原题编号，部分号码会跳过。完成最后一题或重新开机后回到第 01 题。

英文界面显示棋盘左下角的 8×8 至 11×11 个交叉点。每题只接受题库指定的第一手。

## 安装与构建

适用于 AI Passport 标准版和运动版。将合并固件 `FoloToy-AI-Passport-full.bin` 写入 `0x0`。刷机会替换当前固件，可能重置已保存的数据。

切换到 `feature/go-tesuji-problems` 分支，激活 ESP-IDF 5.5.3 后运行 `./tools/validate.sh`。验证通过的固件位于 `build/`。

## 题库来源

题库改编自 [destinybird/MaedaNobuaki80](https://github.com/destinybird/MaedaNobuaki80)，采用 [Apache 2.0 许可](main/MaedaNobuaki80.LICENSE)。导入工具统一棋盘方向，翻译目标并将正确选项转为坐标，剔除了 16 道未给出正确落点的题目。

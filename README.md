**English** · [简体中文](README.zh_CN.md)

# Go Tesuji Problems

Can Black live in the corner? Find the first move in 64 offline Go puzzles adapted from Maeda Nobuaki. Try a move, get instant feedback, and play again until you find the recorded answer.

![LVGL preview of selection, retry and success](assets/images/go-tesuji-play.png)

## How to play

Power on to start at #01. Play Black. Read the goal above the board. Live means save Black, kill means capture White, and ko OK means a ko is enough.

Press UP to move the red square right and DOWN to move it down. Both wrap at the edge. Press OK to check an empty intersection. If you see Occupied or Incorrect, move and try again.

A green square means Correct. Press OK again for the next puzzle. The original numbers have gaps. The last puzzle loops back to #01. Restarting also returns to #01.

The English interface shows 8×8 to 11×11 intersections in the lower left corner. Each problem accepts one move from the answer key.

## Install or build

Flash the merged `FoloToy-AI-Passport-full.bin` at `0x0` on AI Passport Standard or Motion. Flashing replaces the current firmware and may reset saved data.

To rebuild, check out `feature/go-tesuji-problems`, activate ESP-IDF 5.5.3 and run `./tools/validate.sh`. The verified image is in `build/`.

## Puzzle credits

Adapted from [destinybird/MaedaNobuaki80](https://github.com/destinybird/MaedaNobuaki80) under [Apache 2.0](main/MaedaNobuaki80.LICENSE). The importer normalizes board orientation, translates goals and converts answers to coordinates. It excludes 16 entries with no winning coordinate.

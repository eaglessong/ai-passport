**English** · [简体中文](README.zh_CN.md)

# Go Tesuji Problems

Can Black live in the corner? Find the first move in 64 offline Go puzzles adapted from Maeda Nobuaki. Try a move, get instant feedback, and play again until you find the recorded answer.

![Practice, menu, hints and a rotated puzzle in Chinese](assets/images/go-tesuji-play.png)

## How to play v1.1

Play Black and find the first move for the goal at the top. Tap UP to move right or DOWN to move down. Hold UP to repeat left or DOWN to repeat up. Movement wraps at the edges. Press OK to play. A red cross briefly marks a miss. A green check means your move matches the answer key. Press OK again to advance. Puzzle numbers follow the source collection.

Hold OK to open or close the menu. Use UP and DOWN to highlight an item, then press OK to select it. To switch to Chinese, open the menu, tap UP once and press OK.

- Shuffle deals all 64 puzzles once per round. Back to practice restores your place in the original order. Random orientation rotates or mirrors the board.
- Choose Hint repeatedly for the area, row, candidate points and answer. Earn three stars on the first try, two after a retry, one with hints or zero after revealing the answer.
- Missed and hinted puzzles enter Review mistakes. Solve one on your first try without help on a later visit to clear it. Press OK after clearing the last one to resume practice.
- The device saves your puzzle, mode, solved set, mistakes, hints, language, orientation and sound settings automatically. After a restart, an unfinished puzzle starts with its cursor at the corner or the first free point.

## Install or build

Flash the merged `FoloToy-AI-Passport-full.bin` at `0x0` on AI Passport Standard or Motion. Flashing replaces the current firmware and may reset saved data.

To rebuild, check out `feature/go-tesuji-v1.1`, activate ESP-IDF 5.5.3 and run `./tools/validate.sh`. The verified image is in `build/`.

## Puzzle credits

Adapted from [destinybird/MaedaNobuaki80](https://github.com/destinybird/MaedaNobuaki80) under [Apache 2.0](main/MaedaNobuaki80.LICENSE). The importer normalizes board orientation, translates goals and converts answers to coordinates. It excludes 16 entries with no winning coordinate.

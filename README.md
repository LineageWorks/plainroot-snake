# Plainroot Snake

Plainroot Snake is the first game repository in the `plainroot-games` workspace.
It consumes the sibling `plainroot-game-engine` project and owns its own game
rules, movement, food placement, score, and rendering choices.

The pixel-art sprites come from `assets/snake_sheet.png`, which is installed
with Snake and loaded through `plainroot-image`.

Use the root workspace's `./scripts/run-snake.sh` to build and launch it. Move
with the arrow keys; after a collision, press Space or Enter to restart.

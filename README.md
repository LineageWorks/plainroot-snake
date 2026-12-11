# Plainroot Snake

Plainroot Snake is a game in the `plainroot-games` workspace. Godot owns the
window, input, menus, and drawing. The Snake GDExtension owns the C++ board
simulation, including movement, pickup placement, collision, score, and time.
The Godot board uses the v6 circuit sprite atlases from the Plainroot art
pack. The menus and board follow the theme selected in Plainroot Appearance
and update while the game runs. When Settingsd has no theme selection, Snake
uses the desktop's light or dark preference and a built-in Plainroot palette.

The installed `org.plainroot.snake` theme generator maps an Appearance color
to the circuit-green paint on the head, body, tail, and collection animation.
The sprite shading, pickups, board artwork, and menus have their own colors.
Apply a theme with the generator installed to update the snake while it runs.

From the Games workspace, run `just run-snake` to play, `just test` to run
the headless scene test, or `just stage` to create the Linux export.
The staged executable is `.stage/usr/bin/plainroot-snake`.

The title screen has Start, Options, High scores, and Exit. On a controller,
use the D-pad to move between menu buttons, the lower face button (Cross on
PlayStation) to select, and the right face button (Circle) to go back from
Options or High scores. Steer with the D-pad or left stick. Press Escape on
the keyboard or Start (Options on PlayStation) on the controller to pause
or resume. Resume returns to the same board and timer. Options lets you
choose Arrow keys or WASD, as well as System default, English, German,
Russian, Arabic, or Hebrew. Language changes take effect immediately.
Set `PLAINROOT_LOCALE` to a supported language when launching from the
workspace to override System default for that run. Snake saves preferences
under `plainroot/games/snake/preferences.lua` in `XDG_CONFIG_HOME`.

The trophy counter shows the score and the timer shows elapsed play time.
Pickups follow the bundled [art pack manifest](godot/assets/pickups.json)
for score, growth, and relative weights within each pickup group. A common
pickup lasts 15 seconds. It blinks slowly with five seconds left and flashes
at the rare-pickup rate for the final three seconds. It respawns when
collected or expired. CPU, GPU, and Motherboard share a separate slot
that opens after a random wait of 8–15 seconds of active play. A rare pickup
expires after 10 seconds and flashes for its final 3 seconds. Pausing stops
both timers. Each growth point adds one body segment on a successive move.
At the end of a round, enter a name and save the score. Snake keeps the
10 highest scores, with earlier entries first when scores are tied. Open
High scores from the title screen to view the local table. Play again and
Main menu can be used to leave a finished round without saving. The table
is stored under `plainroot/games/snake/scores.tsv` in `XDG_DATA_HOME`.
All menus support pointer input and keyboard focus.

## License

The software is licensed under the [GNU General Public License](LICENSE),
version 3 or any later version (`GPL-3.0-or-later`).
Original Plainroot artwork is credited to Lineage Works under
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/).

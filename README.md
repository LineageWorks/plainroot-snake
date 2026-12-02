# Plainroot Snake

Plainroot Snake is a game in the `plainroot-games` workspace. Godot owns the
window, input, menus, and drawing. The Snake GDExtension owns the C++ board
simulation, including movement, pickup placement, collision, score, and time.
The Godot board uses the v6 circuit sprite atlases from the Plainroot art
pack. The menus and board follow the theme selected in Plainroot Appearance
and update while the game runs. When Settingsd has no theme selection, Snake
uses the desktop's light or dark preference and a built-in Plainroot palette.

From the Games workspace, run `just run-snake` to play, `just test` to run
the headless scene test, or `just stage` to create the Linux export.
The staged executable is `.stage/usr/bin/plainroot-snake`.

The title screen has Start, Options, and Exit. Press Escape during a round
to pause. Resume returns to the same board and timer. Options lets you
choose Arrow keys or WASD, as well as System default, English, German,
Russian, Arabic, or Hebrew. Language changes take effect immediately.
Set `PLAINROOT_LOCALE` to a supported language when launching from the
workspace to override System default for that run. Snake saves preferences
under `plainroot/games/snake/preferences.lua` in `XDG_CONFIG_HOME`.

The trophy counter shows the score and the timer shows elapsed play time.
Pickups follow the bundled [art pack manifest](godot/assets/pickups.json)
for score, growth, and relative spawn weight. Each growth point adds one
body segment. Extra segments appear on subsequent moves.
After a collision, choose Play again or Main menu. All menus support
pointer input and keyboard focus.

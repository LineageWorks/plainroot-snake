# Plainroot Snake

Plainroot Snake is a game in the `plainroot-games` workspace. Godot owns the
window, input, menus, and drawing. The Snake GDExtension owns the C++ board
simulation, including movement, food placement, collision, score, and time.
The Godot board draws the bundled `assets/snake_sheet.png` sprite atlas.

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

The apple counter shows the score and the timer shows elapsed play time.
After a collision, choose Play again or Main menu. All menus support
pointer input and keyboard focus.

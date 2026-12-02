project(
  'plainroot-snake',
  'cpp',
  version: '0.1.0',
  meson_version: '>= 1.3.0',
  default_options: [
    'warning_level=3',
    'cpp_std=c++23',
  ],
)

engine_dep = dependency('plainroot-game-engine')
image_dep = dependency('plainroot-image', version: '>= 0.4.0')
core_dep = dependency('plainroot-core', version: '>= 0.1.0')
config_dep = dependency('plainroot-config', version: '>= 0.1.0')
i18n_dep = dependency('plainroot-i18n', version: '>= 0.1.0')

subdir('po')

executable(
  'plainroot-snake',
  ['src/main.cpp', 'src/snake_game.cpp', 'src/snake_model.cpp', 'src/preferences.cpp'],
  dependencies: [engine_dep, image_dep, core_dep, config_dep, i18n_dep],
  install: true,
)

install_data(
  'assets/snake_sheet.png',
  install_dir: join_paths(get_option('datadir'), 'plainroot/games/snake'),
)

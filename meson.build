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

executable(
  'plainroot-snake',
  'src/main.cpp',
  dependencies: [engine_dep, image_dep],
  install: true,
)

install_data(
  'assets/snake_sheet.png',
  install_dir: join_paths(get_option('datadir'), 'plainroot/games/snake'),
)

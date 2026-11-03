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

executable(
  'plainroot-snake',
  'src/main.cpp',
  dependencies: engine_dep,
  install: true,
)

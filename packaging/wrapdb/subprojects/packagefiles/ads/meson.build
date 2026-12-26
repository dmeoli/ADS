project(
  'ads',
  'cpp',
  version: '0.1.0',
  license: 'BSL-1.0',
  meson_version: '>=1.1.0',
  default_options: ['cpp_std=c++20'],
)

# header-only: the include directory, the threads of the concurrent
# structures and Highway, required [see Simd.h, Prefetch.h, Wide.h], with
# the sort of its contrib [see VectorQuickSort.h]; WrapDB has no Highway,
# hence it is the one of the system, by pkg-config
hwy_deps = [
  dependency('libhwy-contrib'),
  dependency('libhwy'),
]
ads_dep = declare_dependency(
  include_directories: include_directories('include'),
  compile_args: '-DADS_WITH_HIGHWAY',
  dependencies: [dependency('threads')] + hwy_deps,
)
meson.override_dependency('ads', ads_dep)

# ads-core, as ADS::core of CMake: ADS_CORE_ONLY, by which a header that
# needs a backend stops with the name of the target to link
ads_core_dep = declare_dependency(
  compile_args: '-DADS_CORE_ONLY',
  dependencies: ads_dep,
)
meson.override_dependency('ads-core', ads_core_dep)

install_subdir(
  'include/ADS',
  install_dir: get_option('includedir'),
)
import('pkgconfig').generate(
  name: 'ads',
  description: 'Algorithms and data structures, header-only C++20',
  url: 'https://github.com/dmeoli/ADS',
  requires: ['libhwy-contrib', 'libhwy'],
  extra_cflags: '-DADS_WITH_HIGHWAY',
)

test(
  'use-meson',
  executable(
    'use-meson',
    'packaging/test/main.cpp',
    dependencies: ads_dep,
  ),
)

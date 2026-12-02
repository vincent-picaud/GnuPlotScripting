project('GnuPlotScripting', 'cpp',
	version : '1.2.0',
	meson_version : '>=0.60',
	default_options : ['cpp_std=c++17'])

# MSVC: {fmt} needs /utf-8, and some sources hold UTF-8 characters.
# Global arguments also apply to the subprojects (fmt, gtest).
if meson.get_compiler('cpp').get_argument_syntax() == 'msvc'
  add_global_arguments('/utf-8', language : 'cpp')
endif

# Uses the system packages when available, otherwise the wraps of
# the subprojects/ directory
fmt_dep = dependency('fmt', version : '>=8.0')
gtest_dep = dependency('gtest_main')

subdir('src')
subdir('test')
subdir('examples')

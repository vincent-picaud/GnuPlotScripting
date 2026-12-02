project('GnuPlotScripting', 'cpp',
	version : '1.2.0',
	meson_version : '>=0.60',
	default_options : ['cpp_std=c++17'])

# Uses the system packages when available, otherwise the wraps of
# the subprojects/ directory
fmt_dep = dependency('fmt', version : '>=8.0')
gtest_dep = dependency('gtest_main')

subdir('src')
subdir('test')
subdir('examples')

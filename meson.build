project(
  'big-wm-fileviewer',
  'c',
  version : '0.4.2',
  license : 'GPL-2.0-or-later',
  meson_version : '>= 0.61.0',
  default_options : ['c_std=gnu11', 'buildtype=debugoptimized', 'warning_level=2']
)

application_id = 'io.github.big_windowmaker.FileViewer'
pkgdatadir = get_option('prefix') / get_option('datadir') / meson.project_name()
copyright_year = '2026'

cc = meson.get_compiler('c')
gnome = import('gnome')
i18n = import('i18n')
fs = import('fs')

dependency_versions = {
  'glib': '>= 2.80.0',
  'gtk': '>= 3.24.41',
  'gdk-pixbuf': '>= 2.42.10',
  'xfce4': '>= 4.20.0',
  'libxfce4ui': '>= 4.21.8',
  'libxfce4session-client': '>= 4.21.2',
  'pango': '>= 1.52.1',

  # the library and the plugins of Thunar, which are developed there
  'thunarx': '>= 4.21.8',

  'libx11': '>= 1.8.7',

  'gudev': '>= 238',
  'libcanberra': '>= 0.30',
  'libnotify': '>= 0.8.3',
  'vte': '>= 0.76.0',
}

glib = dependency('glib-2.0', version: dependency_versions['glib'])
gio = dependency('gio-2.0', version: dependency_versions['glib'])
gthread = dependency('gthread-2.0', version: dependency_versions['glib'])
gtk = dependency('gtk+-3.0', version: dependency_versions['gtk'])
gdk_pixbuf = dependency('gdk-pixbuf-2.0', version: dependency_versions['gdk-pixbuf'])
libxfce4ui = dependency('libxfce4ui-2', version: dependency_versions['libxfce4ui'])
libxfce4kbd = dependency('libxfce4kbd-private-3', version: dependency_versions['libxfce4ui'])
libxfce4util = dependency('libxfce4util-1.0', version: dependency_versions['xfce4'])
xfconf = dependency('libxfconf-0', version: dependency_versions['xfce4'])
thunarx = dependency('thunarx-3', version: dependency_versions['thunarx'])
pango = dependency('pango', version: dependency_versions['pango'])

x11_deps = []
x11_deps += dependency('gdk-x11-3.0', version: dependency_versions['gtk'], required: get_option('x11'))
x11_deps += dependency('x11', version: dependency_versions['libx11'], required: get_option('x11'))

feature_cflags = []

enable_x11 = not get_option('x11').disabled()
foreach dep : x11_deps
  enable_x11 = enable_x11 and dep.found()
endforeach
if enable_x11
  feature_cflags += '-DENABLE_X11=1'
endif

libxfce4session_client = dependency('libxfce4session-client-1', version: dependency_versions['libxfce4session-client'], required: get_option('session-management'))
if libxfce4session_client.found()
  feature_cflags += '-DENABLE_SESSION_MANAGEMENT'
endif

gio_unix = dependency('gio-unix-2.0', version: dependency_versions['glib'], required: get_option('gio-unix'))
if gio_unix.found()
  feature_cflags += '-DHAVE_GIO_UNIX=1'
endif

vte = dependency('vte-2.91', required: get_option('terminal'))
if vte.found()
  feature_cflags += '-DHAVE_VTE=1'
endif

gudev = dependency('gudev-1.0', version: dependency_versions['gudev'], required: get_option('gudev'))
if gudev.found()
  feature_cflags += '-DHAVE_GUDEV=1'
endif

libcanberra = dependency('libcanberra', version: dependency_versions['libcanberra'], required: get_option('libcanberra'))
if libcanberra.found()
  feature_cflags += '-DHAVE_LIBCANBERRA=1'
endif

libnotify = dependency('libnotify', version: dependency_versions['libnotify'], required: get_option('libnotify'))
if libnotify.found()
  feature_cflags += '-DHAVE_LIBNOTIFY=1'
endif

if cc.has_function('bind_textdomain_codeset')
  feature_cflags += '-DHAVE_BIND_TEXTDOMAIN_CODESET=1'
  libintl = dependency('', required: false)
else
  libintl = cc.find_library('intl', required: false)
  if libintl.found() and cc.has_function('bind_textdomain_codeset', dependencies: libintl)
    feature_cflags += '-DHAVE_BIND_TEXTDOMAIN_CODESET=1'
  endif
endif
  
functions = [
  'atexit',
  'mkdtemp',
  'setgroupent',
  'setpassent',
  'statx',
  'strptime',
]
foreach function : functions
  if cc.has_function(function)
    feature_cflags += '-DHAVE_@0@=1'.format(function.to_upper())
  endif
endforeach

headers = [
  'sys/param.h',
  'sys/stat.h',
  'sys/types.h',
  'sys/wait.h',
  'errno.h',
  'fcntl.h',
  'grp.h',
  'libintl.h',
  'limits.h',
  'locale.h',
  'malloc.h',
  'memory.h',
  'paths.h',
  'pwd.h',
  'signal.h',
  'stdarg.h',
  'stdio.h',
  'stdlib.h',
  'string.h',
  'strings.h',
  'time.h',
  'unistd.h',
]
foreach header : headers
  if cc.check_header(header)
    feature_cflags += '-DHAVE_@0@=1'.format(header.underscorify().to_upper())
  endif
endforeach

extra_cflags = []
extra_cflags_check = [
  '-Wmissing-declarations',
  '-Wmissing-noreturn',
  '-Wold-style-definition',
  '-Wredundant-decls',
  '-Wpointer-arith',
  '-Wcast-align',
  '-Winit-self',
  '-Wshadow',
  '-Wmissing-include-dirs',
  '-Wundef',
  '-Wformat',
  '-Wformat-security',
  '-Wformat-y2k',
  '-Wnested-externs',
  '-Wno-unused-parameter',
  '-Wno-declaration-after-statement',
  '-Wno-missing-field-initializers',
  '-Werror=implicit-function-declaration',
  '-Wno-error=deprecated-declarations',
]

optimization = get_option('optimization')
if get_option('debug') and optimization in ['0', 'g']
  extra_cflags_check += '-fstack-protector-strong'
  extra_cflags += [
    '-DDEBUG=1',
    '-DDEBUG_TRACE=1',
    '-DG_ENABLE_DEBUG',
  ]
elif optimization in ['3', 's']
  extra_cflags += [
    '-DNDEBUG',
    '-DG_DISABLE_CAST_CHECKS',
    '-DG_DISABLE_ASSERT',
  ]
endif

if dependency_versions.has_key('glib')
  glib_version_parts = dependency_versions['glib'].split(' ')
  glib_min_version_parts = glib_version_parts[1].split('.')
  glib_min_version_define = 'GLIB_VERSION_@0@_@1@'.format(glib_min_version_parts[0], glib_min_version_parts[1])
  extra_cflags += [
    '-DGLIB_VERSION_MIN_REQUIRED=@0@'.format(glib_min_version_define),
    '-DGLIB_VERSION_MAX_ALLOWED=@0@'.format(glib_min_version_define),
    '-DG_LOG_USE_STRUCTURED=1',
  ]
endif

version_parts = meson.project_version().split('-dev')[0].split('.')
version_short = '@0@.@1@'.format(version_parts[0], version_parts[1])

extra_cflags += [
  '-DPACKAGE="@0@"'.format(meson.project_name()),
  '-DPACKAGE_NAME="@0@"'.format(meson.project_name()),
  '-DPACKAGE_VERSION="@0@"'.format(meson.project_version()),
  '-DVERSION="@0@"'.format(meson.project_version()),
  '-DVERSION_SHORT="@0@"'.format(version_short),
  '-DPACKAGE_STRING="@0@ @1@"'.format(meson.project_name(), meson.project_version()),
  '-DPACKAGE_DATADIR="@0@"'.format(pkgdatadir),
  '-DCOPYRIGHT_YEAR="@0@"'.format(copyright_year),
  '-DPACKAGE_LOCALE_DIR="@0@"'.format(get_option('prefix') / get_option('localedir')),
  '-DPACKAGE_BUGREPORT="https://github.com/big-windowmaker/@0@/issues"'.format(meson.project_name()),
  '-DAPPLICATION_ID="@0@"'.format(application_id),
  '-DCONFIG_DIR_NAME="@0@"'.format(meson.project_name()),
  '-DGETTEXT_PACKAGE="@0@"'.format(meson.project_name()),
  '-DPREFIX="@0@"'.format(get_option('prefix')),
  '-DBINDIR="@0@"'.format(get_option('prefix') / get_option('bindir')),
  '-DDATADIR="@0@"'.format(get_option('prefix') / get_option('datadir')),
  '-DINCLUDEDIR="@0@"'.format(get_option('prefix') / get_option('includedir')),
  '-DLIBDIR="@0@"'.format(get_option('prefix') / get_option('libdir')),
  '-DLIBEXECDIR="@0@"'.format(get_option('prefix') / get_option('libexecdir')),
  '-DLOCALEDIR="@0@"'.format(get_option('prefix') / get_option('localedir')),
  '-DLOCALSTATEDIR="@0@"'.format(get_option('prefix') / get_option('localstatedir')),
  '-DSBINDIR="@0@"'.format(get_option('prefix') / get_option('sbindir')),
  '-DSYSCONFDIR="@0@"'.format(get_option('prefix') / get_option('sysconfdir')),
  '-DHAVE_XFCE_REVISION_H=1',
]

add_project_arguments(cc.get_supported_arguments(extra_cflags_check), language: 'c')
add_project_arguments(extra_cflags, language: 'c')
add_project_arguments(feature_cflags, language: 'c')

xfce_revision_h = vcs_tag(
  command: ['git', 'rev-parse', '--short', 'HEAD'],
  fallback: 'UNKNOWN',
  input: 'xfce-revision.h.in',
  output: 'xfce-revision.h',
  replace_string: '@REVISION@',
)

# the output name of the second one carries the program, as other file managers do
service_files = {
  '@0@.service.in'.format(application_id): '@0@.service'.format(application_id),
  'org.freedesktop.FileManager1.service.in': '@0@.FileManager1.service'.format(application_id),
}
foreach input, output : service_files
  configure_file(
    configuration: configuration_data({
      'bindir': get_option('prefix') / get_option('bindir'),
    }),
    input: input,
    output: output,
    install: true,
    install_dir: get_option('prefix') / get_option('datadir') / 'dbus-1' / 'services',
  )
endforeach

install_data(
  'big-wm-fileviewer-image-thumbnailer',
  install_dir: get_option('prefix') / get_option('libexecdir'),
  install_mode: 'rwxr-xr-x',
)
configure_file(
  configuration: configuration_data({
    'libexecdir': get_option('prefix') / get_option('libexecdir'),
  }),
  input: 'big-wm-fileviewer-images.thumbnailer.in',
  output: 'big-wm-fileviewer-images.thumbnailer',
  install: true,
  install_dir: get_option('prefix') / get_option('datadir') / 'thumbnailers',
)

desktop_file_validate = find_program('desktop-file-validate', required: get_option('tests'))
desktop_files = [
  'big-wm-fileviewer.desktop',
  'big-wm-fileviewer-bulk-rename.desktop',
  'big-wm-fileviewer-settings.desktop',
]
foreach file : desktop_files
  desktop_file = i18n.merge_file(
    input: '@0@.in'.format(file),
    output: file,
    po_dir: 'po',
    type: 'desktop',
    install: true,
    install_dir: get_option('prefix') / get_option('datadir') / 'applications',
  )
  if get_option('tests')
    test('validate-@0@'.format(file), desktop_file_validate, args: desktop_file)
  endif
endforeach

i18n.merge_file(
  input: 'big-wm-fileviewer.metainfo.xml.in',
  output: 'big-wm-fileviewer.metainfo.xml',
  po_dir: 'po',
  type: 'xml',
  install: true,
  install_dir: get_option('prefix') / get_option('datadir') / 'metainfo',
)

subdir('thunar-uca')
subdir('icons')
subdir('po')
subdir('thunar')
if get_option('tests')
  subdir('tests')
endif

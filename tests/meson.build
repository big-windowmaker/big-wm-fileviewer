test_bins = [
  'test-metadata-cancellation',
  'test-resolve-symlink',
]

foreach bin : test_bins
  e = executable(
    bin,
    sources: [
      '@0@.c'.format(bin),
    ],
    c_args: thunar_c_args + '-UG_DISABLE_ASSERT',
    include_directories: [
      include_directories('..'),
    ],
    dependencies: thunar_dependencies,
    link_with: libthunar,
    install: false,
  )

  test(bin, e)
endforeach

test(
  'image-thumbnailer',
  find_program('test-image-thumbnailer.sh'),
  args: files('../big-wm-fileviewer-image-thumbnailer'),
)

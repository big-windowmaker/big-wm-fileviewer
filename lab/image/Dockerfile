# Laboratory for both file managers: the GNUstep GWorkspace reference and the
# product, under Window Maker (X11) and wlmaker (Wayland). Nothing here reaches
# the desktop of the person running it: the container has its own displays.
# The product alone needs the first stage: docker build --target product.
FROM docker.io/manjarolinux/base@sha256:bbf1f1d746f28e138eea610e140d2f28cbb5b7c5da2fbff034b883527aa604e9 AS product

# [big-wm] is the signed repository of Big WindowMaker; its key is checked
# against the published fingerprint before it is trusted.
ADD https://raw.githubusercontent.com/big-windowmaker/repo/main/keys/big-wm.asc /tmp/big-wm.asc
RUN set -eux; \
    fingerprint=2F36D64F633BBA80052F48934AF5FC2961C2E4AF; \
    pacman-key --init; pacman-key --populate archlinux manjaro; \
    gpg --show-keys --with-colons /tmp/big-wm.asc | grep -q "^fpr:*${fingerprint}:"; \
    pacman-key --add /tmp/big-wm.asc; pacman-key --lsign-key "$fingerprint"; \
    sed -i '0,/^\[core\]/s||[big-wm]\nSigLevel = Required\nServer = https://github.com/big-windowmaker/repo/releases/download/$arch\n\n[core]|' /etc/pacman.conf; \
    pacman -Syu --noconfirm --needed \
      base-devel git meson ninja glib2-devel gobject-introspection xfce4-dev-tools \
      gtk3 libgudev gexiv2 libnotify pcre2 libcanberra polkit vte3 xfconf exo xfce4-panel \
      desktop-file-utils xdg-utils appstream namcap \
      libxfce4ui thunar-git tumbler gvfs thunar-archive-plugin file-roller \
      windowmaker wlmaker onestepback-gtk-theme openssh \
      xorg-server-xvfb xorg-server-xephyr xorg-xauth xorg-xprop xorg-xwininfo xorg-xrandr xorg-xwayland \
      xdotool imagemagick grim wl-clipboard xclip at-spi2-core python-atspi python-gobject python-pytest \
      ttf-dejavu ttf-liberation noto-fonts hicolor-icon-theme adwaita-icon-theme \
      gdb valgrind strace sudo; \
    pacman -Scc --noconfirm

# The base image may ship its own account with this uid.
ARG LAB_UID=1000
RUN if name=$(id -nu "$LAB_UID" 2>/dev/null); then userdel -rf "$name"; fi; \
    useradd -m -u "$LAB_UID" lab && install -d -o lab -g lab /work

# The captures and tests of the product also run in Brazilian Portuguese.
RUN localedef -i pt_BR -f UTF-8 pt_BR.UTF-8

FROM product AS both
RUN pacman -Syu --noconfirm --needed \
      gcc-objc gnustep-make gnustep-base cairo libxt libxmu libxft giflib libtiff libpng libjpeg-turbo \
      libcups libsndfile libao sqlite poppler-glib; \
    pacman -Scc --noconfirm

# GNUstep GUI libraries are not packaged by Manjaro: built from fixed commits.
ARG GUI_COMMIT=5a1bf2f91d886e95a8d609b825c3c1531e4c2200
ARG BACK_COMMIT=01062babc1432833fb304500f58574be6c1dcf88
RUN set -ex; \
    makefiles=$(gnustep-config --variable=GNUSTEP_MAKEFILES); \
    . "$makefiles/GNUstep.sh"; \
    for entry in "libs-gui $GUI_COMMIT" "libs-back $BACK_COMMIT"; do \
      set -- $entry; \
      git init -q "/usr/src/$1"; cd "/usr/src/$1"; \
      git fetch -q --depth 1 "https://github.com/gnustep/$1.git" "$2"; \
      git checkout -q FETCH_HEAD; \
      case $1 in libs-back) ./configure --enable-graphics=cairo;; *) ./configure;; esac; \
      make -j"$(nproc)" messages=no; make install; ldconfig; \
    done

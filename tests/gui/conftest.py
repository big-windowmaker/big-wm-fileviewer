"""Drives the installed File Viewer as a person does: the pointer and the keys
come from the X server, and what is shown is read from the accessibility tree.
Runs inside lab/bin/x11-session or lab/bin/wayland-session; see lab/bin/gui-tests."""

import os
import shutil
import subprocess
import time
from pathlib import Path

import gi
import pytest

gi.require_version("Atspi", "2.0")
from gi.repository import Atspi, GLib

REPOSITORY = Path(__file__).resolve().parents[2]
ROOT = Path(os.environ["FILEVIEWER_ROOT"])
PROGRAM = ROOT / "usr/bin/big-wm-fileviewer"
CHANNEL = "big-wm-fileviewer"
TIMEOUT = 8.0
WAYLAND = os.environ.get("SESSION") == "wayland"

Role = Atspi.Role
State = Atspi.StateType
LISTS = (Role.TREE_TABLE, Role.LAYERED_PANE)


def wait_for(condition, what="condition", timeout=TIMEOUT):
    """Returns the first true value of condition()."""
    end = time.monotonic() + timeout
    while True:
        try:
            value = condition()
        except (GLib.Error, IndexError):  # a widget came or went while it was read
            value = None
        if value:
            return value
        if time.monotonic() > end:
            raise AssertionError(f"timed out waiting for {what}")
        time.sleep(0.05)


def walk(node):
    if node is None:
        return
    yield node
    for index in range(node.get_child_count()):
        yield from walk(node.get_child_at_index(index))


def showing(node):
    return node.get_state_set().contains(State.SHOWING)


def xdotool(*arguments):
    subprocess.run(["xdotool", *map(str, arguments)], check=True)


class Viewer:
    """One running File Viewer and its windows."""

    def __init__(self, environment, home):
        self.environment = environment
        self.home = home
        self.process = None
        self.log = home / "viewer.log"

    # process

    def start(self, *arguments, size=(1170, 560), message=False):
        """Opens a window, and first closes the message that comes with it, if any."""
        with self.log.open("a") as log:
            self.process = subprocess.Popen(
                [PROGRAM, *arguments],
                env=self.environment,
                cwd=self.home,
                stdout=log,
                stderr=log,
            )
        wait_for(self.frames, "the window", 30)
        if message:
            self.find(Role.PUSH_BUTTON, "Close").do_action(0)
            wait_for(lambda: len(self.frames()) == 1, "the message closed")
        if WAYLAND:
            # a client only knows positions inside its window: fill the screen with it
            _, _, width, height = self.box(self.frames()[0])
            for _ in range(
                5
            ):  # the compositor takes no key before the window has the focus
                time.sleep(0.5)
                xdotool("key", "alt+F11")
                try:
                    wait_for(
                        lambda: self.box(self.frames()[0])[2:] > (width, height),
                        "the full screen",
                        2,
                    )
                    break
                except AssertionError:
                    continue
            else:
                raise AssertionError("the window does not fill the screen")
            time.sleep(0.3)
            return self
        window = self.window()
        xdotool(
            "windowmove",
            window,
            60,
            40,
            "windowsize",
            window,
            *size,
            "windowactivate",
            "--sync",
            window,
        )
        time.sleep(0.4)
        return self

    def stop(self):
        if self.process is not None and self.process.poll() is None:
            self.process.terminate()
            self.process.wait(TIMEOUT)
        wait_for(lambda: self.application() is None, "the application to leave")

    def restart(self, *arguments):
        self.stop()
        return self.start(*arguments)

    def window(self):
        found = subprocess.run(
            ["xdotool", "search", "--onlyvisible", "--class", "big-wm-fileviewer"],
            capture_output=True,
            text=True,
            check=False,
        ).stdout.split()
        return found[-1]

    def complaints(self):
        text = self.log.read_text(errors="replace") if self.log.exists() else ""
        return [
            line
            for line in text.splitlines()
            if "CRITICAL" in line or "Gtk-WARNING" in line or "assertion" in line
        ]

    # what is shown

    @staticmethod
    def application(name="big-wm-fileviewer"):
        desktop = Atspi.get_desktop(0)
        for index in range(desktop.get_child_count()):
            application = desktop.get_child_at_index(index)
            if application is not None and application.get_name() == name:
                return application
        return None

    def frames(self, name="big-wm-fileviewer"):
        application = self.application(name)
        if application is None:
            return []
        application.clear_cache()
        return [
            application.get_child_at_index(n)
            for n in range(application.get_child_count())
        ]

    def find_all(self, role=None, name=None, within=None, visible=True):
        def read():
            roots = [within] if within is not None else self.frames()
            return [
                node
                for root in roots
                for node in walk(root)
                if (role is None or node.get_role() == role)
                and (name is None or node.get_name() == name)
                and (not visible or showing(node))
            ]

        for _ in range(4):
            try:
                return read()
            except GLib.Error:  # a widget went away during the walk
                time.sleep(0.05)
        return read()

    def find(self, role=None, name=None, within=None):
        return wait_for(
            lambda: next(iter(self.find_all(role, name, within)), None),
            f"{role} {name!r}",
        )

    def title(self):
        return self.frames()[0].get_name()

    def path(self, nth=0):
        """The names in the icon path."""
        paths = self.find_all(Role.SCROLL_PANE, "Path")
        return [
            node.get_name()
            for node in self.find_all(
                Role.TOGGLE_BUTTON, within=paths[nth], visible=False
            )
        ]

    def columns(self, nth=0):
        """(folder, [names], [selected names]) for each column."""

        def read():
            view = self.find_all(Role.DIRECTORY_PANE, "Columns view")[nth]
            return [
                (table.get_name(), *self.rows(table))
                for table in self.find_all(within=view, visible=False)
                if table.get_role() in LISTS
            ]

        return wait_for(read, "the columns")

    @staticmethod
    def rows(table):
        names, selected = [], []
        for index in range(table.get_child_count()):
            row = table.get_child_at_index(index)
            if row is None:  # the rows changed while they were read
                return [], []
            cells = [
                row,
                *(row.get_child_at_index(n) for n in range(row.get_child_count())),
            ]
            name = next((cell.get_name() for cell in cells if cell.get_name()), None)
            if name is None:
                continue
            names.append(name)
            if any(cell.get_state_set().contains(State.SELECTED) for cell in cells):
                selected.append(name)
        return names, selected

    def shelf(self):
        """Names of the favorites, from left to right."""
        shelf = self.find(name="Shelf")
        tiles = self.find_all(Role.TOGGLE_BUTTON, within=shelf)
        return [
            tile.get_name()
            for tile in sorted(tiles, key=lambda tile: self.box(tile)[:2])
        ]

    # pointer and keys

    @staticmethod
    def box(node):
        extents = node.get_extents(Atspi.CoordType.SCREEN)
        return extents.x, extents.y, extents.width, extents.height

    def center(self, node):
        x, y, width, height = self.box(node)
        return x + width // 2, y + height // 2

    def tile(self, name, within="Path"):
        return self.find(Role.TOGGLE_BUTTON, name, self.find(name=within))

    def column(self, folder):
        """The files of a folder: one per line, or the compact list of the last column."""
        return wait_for(
            lambda: next(
                (
                    node
                    for node in self.find_all(name=folder)
                    if node.get_role() in LISTS
                ),
                None,
            ),
            f"the column of {folder!r}",
        )

    def file(self, folder, name):
        """The row of a file in the column of a folder."""
        table = self.column(folder)
        return wait_for(
            lambda: next(
                (
                    cell
                    for cell in self.find_all(name=name, within=table)
                    if self.box(cell)[1] >= 0
                ),
                None,
            ),
            f"{name!r} in {folder!r}",
        )

    def click(self, target, button=1, modifier=None, count=1):
        if WAYLAND and not isinstance(target, tuple) and self.act(target):
            return
        opens_menu = button == 3 or (
            not isinstance(target, tuple) and target.get_role() == Role.MENU
        )
        x, y = target if isinstance(target, tuple) else self.center(target)
        xdotool("mousemove", x, y)
        time.sleep(0.05)
        if modifier:
            xdotool("keydown", modifier)
        xdotool("click", "--repeat", count, "--delay", 60, button)
        if modifier:
            xdotool("keyup", modifier)
        # GTK takes a click right after a menu opens for the end of the one that opened it
        time.sleep(0.6 if opens_menu else 0.15)

    @staticmethod
    def press(button):
        """A button of a dialog, whose place changes while it opens."""
        button.get_action_iface().do_action(0)
        time.sleep(0.15)

    @staticmethod
    def act(target):
        """Menus and dialogs have a place on the screen that only a Wayland compositor knows."""
        if target.get_role() == Role.PAGE_TAB:
            target.get_parent().get_selection_iface().select_child(
                target.get_index_in_parent()
            )
        elif target.get_role() in (
            Role.MENU_ITEM,
            Role.CHECK_MENU_ITEM,
            Role.RADIO_MENU_ITEM,
            Role.CHECK_BOX,
        ):
            assert target.get_action_iface().do_action(0), (
                f"{target.get_name()!r} refused the click"
            )
        else:
            return False
        time.sleep(0.15)
        return True

    def point(self, place):
        if callable(place):
            place = place()
        return place if isinstance(place, tuple) else self.center(place)

    def drag(
        self,
        source,
        target,
        modifier=None,
        cancel=False,
        hover=0.3,
        button=1,
        through=(),
    ):
        """Drags to a place: a widget, a point or a function that finds one once
        the pointer has rested at each place it goes through."""
        x, y = self.point(source)
        xdotool("mousemove", x, y)
        time.sleep(0.15)
        xdotool("mousedown", button)
        time.sleep(0.15)
        if modifier:
            xdotool("keydown", modifier)
        for place in (*through, target):
            to_x, to_y = self.point(place)
            for step in range(1, 11):
                xdotool(
                    "mousemove",
                    x + (to_x - x) * step // 10,
                    y + (to_y - y) * step // 10,
                )
                time.sleep(0.03)
            self.frames()  # answers once the program has seen the drag begin
            time.sleep(hover)
            self.frames()
            x, y = to_x, to_y
        if cancel:
            xdotool("key", "Escape")
            time.sleep(0.1)
        xdotool("mouseup", button)
        if modifier:
            xdotool("keyup", modifier)
        time.sleep(0.3)

    def cell(self, nth):
        """Center of a cell of the shelf, by its place in the first row."""
        x, y, _, height = self.box(self.find(name="Shelf"))
        return x + nth * 90 + 45, y + height // 2

    def key(self, *keys):
        xdotool("key", "--delay", 40, *keys)
        time.sleep(0.15)

    def type(self, text):
        xdotool("type", "--delay", 15, text)
        time.sleep(0.15)


@pytest.hookimpl(wrapper=True)
def pytest_runtest_makereport(item, call):
    """Leaves a capture of the screen of each failure in FILEVIEWER_CAPTURES."""
    report = yield
    directory = os.environ.get("FILEVIEWER_CAPTURES")
    if directory and report.when == "call" and report.failed:
        subprocess.run(
            ["import", "-window", "root", f"{directory}/{item.name}.png"], check=False
        )
    return report


@pytest.fixture(scope="session")
def session_environment():
    home = Path(os.environ["HOME"])
    data = home / ".local/share"
    data.mkdir(parents=True, exist_ok=True)
    return dict(
        os.environ,
        XDG_DATA_DIRS=f"{ROOT}/usr/share:/usr/share",
        XDG_CONFIG_DIRS=f"{ROOT}/etc/xdg:/etc/xdg",
        LD_LIBRARY_PATH=f"{ROOT}/usr/lib",
    )


@pytest.fixture
def tree():
    """The synthetic folder of the captures, new for each test."""
    directory = Path(os.environ["HOME"]) / "Casa"
    shutil.rmtree(directory, ignore_errors=True)
    subprocess.run([REPOSITORY / "lab/bin/make-tree", directory], check=True)
    yield directory
    for folder in [directory, *directory.rglob("*")]:
        if folder.is_dir() and not folder.is_symlink():
            folder.chmod(0o755)
    shutil.rmtree(directory)


@pytest.fixture
def viewer(session_environment, tree):
    home = Path(os.environ["HOME"])
    shutil.rmtree(home / ".config/big-wm-fileviewer", ignore_errors=True)
    shutil.rmtree(home / ".local/share/Trash", ignore_errors=True)
    subprocess.run(
        ["xfconf-query", "-c", CHANNEL, "-p", "/", "-r", "-R"],
        check=False,
        stderr=subprocess.DEVNULL,
    )
    (home / "viewer.log").unlink(missing_ok=True)
    viewer = Viewer(session_environment, home)
    yield viewer
    viewer.stop()
    assert viewer.complaints() == []

"""The gestures of the File Viewer over real files."""

import os
import re
import shutil
import subprocess
import sys
import time
from contextlib import contextmanager
from pathlib import Path

import pytest
from conftest import (
    CHANNEL,
    LISTS,
    PROGRAM,
    TIMEOUT,
    WAYLAND,
    Atspi,
    Role,
    State,
    wait_for,
    xdotool,
)

HOME = Path(os.environ["HOME"])
SHELF = HOME / ".config/big-wm-fileviewer/shelf"


def selected(viewer, folder):
    return next(
        (chosen for name, _, chosen in viewer.columns() if name == folder), None
    )


def names(viewer, folder):
    return next(
        (listed for name, listed, _ in viewer.columns() if name == folder), None
    )


def compact(viewer, folder):
    """Whether the files of a folder go on to the side, and not one per line."""
    return viewer.column(folder).get_role() == Role.LAYERED_PANE


def arrange(viewer, choice):
    """Picks an entry of View > Arrange Items."""
    for name in ("View", "Arrange Items", choice):
        viewer.click(viewer.find(name=name))
        time.sleep(0.4)


def setting(name, value, kind="bool"):
    subprocess.run(
        [
            "xfconf-query",
            "-c",
            CHANNEL,
            "-p",
            f"/{name}",
            "-n",
            "-t",
            kind,
            "-s",
            str(value),
        ],
        check=True,
    )


def opener(tree):
    """Makes a program for text files the default, and returns where it writes how many it got."""
    applications = HOME / ".local/share/applications"
    applications.mkdir(parents=True, exist_ok=True)
    opened = tree.parent / "opened"
    opened.unlink(missing_ok=True)
    (applications / "reader.desktop").write_text(
        f"[Desktop Entry]\nType=Application\nName=Reader\nExec=sh -c 'echo $# >{opened}' reader %F\nMimeType=text/plain;\n"
    )
    (applications / "mimeapps.list").write_text(
        "[Default Applications]\ntext/plain=reader.desktop\n"
    )
    return opened


# columns and icon path


def test_opens_the_folder_of_the_command_line(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    wait_for(
        lambda: viewer.path()[-4:] == ["Casa", "Projetos", "BigWM", "Ícones"],
        "the path",
    )
    wait_for(lambda: selected(viewer, "BigWM") == ["Ícones"], "the ancestors selected")
    assert selected(viewer, "Projetos") == ["BigWM"]
    assert names(viewer, "Ícones") == [
        "clip.ppm",
        "dock.ppm",
        "gaveta.ppm",
        "janela.ppm",
        "menu.ppm",
    ]
    assert selected(viewer, "Ícones") == []


def test_quick_change_of_folder_shows_only_the_last(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(1700, 600))
    names_folder = viewer.file("BigWM", "Nomes difíceis")
    themes = viewer.center(viewer.file("BigWM", "Temas"))
    viewer.click(names_folder)
    viewer.click(themes)
    wait_for(
        lambda: viewer.path()[-2:] == ["BigWM", "Temas"], "the last folder in the path"
    )
    time.sleep(0.5)
    assert [column[0] for column in viewer.columns()][-2:] == ["BigWM", "Temas"]
    assert selected(viewer, "BigWM") == ["Temas"]
    assert names(viewer, "Temas") == ["Escuro.style", "OPENSTEP.style"]
    assert viewer.title().startswith("Temas")


def test_a_file_ends_the_path_and_several_are_counted(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    wait_for(
        lambda: viewer.path()[-2:] == ["Ícones", "dock.ppm"], "the file in the path"
    )
    viewer.click(viewer.file("Ícones", "menu.ppm"), modifier="ctrl")
    wait_for(
        lambda: viewer.path()[-2:] == ["Ícones", "2 items"], "the count in the path"
    )
    viewer.click(viewer.tile("Ícones"))
    wait_for(lambda: viewer.path()[-1] == "Ícones", "the folder without a selection")
    assert selected(viewer, "Ícones") == []


def test_path_goes_back_to_an_ancestor(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    viewer.click(viewer.tile("Projetos"))
    wait_for(lambda: viewer.path()[-1] == "Projetos", "the ancestor")
    assert [column[0] for column in viewer.columns()][-1] == "Projetos"
    viewer.key("alt+Left")
    wait_for(lambda: viewer.path()[-1] == "Ícones", "the folder before")


def test_arrows_walk_the_columns(viewer, tree):
    viewer.start(tree / "Projetos")
    viewer.click(viewer.file("Projetos", "BigWM"))
    viewer.key("Right")
    wait_for(lambda: selected(viewer, "BigWM") == ["Ícones"], "the first folder")
    viewer.key("Down", "Down")
    wait_for(lambda: viewer.path()[-1] == "Temas", "the folder two rows below")
    viewer.key("Right")
    wait_for(lambda: viewer.path()[-1] == "Escuro.style", "a file of it")
    viewer.key("Left", "Left")
    wait_for(lambda: viewer.path()[-1] == "BigWM", "the way back")
    assert selected(viewer, "BigWM") == []


def test_only_the_last_column_goes_on_to_the_side(viewer, tree):
    for folder in (tree / "Projetos", tree / "Projetos/Muitos"):
        folder.mkdir(exist_ok=True)
        for n in range(60):
            (folder / f"nota-{n:02}.txt").touch()
    viewer.start(tree / "Projetos/Muitos", size=(1400, 600))

    def places(folder, count):
        return [
            viewer.box(viewer.file(folder, f"nota-{n:02}.txt"))[:2]
            for n in range(count)
        ]

    last = places("Muitos", 18)
    assert compact(viewer, "Muitos")
    assert len({x for x, _ in last}) > 1
    assert last == sorted(last)
    assert len({x for x, _ in places("Projetos", 6)}) == 1

    viewer.click(viewer.file("Muitos", "nota-00.txt"))
    viewer.key("Right")
    beside = next(n for n, place in enumerate(last) if place[0] > last[0][0])
    assert selected(viewer, "Muitos") == [f"nota-{beside:02}.txt"]
    viewer.key("Left", "Down")
    assert selected(viewer, "Muitos") == ["nota-01.txt"]
    viewer.key("End")
    wait_for(lambda: selected(viewer, "Muitos") == ["nota-59.txt"], "the last file")
    viewer.file("Muitos", "nota-59.txt")  # in view


def test_a_scrolled_list_tells_what_is_under_the_pointer(viewer, tree):
    folder = tree / "Muitos"
    folder.mkdir()
    for n in range(400):
        (folder / f"nota-{n:03}.txt").touch()
    viewer.start(folder, size=(900, 550))
    viewer.click(viewer.file("Muitos", "nota-000.txt"))
    viewer.key("End")
    last = viewer.file("Muitos", "nota-399.txt")
    # what a screen reader asks for the file under the pointer
    pointed = (
        viewer.column("Muitos")
        .get_component_iface()
        .get_accessible_at_point(*viewer.center(last), Atspi.CoordType.SCREEN)
    )
    assert pointed is not None and pointed.get_name() == "nota-399.txt"
    # a click after a scroll takes the file that is there
    viewer.click(viewer.file("Muitos", "nota-390.txt"))
    wait_for(lambda: selected(viewer, "Muitos") == ["nota-390.txt"], "the file clicked")


def test_a_double_click_in_the_last_column_opens_the_file_once(viewer, tree):
    opened = opener(tree)
    viewer.start(tree / "Projetos", size=(1400, 600))
    viewer.click(viewer.file("Projetos", "BigWM"), count=2)
    wait_for(lambda: viewer.path()[-1] == "BigWM", "the folder in a column")
    assert len(viewer.frames()) == 1
    viewer.click(viewer.file("BigWM", "LEIAME.txt"), count=2)
    wait_for(lambda: opened.exists() and opened.read_text(), "the file opened")
    assert opened.read_text() == "1\n"


def test_typed_letters_find_a_name_and_f2_changes_it(viewer, tree):
    viewer.start(tree / "Projetos")
    viewer.key("Right", "Right")
    wait_for(
        lambda: viewer.path()[-1] == "Ícones", "the first folder of the first folder"
    )
    viewer.type("te")
    wait_for(lambda: viewer.path()[-1] == "Temas", "the folder with these letters")
    viewer.type("ic")
    wait_for(lambda: viewer.path()[-1] == "Ícones", "the folder without its accent")
    viewer.type("te")
    wait_for(lambda: viewer.path()[-1] == "Temas", "the folder of the new letters")
    viewer.key("F2")
    wait_for(lambda: len(viewer.frames()) == 2, "the question for a name")
    viewer.key("ctrl+a")
    viewer.type("Estilos")
    viewer.key("Return")
    wait_for(
        lambda: selected(viewer, "BigWM") == ["Estilos"], "the new name in its column"
    )
    assert (tree / "Projetos/BigWM/Estilos/OPENSTEP.style").is_file()


def test_history_returns_to_the_folders_seen(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(1600, 600))
    viewer.click(viewer.file("BigWM", "Temas"))
    wait_for(lambda: viewer.path()[-1] == "Temas", "the second folder")
    viewer.click(viewer.tile("Casa"))
    wait_for(lambda: viewer.path()[-1] == "Casa", "the third folder")
    for name, last in (
        ("alt+Left", "Temas"),
        ("alt+Left", "Ícones"),
        ("alt+Right", "Temas"),
    ):
        viewer.key(name)
        wait_for(lambda last=last: viewer.path()[-1] == last, f"{last} after {name}")
    assert selected(viewer, "BigWM") == ["Temas"]


def test_menu_of_the_path_belongs_to_its_icon(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    viewer.click(viewer.tile("Projetos"), button=3)
    viewer.click(viewer.find(Role.MENU_ITEM, "Open as Root of a new Window"))
    wait_for(lambda: frame(viewer, "Projetos"), "a window of the folder of the icon")


def test_a_link_cycle_and_a_broken_link_are_listed_once(viewer, tree):
    viewer.start(tree)
    assert "Quebrado" in names(viewer, "Casa")
    viewer.click(viewer.file("Casa", "Quebrado"))
    wait_for(lambda: viewer.path()[-1] == "Quebrado", "the broken link")
    viewer.click(viewer.file("Casa", "Projetos"))
    for _ in range(3):
        viewer.click(viewer.file(viewer.path()[-1], "Ciclo"))
        wait_for(lambda: viewer.path()[-1] == "Ciclo", "the link")
    assert viewer.process.poll() is None


def test_hidden_files_follow_the_setting(viewer, tree):
    viewer.start(tree / "Projetos/BigWM")
    assert ".oculto" not in names(viewer, "BigWM")
    viewer.key("ctrl+h")
    wait_for(
        lambda: {".oculto", ".pasta-oculta"} <= set(names(viewer, "BigWM")),
        "the hidden files",
    )
    viewer.key("ctrl+h")
    wait_for(lambda: ".oculto" not in names(viewer, "BigWM"), "them hidden again")


def test_sorting_keeps_the_folder_and_the_selection(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    arrange(viewer, "Descending")
    wait_for(
        lambda: (
            names(viewer, "Ícones")
            == ["menu.ppm", "janela.ppm", "gaveta.ppm", "dock.ppm", "clip.ppm"]
        ),
        "the new order",
    )
    time.sleep(0.5)
    assert viewer.path()[-4:] == ["Projetos", "BigWM", "Ícones", "dock.ppm"]
    assert names(viewer, "BigWM")[-1] == "LEIAME.txt" and selected(viewer, "BigWM") == [
        "Ícones"
    ]


def test_each_folder_keeps_its_own_order(viewer, tree):
    setting("misc-directory-specific-settings", "true")
    viewer.start(tree / "Projetos/BigWM/Ícones")
    arrange(viewer, "Descending")
    wait_for(lambda: names(viewer, "Ícones")[0] == "menu.ppm", "the new order")
    viewer.click(viewer.file("BigWM", "Temas"))
    wait_for(
        lambda: names(viewer, "Temas") == ["Escuro.style", "OPENSTEP.style"],
        "the usual order",
    )
    viewer.click(viewer.file("BigWM", "Ícones"))
    wait_for(
        lambda: (names(viewer, "Ícones") or [""])[0] == "menu.ppm",
        "the order of the first folder",
    )
    viewer.click(viewer.file("Projetos", "BigWM"))
    wait_for(lambda: viewer.path()[-1] == "BigWM", "the folder above")
    arrange(viewer, "Folders First")
    wait_for(
        lambda: names(viewer, "BigWM")[:2] == ["Ícones", "LEIAME.txt"],
        "the file among the folders",
    )
    assert viewer.path()[-1] == "BigWM"


def test_cleared_settings_of_a_folder_can_be_set_again(viewer, tree):
    setting("misc-directory-specific-settings", "true")
    viewer.start(tree / "Projetos/BigWM/Ícones")
    height = viewer.box(viewer.file("Ícones", "dock.ppm"))[3]
    for _ in range(2):
        arrange(viewer, "Descending")
        wait_for(lambda: names(viewer, "Ícones")[0] == "menu.ppm", "the new order")
        viewer.key("ctrl+plus", "ctrl+plus")
        wait_for(
            lambda: viewer.box(viewer.file("Ícones", "dock.ppm"))[3] > height,
            "larger rows",
        )
        viewer.click(viewer.find(Role.MENU, "View"))
        viewer.click(viewer.find(Role.MENU_ITEM, "Clear Saved Folder View Settings"))
        wait_for(lambda: names(viewer, "Ícones")[0] == "clip.ppm", "the usual order")
        assert viewer.box(viewer.file("Ícones", "dock.ppm"))[3] == height


def test_zoom_changes_all_the_columns(viewer, tree):
    viewer.start(tree / "Projetos/BigWM")

    def heights():
        return [
            viewer.box(viewer.file(*row))[3]
            for row in (("Projetos", "BigWM"), ("BigWM", "Temas"))
        ]

    before = heights()
    viewer.key("ctrl+plus", "ctrl+plus")
    wait_for(
        lambda: all(now > then for now, then in zip(heights(), before, strict=True)),
        "larger rows",
    )
    viewer.key("ctrl+0")
    wait_for(lambda: heights() == before, "the usual rows")


def test_terminal_follows_the_folder_and_leads_it(viewer, tree):
    folder = tree / "Projetos/BigWM"
    # what a shell with VTE support prints at each prompt
    (HOME / "prompt").write_text(
        r"""PROMPT_COMMAND='printf "\033]7;file://%s\007" "$PWD"'"""
    )
    viewer.start(folder, size=(900, 650))
    viewer.key("F4")
    terminal = viewer.find(Role.TERMINAL)
    wait_for(lambda: terminal.get_state_set().contains(State.FOCUSED), "the keys")
    viewer.type("touch zero")
    viewer.key("Return")
    wait_for((folder / "zero").is_file, "the shell without a click")

    def run(command):
        viewer.click(terminal)
        viewer.type(command)
        viewer.key("Return")

    run(". $HOME/prompt")
    run("touch um")
    wait_for((folder / "um").is_file, "the shell in the folder")
    _, y, _, height = viewer.box(viewer.column("BigWM"))
    assert height > 100 and y + height <= viewer.box(terminal)[1]

    viewer.click(viewer.file("BigWM", "Temas"))
    time.sleep(0.5)
    run("touch dois")
    wait_for((folder / "Temas/dois").is_file, "the shell in the other folder")
    run("cd ../Vazia")
    wait_for(lambda: viewer.path()[-1] == "Vazia", "the window in the folder")

    viewer.key("F4")
    wait_for(lambda: not viewer.find_all(Role.TERMINAL), "the terminal closed")


def test_terminal_has_the_whole_width_and_keeps_its_height(viewer, tree):
    for number in range(200):
        (tree / f"Projetos/{number:03}.txt").touch()
    viewer.start(tree / "Projetos", size=(1300, 700))
    viewer.key("F4")

    def terminal():
        return viewer.box(viewer.find(Role.TERMINAL))

    time.sleep(0.5)
    left, top, width, height = terminal()
    _, preview, _, preview_height = viewer.box(viewer.find(name="Preview"))
    assert width > viewer.box(viewer.frames()[0])[2] - 10
    assert preview + preview_height <= top

    # each end of the divider moves it
    for grip, step in ((top - 3, -70), (top - 70 - 9, -50)):
        viewer.drag((left + width // 4, grip), (left + width // 4, grip + step))
    assert abs(terminal()[3] - height - 120) <= 4

    viewer.key("F4")
    wait_for(lambda: not viewer.find_all(Role.TERMINAL), "the terminal closed")
    viewer.key("F4")
    assert abs(terminal()[3] - height - 120) <= 4
    if not WAYLAND:  # the window opens there before the compositor gives it the screen
        viewer.stop()
        viewer.start(tree / "Projetos", size=(1300, 700))
        assert abs(terminal()[3] - height - 120) <= 4


def test_each_tab_and_pane_has_its_own_terminal(viewer, tree):
    viewer.start(tree / "Projetos", size=(1300, 700))
    viewer.key("F4")

    def shell():
        return Atspi.Text.get_text(viewer.find(Role.TERMINAL), 0, -1)

    def mark(word):
        viewer.find(Role.TERMINAL)
        time.sleep(0.5)
        viewer.type(f"echo {word}")
        wait_for(lambda: word in shell(), f"the shell with {word}")

    mark("primeira")
    viewer.click(viewer.column("Projetos"))
    viewer.key("ctrl+t")
    wait_for(lambda: "primeira" not in shell(), "the shell of the new tab")
    viewer.key("ctrl+w")
    wait_for(lambda: "primeira" in shell(), "the shell of the first tab")
    viewer.click(viewer.column("Projetos"))
    viewer.key("F3")
    wait_for(lambda: len(viewer.find_all(Role.SCROLL_PANE, "Path")) == 2, "two panes")
    assert len(viewer.find_all(Role.TERMINAL)) == 1
    viewer.key("F3")
    wait_for(lambda: len(viewer.find_all(Role.SCROLL_PANE, "Path")) == 1, "one pane")
    assert len(viewer.find_all(Role.TERMINAL)) == 1


@pytest.mark.skipif(
    WAYLAND,
    reason="the X11 backend of the nested wlmaker drops the side buttons of the mouse",
)
def test_side_buttons_of_the_mouse_go_back_and_forward(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(1400, 600))
    viewer.click(viewer.file("BigWM", "Temas"))
    wait_for(lambda: viewer.path()[-1] == "Temas", "the second folder")
    x, y, width, height = viewer.box(viewer.column("BigWM"))
    viewer.click((x + width // 2, y + height - 20), button=8)
    wait_for(lambda: viewer.path()[-1] == "Ícones", "the folder before")
    viewer.click(viewer.file("Casa", "Documentos"), button=9)
    wait_for(lambda: viewer.path()[-1] == "Temas", "the folder after")


def test_menu_of_a_file_in_the_path_is_the_menu_of_the_file(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    viewer.click(viewer.tile("dock.ppm"), button=3)
    viewer.find(Role.MENU_ITEM, "Rename...")
    assert not viewer.find_all(Role.MENU_ITEM, "Create Folder...")


def clipboard():
    command = (
        ["wl-paste", "-n"] if WAYLAND else ["xclip", "-selection", "clipboard", "-o"]
    )
    return subprocess.run(
        command, capture_output=True, text=True, check=False, timeout=TIMEOUT
    ).stdout


def icon(viewer, folder, name):
    """Where the last column takes a click for the file, whose cell is wider than it."""
    x, y, _, height = viewer.box(viewer.file(folder, name))
    return x + 10, y + height // 2


def test_menu_copies_where_a_file_is(viewer, tree):
    folder = tree / "Projetos/BigWM/Nomes difíceis"
    viewer.start(folder)
    viewer.click(icon(viewer, "Nomes difíceis", "com espaço.txt"))
    viewer.click(icon(viewer, "Nomes difíceis", "com espaço.txt"), button=3)
    viewer.click(viewer.find(Role.MENU_ITEM, "Copy Location"))
    wait_for(lambda: clipboard() == str(folder), "the folder of the file")
    viewer.click(icon(viewer, "Nomes difíceis", "com espaço.txt"))
    viewer.key("ctrl+a")
    viewer.click(icon(viewer, "Nomes difíceis", "com espaço.txt"), button=3)
    viewer.click(viewer.find(Role.MENU_ITEM, "Copy Full Path"))
    wait_for(
        lambda: sorted(clipboard().splitlines()) == sorted(map(str, folder.iterdir())),
        "the paths of all the files",
    )


def test_menu_duplicates_and_puts_on_the_shelf(viewer, tree):
    folder = tree / "Projetos/BigWM/Temas"
    viewer.start(folder)
    before = set(os.listdir(folder))
    viewer.click(icon(viewer, "Temas", "Escuro.style"), button=3)
    viewer.click(viewer.find(Role.MENU_ITEM, "Duplicate"))
    wait_for(lambda: len(set(os.listdir(folder)) - before) == 1, "the duplicate")
    viewer.click(icon(viewer, "Temas", "OPENSTEP.style"), button=3)
    viewer.click(viewer.find(Role.MENU_ITEM, "Add to Shelf"))
    wait_for(lambda: "OPENSTEP.style" in viewer.shelf(), "the favorite")


def test_menu_opens_a_folder_beside_the_current_one(viewer, tree):
    viewer.start(tree / "Projetos/BigWM", size=(1300, 600))
    viewer.click(viewer.file("BigWM", "LEIAME.txt"))
    viewer.click(viewer.file("BigWM", "LEIAME.txt"), button=3)
    viewer.find(Role.MENU_ITEM, "Copy Full Path")
    assert not viewer.find_all(Role.MENU_ITEM, "Open in Split View")
    viewer.key("Escape")
    # the first one opens the other pane, and the second one finds it open
    for name in ("Temas", "Vazia"):
        viewer.click(viewer.file("BigWM", name))
        wait_for(lambda name=name: viewer.path(0)[-1] == name, "the folder clicked")
        viewer.click(viewer.file("BigWM", name), button=3)
        viewer.click(viewer.find(Role.MENU_ITEM, "Open in Split View"))
        wait_for(
            lambda name=name: viewer.path(1)[-1] == name, "the folder in the other pane"
        )
        assert viewer.path(0)[-1] == name


def test_custom_action_has_a_name_in_the_language_of_the_session(viewer, tree):
    viewer.environment = dict(viewer.environment, LANG="pt_BR.UTF-8", LANGUAGE="pt_BR")
    viewer.start(tree / "Projetos/BigWM")
    viewer.click(viewer.file("BigWM", "Temas"), button=3)
    viewer.find(Role.MENU_ITEM, "Abrir terminal aqui")


def test_a_link_can_lead_to_its_target(viewer, tree):
    setting("misc-resolve-links", "true")
    (tree / "Projetos/BigWM/Imagens").symlink_to(tree / "Imagens")
    viewer.start(tree / "Projetos/BigWM", size=(1700, 600))
    viewer.click(viewer.file("Casa", "Atalho"))
    wait_for(
        lambda: viewer.path()[-3:] == ["Casa", "Projetos", "BigWM"],
        "the target of the link",
    )
    assert selected(viewer, "Casa") == ["Projetos"]
    # this one closes the column that has it
    viewer.click(viewer.file("BigWM", "Imagens"))
    wait_for(
        lambda: viewer.path()[-2:] == ["Casa", "Imagens"],
        "the target in another folder",
    )
    assert viewer.process.poll() is None


# shelf


def test_favorite_survives_a_restart_and_opens(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    assert viewer.shelf() == [HOME.name]
    viewer.key("ctrl+shift+d")
    wait_for(lambda: viewer.shelf() == [HOME.name, "Ícones"], "the favorite")
    viewer.restart(tree)
    assert viewer.shelf() == [HOME.name, "Ícones"]
    viewer.click(viewer.tile("Ícones", "Shelf"))
    wait_for(lambda: viewer.path()[-1] == "Ícones", "the favorite open")
    assert selected(viewer, "BigWM") == ["Ícones"]


def test_favorites_are_placed_moved_and_removed_by_dragging(viewer, tree):
    viewer.start(tree / "Projetos/BigWM")
    viewer.drag(viewer.file("BigWM", "Temas"), viewer.cell(2))
    wait_for(lambda: viewer.shelf() == [HOME.name, "Temas"], "the dropped folder")
    viewer.drag(viewer.tile("BigWM"), viewer.cell(1))
    wait_for(
        lambda: viewer.shelf() == [HOME.name, "BigWM", "Temas"],
        "the folder of the path",
    )
    viewer.drag(viewer.tile("Temas", "Shelf"), viewer.cell(5))
    wait_for(
        lambda: (
            abs(viewer.center(viewer.tile("Temas", "Shelf"))[0] - viewer.cell(5)[0]) < 3
        ),
        "the new place",
    )
    viewer.restart(tree)
    assert viewer.shelf() == [HOME.name, "BigWM", "Temas"]
    assert abs(viewer.center(viewer.tile("Temas", "Shelf"))[0] - viewer.cell(5)[0]) < 3

    if WAYLAND:  # there a drop on nothing and a cancelled drag look the same, and keep the favorite
        viewer.drag(
            viewer.tile("Temas", "Shelf"), viewer.center(viewer.find(Role.MENU, "Help"))
        )
        assert viewer.shelf() == [HOME.name, "BigWM", "Temas"]
        viewer.click(viewer.tile("Temas", "Shelf"), button=3)
        viewer.click(viewer.find(Role.MENU_ITEM, "Remove from Shelf"))
    else:
        viewer.drag(viewer.tile("Temas", "Shelf"), (1800, 1000))
    wait_for(lambda: viewer.shelf() == [HOME.name, "BigWM"], "the favorite removed")
    assert (tree / "Projetos/BigWM/Temas/OPENSTEP.style").is_file()


def test_files_dropped_on_a_favorite_folder_move_there(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Temas")
    viewer.key("ctrl+shift+d")
    viewer.click(viewer.file("BigWM", "Ícones"))
    source, target = (
        tree / "Projetos/BigWM/Ícones/dock.ppm",
        tree / "Projetos/BigWM/Temas/dock.ppm",
    )
    content = source.read_bytes()
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    if not WAYLAND:  # wlmaker keeps the Escape
        viewer.drag(
            viewer.file("Ícones", "dock.ppm"),
            viewer.tile("Temas", "Shelf"),
            cancel=True,
        )
        assert source.is_file() and not target.exists()
    viewer.drag(viewer.file("Ícones", "dock.ppm"), viewer.tile("Temas", "Shelf"))
    wait_for(lambda: target.is_file() and not source.exists(), "the file moved")
    assert target.read_bytes() == content
    assert viewer.shelf() == [HOME.name, "Temas"]


def test_favorite_removed_by_keyboard_keeps_the_folder(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Temas")
    viewer.key("ctrl+shift+d")
    viewer.tile("Temas", "Shelf").get_component_iface().grab_focus()
    viewer.key("Delete")
    wait_for(lambda: viewer.shelf() == [HOME.name], "the favorite removed")
    assert (tree / "Projetos/BigWM/Temas").is_dir()


def test_missing_favorite_is_kept(viewer, tree):
    folder = tree / "Projetos/BigWM/Temas"
    viewer.start(folder)
    viewer.key("ctrl+shift+d")
    wait_for(SHELF.exists, "the saved shelf")
    viewer.stop()
    folder.rename(tree / "Movida")
    viewer.start(tree)
    wait_for(lambda: viewer.shelf() == [HOME.name, "Temas"], "the unavailable favorite")
    (tree / "Movida").rename(folder)
    viewer.click(viewer.tile("Temas", "Shelf"))
    wait_for(lambda: viewer.path()[-1] == "Temas", "the favorite found again")


def test_delete_on_an_ancestor_or_a_favorite_spares_the_selected_file(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Temas")
    viewer.key("ctrl+shift+d")
    viewer.click(viewer.file("Temas", "Escuro.style"))
    for tile in (viewer.tile("Projetos"), viewer.tile("Temas", "Shelf")):
        tile.get_component_iface().grab_focus()
        viewer.key("shift+Delete")
    viewer.key("Delete")
    wait_for(lambda: viewer.shelf() == [], "only the favorites removed")
    time.sleep(0.5)
    assert (tree / "Projetos/BigWM/Temas/Escuro.style").is_file()


def test_a_favorite_file_is_shown_and_a_double_click_opens_it(viewer, tree):
    opened = opener(tree)
    viewer.start(tree / "Projetos/BigWM")
    viewer.click(viewer.file("BigWM", "LEIAME.txt"))
    viewer.key("ctrl+shift+d")
    wait_for(lambda: viewer.shelf() == [HOME.name, "LEIAME.txt"], "the favorite")
    viewer.click(viewer.tile("Projetos"))
    viewer.click(viewer.tile("LEIAME.txt", "Shelf"))
    wait_for(
        lambda: viewer.path()[-2:] == ["BigWM", "LEIAME.txt"], "the file in its folder"
    )
    time.sleep(0.5)
    viewer.click(viewer.tile("LEIAME.txt", "Shelf"), count=2)
    wait_for(lambda: opened.exists() and opened.read_text() == "1\n", "the file opened")


def test_a_shelf_that_cannot_be_read_is_not_replaced(viewer, tree):
    viewer.start(tree)
    viewer.key("ctrl+shift+d")
    wait_for(SHELF.exists, "the saved shelf")
    viewer.stop()
    saved = SHELF.read_text()
    SHELF.chmod(0)
    viewer.start(tree / "Projetos", message=True)
    viewer.key("ctrl+shift+d")
    wait_for(lambda: viewer.shelf() == ["Projetos"], "a favorite for this time")
    viewer.stop()
    SHELF.chmod(0o600)
    assert SHELF.read_text() == saved


SOURCE = """
import sys
import gi
gi.require_version("Gdk", "3.0")
gi.require_version("Gtk", "3.0")
from gi.repository import Gdk, Gtk
window = Gtk.Window(title="Source")
button = Gtk.Button(label="Drag")
button.drag_source_set(Gdk.ModifierType.BUTTON1_MASK, [], Gdk.DragAction.COPY)
button.drag_source_add_uri_targets()
if len(sys.argv) > 1:
    button.connect("drag-data-get", lambda _, context, data, *time: data.set_uris(sys.argv[1:]))
window.add(button)
window.show_all()
Gtk.main()
"""


@contextmanager
def source(viewer, *uris):
    """Another program, which files can be dragged from: gives the place to press."""
    other = subprocess.Popen(["python3", "-c", SOURCE, *uris], env=viewer.environment)
    try:
        window = wait_for(
            lambda: subprocess.run(
                ["xdotool", "search", "--onlyvisible", "--name", "^Source$"],
                capture_output=True,
                text=True,
                check=False,
            ).stdout.split(),
            "the source",
        )[-1]
        xdotool("windowmove", window, 1200, 100, "windowsize", window, 200, 100)
        time.sleep(0.4)
        yield 1300, 150
    finally:
        other.terminate()
        other.wait()


@pytest.mark.skipif(WAYLAND, reason="needs a window at a known place")
def test_a_drag_without_files_is_refused(viewer, tree):
    viewer.start(tree)
    favorites = viewer.shelf()
    with source(viewer) as start:
        for place in (
            viewer.cell(2),
            viewer.tile("Casa"),
            viewer.file("Casa", "Projetos"),
        ):
            viewer.drag(start, place)
    assert viewer.shelf() == favorites


@pytest.mark.skipif(WAYLAND, reason="needs a window at a known place")
def test_a_drop_from_another_program_ends_the_wait_of_the_columns(viewer, tree):
    viewer.start(tree, size=(1100, 600))
    with source(viewer, (tree / "Documentos/Relatórios/anual.txt").as_uri()) as start:
        viewer.drag(
            start,
            lambda: viewer.file("Imagens", "foto.ppm"),
            hover=2,
            through=[viewer.file("Casa", "Imagens")],
        )
        wait_for((tree / "Imagens/anual.txt").is_file, "the copy")
        wait_for(lambda: compact(viewer, "Imagens"), "the last column in a list")
    assert not compact(viewer, "Casa")


# files


def test_copy_drop_on_another_column(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    # selecting the file moves the columns, so it comes before the drag
    viewer.click(viewer.file("Ícones", "clip.ppm"))
    source, target = viewer.file("Ícones", "clip.ppm"), viewer.file("BigWM", "Vazia")
    if WAYLAND:  # keys pressed during a drag stay with wlmaker; the right button asks
        viewer.drag(source, target, button=3)
        viewer.click(viewer.find(Role.MENU_ITEM, "Copy Here"))
    else:
        viewer.drag(source, target, modifier="ctrl", hover=0.1)
    copy = tree / "Projetos/BigWM/Vazia/clip.ppm"
    wait_for(copy.is_file, "the copy")
    assert (tree / "Projetos/BigWM/Ícones/clip.ppm").read_bytes() == copy.read_bytes()


def test_a_drag_goes_on_when_its_column_closes(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(1700, 600))
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    # over the folder until it opens, which closes the column of the file
    viewer.drag(
        viewer.file("Ícones", "dock.ppm"), viewer.file("Casa", "Imagens"), hover=2
    )
    wait_for((tree / "Imagens/dock.ppm").is_file, "the file moved")
    assert not (tree / "Projetos/BigWM/Ícones/dock.ppm").exists()
    # and stays open after the drop
    wait_for(
        lambda: viewer.columns()[-1][:2] == ("Imagens", ["dock.ppm", "foto.ppm"]),
        "the folder with the file",
    )
    assert selected(viewer, "Casa") == ["Imagens"]


def test_columns_stay_below_a_drag_that_opens_a_folder(viewer, tree):
    # narrow: a selected file scrolls the columns to show the empty one after it
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(970, 600))
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    viewer.drag(
        viewer.file("Ícones", "dock.ppm"), viewer.file("BigWM", "Vazia"), hover=2
    )
    wait_for((tree / "Projetos/BigWM/Vazia/dock.ppm").is_file, "the file moved")


def test_a_drag_at_the_edge_scrolls_to_the_folder_it_opened(viewer, tree):
    inner = tree / "Projetos/BigWM/Vazia/Dentro"
    (inner / "Fundo").mkdir(parents=True)
    setting("last-columns-view-column-width", 400, "int")  # few columns fit
    viewer.start(tree / "Projetos/BigWM", size=(1200, 600))

    def edge(folder):
        x, y, width, height = viewer.box(viewer.column(folder))
        return x + width - 4, y + height // 2

    viewer.drag(
        viewer.file("BigWM", "LEIAME.txt"),
        lambda: viewer.file("Dentro", "Fundo"),
        hover=2,
        through=[
            viewer.file("BigWM", "Vazia"),
            lambda: edge("BigWM"),
            lambda: viewer.file("Vazia", "Dentro"),
            lambda: edge("Vazia"),
        ],
    )
    wait_for((inner / "Fundo/LEIAME.txt").is_file, "the file moved")


def test_a_drop_on_an_open_folder_leaves_the_columns(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    viewer.drag(viewer.file("Ícones", "dock.ppm"), viewer.file("Projetos", "BigWM"))
    wait_for((tree / "Projetos/BigWM/dock.ppm").is_file, "the file moved")
    time.sleep(0.5)
    assert viewer.path()[-1] == "Ícones"


def test_path_stays_below_a_drag_that_opens_a_folder(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(1200, 600))
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    viewer.drag(viewer.file("Ícones", "dock.ppm"), viewer.tile("Projetos"), hover=2)
    wait_for((tree / "Projetos/dock.ppm").is_file, "the file moved")
    assert viewer.path()[-1] == "Projetos"


def test_a_drop_on_a_program_runs_it_with_the_file(viewer, tree):
    folder = tree / "Projetos/BigWM"
    shutil.copy("/usr/bin/gzip", folder / "compacta")
    viewer.start(folder)
    # it rests there for longer than a folder takes to open
    viewer.drag(
        viewer.file("BigWM", "LEIAME.txt"), viewer.file("BigWM", "compacta"), hover=1.5
    )
    wait_for((folder / "LEIAME.txt.gz").is_file, "the compressed file")
    assert viewer.path()[-1] == "BigWM"


def test_trash_of_the_selected_folder_and_undo(viewer, tree):
    folder = tree / "Projetos/BigWM/Temas"
    viewer.start(tree / "Projetos/BigWM")
    viewer.click(viewer.file("BigWM", "Temas"))
    viewer.key("Delete")
    wait_for(lambda: not folder.exists(), "the folder in the trash")
    assert (HOME / ".local/share/Trash/files/Temas/OPENSTEP.style").is_file()
    wait_for(lambda: viewer.path()[-1] == "BigWM", "the parent folder")
    viewer.key("ctrl+z")
    wait_for((folder / "OPENSTEP.style").is_file, "the folder back")


def test_duplicate_of_the_selected_folder_is_its_sibling(viewer, tree):
    viewer.start(tree / "Projetos/BigWM")
    viewer.click(viewer.file("BigWM", "Temas"))
    before = set(os.listdir(tree / "Projetos/BigWM"))
    viewer.click(viewer.find(Role.MENU, "Edit"))
    viewer.click(viewer.find(Role.MENU_ITEM, "Duplicate"))
    created = wait_for(
        lambda: set(os.listdir(tree / "Projetos/BigWM")) - before, "the duplicate"
    )
    assert len(created) == 1
    assert not any(path.is_dir() for path in (tree / "Projetos/BigWM/Temas").iterdir())


def test_external_rename_and_removal_leave_a_usable_window(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Temas")
    (tree / "Projetos/BigWM/Temas").rename(tree / "Projetos/BigWM/Estilos")
    wait_for(
        lambda: (
            "Estilos" in names(viewer, "BigWM")
            and "Temas" not in names(viewer, "BigWM")
        ),
        "the new name",
    )
    viewer.click(viewer.file("BigWM", "Ícones"))
    wait_for(lambda: names(viewer, "Ícones") is not None, "another folder")
    shutil.rmtree(tree / "Projetos/BigWM/Ícones")
    wait_for(lambda: "Ícones" not in viewer.path(), "the removed folder left")
    assert viewer.process.poll() is None


def test_folder_without_permission_says_so_in_its_column(viewer, tree):
    folder = tree / "Projetos/BigWM/Vazia"
    folder.chmod(0)
    viewer.start(tree / "Projetos/BigWM")
    viewer.click(viewer.file("BigWM", "Vazia"))
    table = viewer.column("Vazia")
    wait_for(lambda: table.get_description(), "the reason in the column")
    status = viewer.find(Role.STATUS_BAR)
    wait_for(
        lambda: viewer.find_all(name=table.get_description(), within=status),
        "the reason in the status bar",
    )
    viewer.click(viewer.file("BigWM", "Temas"))
    wait_for(lambda: viewer.path()[-1] == "Temas", "another folder")


def test_keys_in_a_folder_that_became_unreachable(viewer, tree):
    folder = tree / "Projetos" / "BigWM"
    viewer.start(folder)
    (tree / "Projetos").chmod(0)
    viewer.key("F5")
    time.sleep(0.5)
    viewer.key("ctrl+shift+a", "space", "Left", "Right")
    viewer.key("shift+F10")
    viewer.key("Escape")
    (tree / "Projetos").chmod(0o755)
    viewer.key("alt+Home")
    wait_for(lambda: viewer.path()[-1] != "BigWM", "the home folder")


# views, tabs and panes


def test_views_keep_the_folder_and_the_selection(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones")
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    for key in ("ctrl+1", "ctrl+2", "ctrl+3", "ctrl+4"):
        viewer.key(key)
        time.sleep(0.4)
        wait_for(
            lambda: viewer.path()[-2:] == ["Ícones", "dock.ppm"],
            f"the selection after {key}",
        )
    assert selected(viewer, "Ícones") == ["dock.ppm"]


def test_a_folder_which_fails_goes_back_to_the_view_of_the_last(viewer, tree):
    setting("last-side-pane", "THUNAR_SIDEPANE_TYPE_HIDDEN_TREE", "string")
    setting("misc-directory-specific-settings", "true")
    folder = tree / "Projetos"
    viewer.start(folder)
    viewer.key("ctrl+2")
    viewer.click(viewer.tile("Casa"))
    wait_for(lambda: viewer.columns()[-1][0] == "Casa", "the columns of the parent")
    folder.chmod(0)
    viewer.key("ctrl+l")
    viewer.type(str(folder))
    viewer.key("Return")
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Close"))
    wait_for(
        lambda: viewer.columns()[-1][0] == "Casa", "the columns of the folder before"
    )


def test_tabs_and_panes_are_independent(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(1200, 600))
    viewer.key("F3")
    wait_for(lambda: len(viewer.find_all(Role.SCROLL_PANE, "Path")) == 2, "two paths")
    assert len(viewer.find_all(name="Shelf")) == 1
    viewer.click(viewer.tile("BigWM"))
    wait_for(
        lambda: sorted((viewer.path(0)[-1], viewer.path(1)[-1])) == ["BigWM", "Ícones"],
        "one pane moved",
    )
    viewer.key("F3")
    wait_for(lambda: len(viewer.find_all(Role.SCROLL_PANE, "Path")) == 1, "one path")
    folder = viewer.path()[-1]
    viewer.key("ctrl+t")
    wait_for(
        lambda: len(viewer.find_all(Role.PAGE_TAB, visible=False)) == 2, "two tabs"
    )
    viewer.click(viewer.tile("Projetos"))
    wait_for(lambda: viewer.path()[-1] == "Projetos", "the new tab moved")
    viewer.key("ctrl+w")
    wait_for(lambda: viewer.path()[-1] == folder, "the first tab as it was")


def test_the_location_is_in_sight_and_leaves_the_keys_to_the_files(viewer, tree):
    viewer.start(tree / "Projetos")
    entry = viewer.find(Role.TEXT)
    assert Atspi.Text.get_text(entry, 0, -1).rstrip("/").endswith("/Projetos")
    assert not entry.get_state_set().contains(State.FOCUSED)
    viewer.key("ctrl+l", "Escape")
    wait_for(
        lambda: not viewer.find(Role.TEXT).get_state_set().contains(State.FOCUSED),
        "the keys back in the files",
    )
    viewer.key("ctrl+l", "ctrl+a")
    viewer.type(str(tree / "Documentos"))
    viewer.key("Return")
    wait_for(lambda: viewer.path()[-1] == "Documentos", "the typed folder")


def test_a_hidden_location_comes_for_one_use(viewer, tree):
    setting("last-location-bar", "void", "string")
    viewer.start(tree / "Projetos")
    assert not viewer.find_all(Role.TEXT)
    viewer.key("ctrl+l")
    viewer.find(Role.TEXT)
    viewer.key("Escape")
    wait_for(lambda: not viewer.find_all(Role.TEXT), "the entry closed")


@pytest.mark.skipif(WAYLAND, reason="the compositor sets the size there")
def test_location_is_typed_in_a_narrow_window(viewer, tree):
    viewer.start(tree / "Projetos", size=(900, 500))
    viewer.key("asciitilde")
    viewer.find(Role.TEXT)
    xdotool("windowsize", viewer.window(), 200, 400)
    wait_for(lambda: viewer.box(viewer.frames()[0])[2] < 500, "the narrow window")
    viewer.key("ctrl+a")
    viewer.type(str(tree / "Documentos"))
    viewer.key("Return")
    wait_for(lambda: viewer.path()[-1] == "Documentos", "the typed folder")


# file operations


def contents(folder):
    return {
        entry.name: entry.read_bytes() for entry in folder.iterdir() if entry.is_file()
    }


def test_hard_names_are_copied_trashed_and_restored(viewer, tree):
    source, target = (
        tree / "Projetos/BigWM/Nomes difíceis",
        tree / "Projetos/BigWM/Vazia",
    )
    before = contents(source)
    viewer.start(source)
    viewer.click(viewer.file("Nomes difíceis", "com espaço.txt"))
    viewer.key("ctrl+a", "ctrl+c")
    viewer.click(viewer.file("BigWM", "Vazia"))
    wait_for(lambda: viewer.path()[-1] == "Vazia", "the empty folder")
    viewer.key("ctrl+v")
    wait_for(lambda: contents(target) == before, "the copies")
    assert contents(source) == before

    viewer.click(viewer.file("Vazia", "com espaço.txt"))
    viewer.key("ctrl+a", "Delete")
    wait_for(lambda: contents(target) == {}, "the files in the trash")
    assert contents(HOME / ".local/share/Trash/files") == before
    viewer.key("ctrl+z")
    wait_for(lambda: contents(target) == before, "the files restored")


@pytest.mark.parametrize("operation, answer", [("copy", "Skip"), ("cut", "Close")])
def test_a_file_that_is_gone_is_named_when_pasted(viewer, tree, operation, answer):
    folder = tree / "Projetos/BigWM/Vazia"
    viewer.start(folder)
    # The viewer forgets its own files when they go: this list is from elsewhere.
    subprocess.run(
        (["wl-copy"] if WAYLAND else ["xclip", "-selection", "clipboard"])
        + ["-t", "x-special/gnome-copied-files"],
        input=f"{operation}\n{(tree / 'Sumiu.txt').as_uri()}".encode(),
        env=viewer.environment,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=True,
        timeout=10,
    )
    viewer.key("ctrl+v")
    button = viewer.find(Role.PUSH_BUTTON, answer)
    assert any("Sumiu.txt" in label.get_name() for label in viewer.find_all(Role.LABEL))
    viewer.press(button)
    assert os.listdir(folder) == []


def test_undo_waits_for_the_message_of_the_other_window(viewer, tree):
    folder = tree / "Projetos/BigWM"
    (folder / "Vazia/clip.ppm").write_bytes(b"mine")
    viewer.start(folder)
    viewer.click(viewer.file("BigWM", "LEIAME.txt"))
    viewer.key("Delete")
    wait_for(lambda: not (folder / "LEIAME.txt").exists(), "the file in the trash")
    viewer.click(viewer.file("BigWM", "Ícones"))
    viewer.click(viewer.file("Ícones", "clip.ppm"))
    viewer.key("ctrl+c")
    viewer.click(viewer.file("BigWM", "Vazia"))
    wait_for(lambda: viewer.path()[-1] == "Vazia", "the other folder")
    viewer.key("ctrl+v")
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Replace"))
    wait_for(lambda: contents(folder / "Vazia") != {"clip.ppm": b"mine"}, "the copy")
    wait_for(lambda: len(viewer.frames()) == 1, "the question closed")

    viewer.key("ctrl+z")
    close = viewer.find(Role.PUSH_BUTTON, "Close")
    before = len(viewer.frames())
    subprocess.run(
        [PROGRAM, tree / "Imagens"], env=viewer.environment, check=True, timeout=10
    )
    wait_for(lambda: len(viewer.frames()) == before + 1, "the second window")
    time.sleep(0.5)
    viewer.key("ctrl+z")
    time.sleep(1)
    assert not (folder / "LEIAME.txt").exists()
    viewer.press(close)
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Delete"))
    wait_for(lambda: contents(folder / "Vazia") == {}, "the copy undone")
    viewer.key("ctrl+z")
    wait_for((folder / "LEIAME.txt").is_file, "the file restored")


def test_a_window_opens_while_undo_shows_a_message(viewer, tree):
    viewer.start(tree)
    viewer.key("ctrl+z")
    close = viewer.find(Role.PUSH_BUTTON, "Close")
    before = len(viewer.frames())
    subprocess.run(
        [PROGRAM, tree / "Projetos"], env=viewer.environment, check=True, timeout=10
    )
    wait_for(lambda: len(viewer.frames()) == before + 1, "the second window")
    viewer.press(close)


def test_a_collision_asks_before_replacing(viewer, tree):
    folder = tree / "Projetos/BigWM"
    (folder / "Vazia/clip.ppm").write_bytes(b"mine")
    original = (folder / "Ícones/clip.ppm").read_bytes()
    viewer.start(folder / "Ícones")

    def paste_and_answer(answer):
        viewer.click(viewer.file("BigWM", "Ícones"))
        viewer.click(viewer.file("Ícones", "clip.ppm"))
        viewer.key("ctrl+c")
        viewer.click(viewer.file("BigWM", "Vazia"))
        wait_for(lambda: viewer.path()[-1] == "Vazia", "the other folder")
        viewer.key("ctrl+v")
        viewer.press(viewer.find(Role.PUSH_BUTTON, answer))

    paste_and_answer("Cancel")
    wait_for(lambda: len(viewer.frames()) == 1, "the question answered")
    assert contents(folder / "Vazia") == {"clip.ppm": b"mine"}
    paste_and_answer("Replace")
    wait_for(
        lambda: contents(folder / "Vazia") == {"clip.ppm": original},
        "the file replaced",
    )
    assert (folder / "Ícones/clip.ppm").read_bytes() == original


def test_permanent_removal_is_always_confirmed(viewer, tree):
    file = tree / "Projetos/BigWM/LEIAME.txt"
    viewer.start(tree / "Projetos/BigWM")
    viewer.click(viewer.file("BigWM", "LEIAME.txt"))
    viewer.key("shift+Delete")
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Cancel"))
    wait_for(lambda: len(viewer.frames()) == 1, "the question answered")
    assert file.is_file()

    # without a trash the file waits for the same question
    trash = HOME / ".local/share/Trash"
    shutil.rmtree(trash, ignore_errors=True)
    trash.write_text("")
    viewer.key("Delete")
    question = viewer.find(Role.PUSH_BUTTON, "No")
    assert file.is_file()
    viewer.press(question)
    wait_for(lambda: len(viewer.frames()) == 1, "the question answered")
    assert file.is_file()
    trash.unlink()


def test_many_files_open_only_after_a_question(viewer, tree):
    folder = tree / "Vários"
    folder.mkdir()
    for number in range(9):
        (folder / f"{number}.txt").write_text("text\n")
    opened = opener(tree)

    viewer.start(folder)
    viewer.click(viewer.file("Vários", "0.txt"))
    viewer.key("ctrl+a")
    viewer.key("Return")
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Cancel"))
    wait_for(lambda: len(viewer.frames()) == 1, "the question answered")
    time.sleep(0.5)
    assert not opened.exists()
    viewer.key("Return")
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Open"))
    wait_for(
        lambda: opened.exists() and opened.read_text() == "9\n", "the files opened"
    )


def test_files_dragged_to_the_other_pane(viewer, tree):
    setting("last-side-pane", "THUNAR_SIDEPANE_TYPE_HIDDEN_TREE", "string")
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(1700, 600))
    viewer.key("F3")
    wait_for(lambda: len(viewer.find_all(Role.SCROLL_PANE, "Path")) == 2, "two panes")
    viewer.click(viewer.tile("BigWM"))
    wait_for(
        lambda: len(viewer.find_all(name="menu.ppm")) == 1, "one pane in the parent"
    )
    time.sleep(0.5)  # the columns come to rest
    viewer.drag(
        viewer.find(name="menu.ppm"),
        viewer.find_all(name="Vazia")[-1 if viewer.path(1)[-1] == "BigWM" else 0],
    )
    wait_for((tree / "Projetos/BigWM/Vazia/menu.ppm").is_file, "the file moved")
    assert not (tree / "Projetos/BigWM/Ícones/menu.ppm").exists()


def side_pane(viewer):
    """The list nearest to the left edge, columns out of view not counted."""
    edge = viewer.box(viewer.frames()[0])[0]
    lists = [node for node in viewer.find_all() if node.get_role() in LISTS]
    return min(lists, key=lambda pane: abs(viewer.box(pane)[0] - edge))


def test_the_tree_and_the_status_bar_come_with_a_new_account(viewer, tree):
    viewer.start(tree / "Projetos/BigWM")

    def has_tree():
        return "Computer" in viewer.rows(side_pane(viewer))[0]

    wait_for(has_tree, "the tree")
    _, y, _, height = viewer.box(viewer.frames()[0])
    assert viewer.box(viewer.find(Role.STATUS_BAR))[1] > y + height - 60
    viewer.key("F9")
    wait_for(lambda: not has_tree(), "the tree hidden")
    viewer.key("F9")
    wait_for(has_tree, "the tree back")


@pytest.mark.parametrize("pane", ["TREE", "SHORTCUTS"])
def test_a_quick_drag_ends_in_a_folder_of_the_side_pane(viewer, tree, pane):
    setting("last-side-pane", f"THUNAR_SIDEPANE_TYPE_{pane}", "string")
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(1700, 600))
    if pane == "TREE":
        target = tree / "Projetos/BigWM/Vazia"
    else:
        target = HOME
    x, _, width, _ = viewer.box(side_pane(viewer))

    def row():
        name = target.name
        for node in viewer.find_all(name=name):
            left, top, _, tall = viewer.box(node)
            if x <= left < x + width:
                return left + 8, top + tall // 2
        return None

    place = wait_for(row, f"{target.name} in the side pane")
    source = viewer.center(viewer.file("Ícones", "menu.ppm"))
    xdotool("mousemove", *source, "mousedown", 1)
    time.sleep(0.2)
    # one jump: the pointer enters the pane and sends no other motion
    xdotool("mousemove", source[0] - 40, source[1])
    time.sleep(0.2)
    xdotool("mousemove", *place)
    time.sleep(0.5)
    xdotool("mouseup", 1)
    wait_for((target / "menu.ppm").is_file, "the file moved")
    assert not (tree / "Projetos/BigWM/Ícones/menu.ppm").exists()


@pytest.mark.parametrize("theme", ["OneStepBack", "OneStepBack-Dark"])
def test_the_main_task_by_keyboard(viewer, tree, theme):
    viewer.environment = dict(viewer.environment, GTK_THEME=theme)
    viewer.start(tree / "Projetos")
    viewer.key("Right", "Right")
    wait_for(
        lambda: viewer.path()[-1] == "Ícones", "the first folder of the first folder"
    )
    viewer.key("Down")
    wait_for(lambda: viewer.path()[-1] == "Nomes difíceis", "the folder below")
    viewer.key("ctrl+shift+n")
    wait_for(lambda: len(viewer.frames()) == 2, "the question for a name")
    viewer.key("ctrl+a")
    viewer.type("Nova")
    viewer.key("Return")
    wait_for((tree / "Projetos/BigWM/Nomes difíceis/Nova").is_dir, "the new folder")
    viewer.key("ctrl+shift+d")
    wait_for(lambda: len(viewer.shelf()) == 2, "the favorite")
    assert viewer.shelf()[1] == "Nova"


def test_other_programs_show_files_here(viewer, tree):
    def ask(method, *uris):
        return subprocess.run(
            [
                "gdbus",
                "call",
                "--session",
                "--dest=org.freedesktop.FileManager1",
                "--object-path=/org/freedesktop/FileManager1",
                f"--method=org.freedesktop.FileManager1.{method}",
                str([str(uri) for uri in uris]),
                "",
            ],
            env=viewer.environment,
            capture_output=True,
            text=True,
            check=False,
        )

    viewer.start(tree)
    icons = tree / "Projetos/BigWM/Ícones"
    missing = (icons / "gone.ppm").as_uri()
    assert ask("ShowItems", missing, (icons / "dock.ppm").as_uri()).returncode == 0
    wait_for(lambda: frame(viewer, "Ícones"), "the folder of the file")
    wait_for(
        lambda: viewer.path(1)[-1] == "dock.ppm" or viewer.path(0)[-1] == "dock.ppm",
        "the file selected",
    )
    assert ask("ShowItems", missing).returncode != 0
    assert viewer.process.poll() is None
    assert ask("ShowItemProperties", (icons / "menu.ppm").as_uri()).returncode == 0
    wait_for(lambda: frame(viewer, "menu.ppm"), "the properties")


def test_opens_while_the_previous_one_is_closing(viewer, tree):
    closing = """
import sys
from gi.repository import Gio, GLib
name, flags = "io.github.big_windowmaker.FileViewer", Gio.BusNameOwnerFlags.NONE
Gio.bus_own_name(Gio.BusType.SESSION, name, flags, None, lambda *_: print(flush=True), None)
GLib.timeout_add(700, sys.exit)
GLib.MainLoop().run()
"""
    with subprocess.Popen(
        [sys.executable, "-c", closing],
        env=viewer.environment,
        stdout=subprocess.PIPE,
    ) as owner:
        owner.stdout.readline()
        viewer.start(tree)
    assert viewer.path()[-1] == tree.name


def test_settings_of_thunar_come_along_once(viewer, tree):
    thunar = HOME / ".config/Thunar"
    own = HOME / ".config/big-wm-fileviewer"
    shutil.rmtree(own, ignore_errors=True)
    thunar.mkdir(parents=True, exist_ok=True)
    actions = """<?xml version="1.0" encoding="UTF-8"?>
<actions><action><icon>gtk-ok</icon><name>Sign it</name><unique-id>1-1</unique-id>
<command>true %f</command><description/><patterns>*</patterns><other-files/><image-files/></action></actions>
"""
    (thunar / "uca.xml").write_text(actions)
    keys = '(gtk_accel_path "<Actions>/ThunarStandardView/create-folder" "F8")\n'
    (thunar / "accels.scm").write_text(keys)
    try:
        viewer.start(tree / "Projetos/BigWM/Ícones")
        assert "Sign it" in (own / "uca.xml").read_text()
        assert "F8" in (own / "accels.scm").read_text()
        viewer.stop()
        (own / "uca.xml").write_text(actions.replace("Sign it", "Mine"))
        viewer.start(tree)
        assert "Mine" in (own / "uca.xml").read_text()
        assert (thunar / "uca.xml").read_text() == actions
    finally:
        shutil.rmtree(thunar)
        shutil.rmtree(own)


# commands of the viewer


def frame(viewer, title):
    return next(
        (node for node in viewer.frames() if node.get_name().startswith(title)), None
    )


def test_inspector_follows_the_selection(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(700, 500))
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    viewer.key("ctrl+i")
    wait_for(lambda: frame(viewer, "dock.ppm - Inspector"), "the inspector")
    # the keyboard stays with the files, except on Wayland, where it goes to every new window
    if WAYLAND:
        viewer.click(viewer.cell(3))
    viewer.key("Down")
    wait_for(lambda: frame(viewer, "gaveta.ppm - Inspector"), "the next file inspected")
    viewer.key("Delete")
    wait_for(lambda: frame(viewer, "Ícones - Inspector"), "the folder inspected")
    viewer.key("ctrl+i")
    wait_for(lambda: len(viewer.frames()) == 1, "the inspector closed")


def test_help_asks_before_the_browser_opens(viewer, tree):
    answer = HOME / ".config/xfce4/help.rc"
    answer.unlink(missing_ok=True)
    viewer.start(tree)
    viewer.key("F1")
    viewer.click(viewer.find(Role.CHECK_BOX, "Always open the manual without asking"))
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Cancel"))
    wait_for(
        lambda: not viewer.find_all(Role.PUSH_BUTTON, "Read Online"), "no question"
    )
    assert not answer.exists()
    viewer.key("F1")
    viewer.click(viewer.find(Role.CHECK_BOX, "Always open the manual without asking"))
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Read Online"))
    wait_for(
        lambda: answer.exists() and "auto-online=true" in answer.read_text(),
        "the answer kept",
    )
    answer.unlink()


def test_help_buttons_lead_to_sections_of_the_manual():
    source = Path(__file__).parents[2]
    manual = (source / "docs/help/index.html").read_text(encoding="utf-8")
    code = "".join(path.read_text() for path in (source / "thunar").glob("*.c"))
    sections = set(re.findall(r'thunar_dialogs_show_help \(.*, "(.+)"\)', code))
    sections |= set(re.findall(r"big-wm-fileviewer/help/#([\w-]+)", code))
    assert "preferencias" in sections and "gvfs" in sections
    assert sections <= set(re.findall(r' id="([^"]+)"', manual))


def test_inspector_shows_the_file_system_of_a_folder_alone(viewer, tree):
    viewer.start(tree / "Projetos/BigWM/Ícones", size=(700, 500))
    viewer.click(viewer.file("Ícones", "dock.ppm"))
    viewer.key("ctrl+i")
    wait_for(lambda: frame(viewer, "dock.ppm - Inspector"), "the inspector")

    # an inspector behind the window is not drawn on Wayland
    def shown():
        label = viewer.find_all(Role.LABEL, "Filesystem:", visible=False)[0]
        return label.get_state_set().contains(State.VISIBLE)

    assert not shown()
    viewer.click(viewer.cell(3))
    viewer.key("ctrl+a")
    wait_for(lambda: frame(viewer, "Inspector"), "several files inspected")
    assert not shown()
    viewer.key("Escape")
    wait_for(lambda: frame(viewer, "Ícones - Inspector"), "the folder inspected")
    wait_for(shown, "the file system of the folder")


def test_folder_opens_as_the_root_of_a_window(viewer, tree):
    viewer.start(tree / "Projetos")
    viewer.click(viewer.file("Projetos", "BigWM"), button=3)
    viewer.click(viewer.find(Role.MENU_ITEM, "Open as Root of a new Window"))
    wait_for(lambda: len(viewer.frames()) == 2, "the new window")
    wait_for(
        lambda: ["BigWM"] in (viewer.path(0), viewer.path(1)), "the path from the root"
    )
    rooted = 0 if viewer.path(0) == ["BigWM"] else 1
    assert [column[0] for column in viewer.columns(rooted)] == ["BigWM"]
    assert viewer.path(1 - rooted)[-3:] == ["Casa", "Projetos", "BigWM"]
    # the root is a state of the view, kept by the other ways to list files
    viewer.key("ctrl+1")
    wait_for(
        lambda: len(viewer.find_all(Role.DIRECTORY_PANE, "Columns view")) == 1,
        "the icons",
    )
    assert ["BigWM"] in (viewer.path(0), viewer.path(1))


@pytest.mark.skipif(WAYLAND, reason="only X11 tells which window is active")
def test_the_progress_does_not_cover_the_question(viewer, tree):
    question = "Confirm to replace files"

    def active():
        return subprocess.run(
            ["xdotool", "getactivewindow", "getwindowname"],
            capture_output=True,
            text=True,
            check=True,
        ).stdout.strip()

    folder = tree / "Projetos"
    (folder / "nota.txt").write_text("a")
    (tree / "nota.txt").write_text("b")
    viewer.start(tree)
    viewer.click(viewer.file(tree.name, "nota.txt"))
    viewer.key("ctrl+c")
    viewer.click(viewer.file(tree.name, "Projetos"))
    viewer.key("ctrl+v")
    viewer.find(name=question)
    time.sleep(1)  # the progress shows up after half a second
    assert active() == question
    viewer.press(viewer.find(Role.PUSH_BUTTON, "Skip"))
    assert (folder / "nota.txt").read_text() == "a"

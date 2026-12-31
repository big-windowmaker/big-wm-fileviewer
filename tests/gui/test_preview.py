"""The preview beside the list: a picture of the selected file and its properties."""

import os
import stat
import subprocess
from datetime import datetime

import pytest
from conftest import Atspi, Role, State, wait_for
from test_file_viewer import names, selected, setting

WIDE = (1250, 700)


def inside(viewer, role=None, name=None):
    """What the preview has, also where it must scroll to."""
    pane = viewer.find(name="Preview")
    return [
        node
        for node in viewer.find_all(role, name, within=pane, visible=False)
        if node.get_state_set().contains(State.VISIBLE)
    ]


def shown(viewer, name):
    """Waits for the preview of a file, and gives its texts."""
    wait_for(
        lambda: inside(viewer, name=f"Preview of {name}"), f"the preview of {name}"
    )
    return {
        label.get_name().replace("\N{NO-BREAK SPACE}", " ")
        for label in inside(viewer, Role.LABEL)
    }


def colors(viewer, name, side=0):
    """The colors down the middle of the picture, where a text has lines and spaces,
    or so many pixels to its side."""
    x, y = viewer.center(viewer.find(name=f"Preview of {name}"))
    x += side
    pixels = subprocess.run(
        [
            *("magick", "import", "-window", "root"),
            *("-crop", f"1x16+{x}+{y}", "-depth", "8", "rgb:-"),
        ],
        capture_output=True,
        check=True,
    ).stdout
    return set(zip(*[iter(pixels)] * 3))


def mode(path):
    return stat.S_IMODE(path.stat().st_mode)


@pytest.fixture
def kinds(tree):
    """A folder with files of several kinds, each with a color of its own."""
    folder = tree / "Tipos"
    folder.mkdir()
    for name, fill in (("foto.jpg", "red"), ("folha.pdf", "blue"), ("arte.svg", "")):
        if fill:
            subprocess.run(
                ["magick", "-size", "640x400", f"xc:{fill}", folder / name], check=True
            )
    (folder / "arte.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="40">'
        '<rect width="64" height="40" fill="#00ff00"/></svg>'
    )
    (folder / "script.sh").write_text("#!/bin/sh\n" + "█" * 60 + "\n" * 2)
    (folder / "script.sh").chmod(0o755)
    (folder / "notas.txt").write_text(("█" * 60 + "\n") * 60, encoding="utf-8")
    (folder / "dados.bin").write_bytes(bytes(range(256)) * 4)
    return folder


@pytest.mark.parametrize(
    "name, near, texts",
    [
        ("foto.jpg", (254, 0, 0), {"image/jpeg", "640 × 400 pixels", "jpg"}),
        ("folha.pdf", (0, 0, 254), {"application/pdf", "pdf"}),
        ("arte.svg", (0, 254, 0), {"image/svg+xml", "64 × 40 pixels", "svg"}),
        ("notas.txt", (0, 0, 0), {"text/plain", "txt", "10.6 KiB (10,860 bytes)"}),
    ],
)
def test_each_kind_of_file_has_its_picture(viewer, kinds, name, near, texts):
    viewer.start(kinds, size=WIDE)
    viewer.click(viewer.file("Tipos", name))
    wait_for(lambda: texts <= shown(viewer, name), f"the properties {texts}")
    wait_for(
        lambda: any(
            all(abs(a - b) < 6 for a, b in zip(color, near))
            for color in colors(viewer, name)
        ),
        f"a picture with the color {near}",
    )


def test_a_small_drawing_fills_the_picture(viewer, kinds):
    viewer.start(kinds, size=WIDE)
    viewer.click(viewer.file("Tipos", "arte.svg"))
    shown(viewer, "arte.svg")
    wait_for(
        lambda: (0, 255, 0) in colors(viewer, "arte.svg", 100),
        "the color of the drawing far from its center",
    )


def test_an_image_without_a_thumbnail_is_shown(viewer, kinds):
    setting("misc-thumbnail-max-file-size", 1, "uint64")
    viewer.start(kinds, size=WIDE)
    viewer.click(viewer.file("Tipos", "foto.jpg"))
    shown(viewer, "foto.jpg")
    wait_for(
        lambda: any(r > 248 and g < 6 > b for r, g, b in colors(viewer, "foto.jpg")),
        "the red of the image",
    )


def test_properties_follow_the_selection(viewer, kinds):
    (kinds / "atalho").symlink_to("script.sh")
    viewer.start(kinds, size=WIDE)
    wait_for(lambda: {"Tipos", "7 items"} <= shown(viewer, "Tipos"), "the count")
    viewer.click(viewer.file("Tipos", "dados.bin"))
    assert {"dados.bin", str(kinds / "dados.bin"), "1.0 KiB (1,024 bytes)"} <= shown(
        viewer, "dados.bin"
    )
    viewer.click(viewer.file("Tipos", "atalho"))
    assert "script.sh" in shown(viewer, "atalho")
    viewer.click(viewer.file("Tipos", "dados.bin"), modifier="ctrl")
    wait_for(lambda: inside(viewer, Role.LABEL, "2 items"), "how many there are")
    assert not viewer.find_all(name="General")


def test_a_change_of_the_file_is_shown(viewer, kinds):
    viewer.start(kinds, size=WIDE)
    viewer.click(viewer.file("Tipos", "notas.txt"))
    shown(viewer, "notas.txt")
    (kinds / "notas.txt").write_text("curto\n")
    wait_for(lambda: "6 bytes" in shown(viewer, "notas.txt"), "the new size")
    (kinds / "notas.txt").rename(kinds / "outro.txt")
    wait_for(lambda: "outro.txt" in names(viewer, "Tipos"), "the new name")
    (kinds / "outro.txt").unlink()
    wait_for(lambda: selected(viewer, "Tipos") == [], "no file selected")
    shown(viewer, "Tipos")


def test_permissions_change_by_mark_and_by_number(viewer, kinds):
    script = kinds / "script.sh"
    viewer.start(kinds, size=WIDE)
    viewer.click(viewer.file("Tipos", script.name))
    shown(viewer, script.name)

    def mark(name):
        return inside(viewer, Role.CHECK_BOX, name)[0]

    assert mark("Owner: Execute").get_state_set().contains(State.CHECKED)
    mark("Others: Execute").get_action_iface().do_action(0)
    wait_for(lambda: mode(script) == 0o754, "the permission taken away")
    wait_for(lambda: "rwxr-xr--" in shown(viewer, script.name), "the new permissions")

    octal = inside(viewer, Role.TEXT)[0]
    octal.get_component_iface().grab_focus()
    viewer.find(Role.TEXT)  # scrolled to
    viewer.key("ctrl+a")
    viewer.type("640")
    viewer.key("Return")
    wait_for(lambda: mode(script) == 0o640, "the permissions of the number")
    wait_for(
        lambda: not mark("Owner: Execute").get_state_set().contains(State.CHECKED),
        "the marks of the number",
    )

    # what is no permission changes nothing; the focus is still there to type again
    viewer.key("ctrl+a")
    viewer.type("89")
    viewer.key("Return")
    wait_for(lambda: Atspi.Text.get_text(octal, 0, -1) == "640", "the number before")
    assert mode(script) == 0o640


@pytest.mark.skipif(os.getuid() == 0, reason="root changes every file")
def test_the_file_of_another_user_is_only_shown(viewer):
    viewer.start("/etc", size=WIDE)
    viewer.click(viewer.file("etc", "bash.bashrc"))
    assert "rw-r--r--" in shown(viewer, "bash.bashrc")
    for control in (
        *inside(viewer, Role.CHECK_BOX),
        *inside(viewer, Role.TEXT),
        *inside(viewer, Role.COMBO_BOX),
    ):
        assert not control.get_state_set().contains(State.SENSITIVE)


def test_the_preview_is_hidden_and_stays_hidden(viewer, kinds):
    viewer.start(kinds, size=WIDE)
    shown(viewer, "Tipos")
    viewer.key("F7")
    wait_for(lambda: not viewer.find_all(name="Preview"), "no preview")
    viewer.stop()
    viewer.start(kinds, size=WIDE)
    assert not viewer.find_all(name="Preview")
    viewer.key("F7")
    shown(viewer, "Tipos")


def test_the_preview_in_the_side_pane_has_no_properties(viewer, kinds):
    setting("misc-image-preview-mode", "THUNAR_IMAGE_PREVIEW_MODE_EMBEDDED", "string")
    setting("last-side-pane", "THUNAR_SIDEPANE_TYPE_SHORTCUTS", "string")
    viewer.start(kinds, size=WIDE)
    viewer.click(viewer.file("Tipos", "foto.jpg"))
    assert "foto.jpg" in shown(viewer, "foto.jpg")
    assert not viewer.find_all(name="General")


def test_a_file_in_the_trash_shows_when_it_was_deleted(viewer, kinds):
    viewer.start(kinds, size=WIDE)
    viewer.click(viewer.file("Tipos", "dados.bin"))
    viewer.key("Delete")
    record = viewer.home / ".local/share/Trash/info/dados.bin.trashinfo"
    wait_for(record.exists, "the file in the trash")
    deleted = datetime.fromisoformat(
        record.read_text().split("DeletionDate=")[1].strip()
    )
    viewer.stop()
    viewer.start("trash:///", size=WIDE)
    viewer.click(viewer.find(name="dados.bin"))
    time_of_day = f"{deleted:%I:%M:%S %p}"  # as in en_US
    assert any(time_of_day in text for text in shown(viewer, "dados.bin"))


def test_a_file_in_the_trash_has_no_permissions_page(viewer, kinds):
    def pages(row):
        viewer.click(row)
        viewer.key("alt+Return")
        viewer.find(Role.PAGE_TAB, "General")
        return {tab.get_name() for tab in viewer.find_all(Role.PAGE_TAB)}

    viewer.start(kinds, size=WIDE)
    assert "Permissions" in pages(viewer.file("Tipos", "dados.bin"))
    viewer.key("Escape")
    wait_for(lambda: not viewer.find_all(Role.PAGE_TAB, "General"), "the dialog closed")
    viewer.key("Delete")
    record = viewer.home / ".local/share/Trash/info/dados.bin.trashinfo"
    wait_for(record.exists, "the file in the trash")
    viewer.stop()
    viewer.start("trash:///", size=WIDE)
    assert "Permissions" not in pages(viewer.find(name="dados.bin"))

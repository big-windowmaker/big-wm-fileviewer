import fcntl
import os
import pwd
import shutil
import signal
import socket
import subprocess
import time
from pathlib import Path

import pytest
from conftest import CHANNEL, Role, wait_for

ACCOUNT = Path(pwd.getpwuid(os.getuid()).pw_dir)


@pytest.fixture
def account():
    """The keys of the account, for one test at a time."""
    with open("/tmp/file-viewer-tests.lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        yield ACCOUNT / ".ssh"


@pytest.fixture
def server(viewer, tree, account):
    """An SFTP server of this machine, and the address of the tree in it."""
    keys = account
    if keys.exists():
        pytest.skip("the keys of the account are not touched")
    with socket.socket() as unused:
        unused.bind(("127.0.0.1", 0))
        port = unused.getsockname()[1]
    keys.mkdir(mode=0o700)
    for name in ("host", "id_ed25519"):
        subprocess.run(
            ["ssh-keygen", "-q", "-t", "ed25519", "-N", "", "-f", keys / name],
            check=True,
        )
    shutil.copy(keys / "id_ed25519.pub", keys / "authorized_keys")
    kind, key, _ = (keys / "host.pub").read_text().split(" ", 2)
    (keys / "known_hosts").write_text(f"[127.0.0.1]:{port} {kind} {key}\n")
    options = [f"HostKey={keys}/host", "UsePAM=no", "PidFile=none", "StrictModes=no"]
    options += ["ListenAddress=127.0.0.1", "Subsystem=sftp internal-sftp"]
    process = subprocess.Popen(
        ["/usr/bin/sshd", "-D", "-f", "/dev/null", "-p", str(port)]
        + [word for option in options for word in ("-o", option)],
    )
    address = f"sftp://127.0.0.1:{port}"
    try:
        yield process, address + str(tree)
    finally:
        send(process, signal.SIGCONT)
        send(process, signal.SIGTERM)
        process.wait()
        mount(viewer, "-u", address)
        shutil.rmtree(keys)


def mount(viewer, *arguments):
    return subprocess.run(
        ["gio", "mount", *arguments],
        env=viewer.environment,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        check=False,
    )


def send(process, number):
    """Signals the server and its connections, each in a session of its own."""
    found = [str(process.pid)]
    for parent in found:
        children = ["pgrep", "-P", parent]
        found += subprocess.run(
            children, capture_output=True, text=True, check=False
        ).stdout.split()
    for one in found:
        os.kill(int(one), number)


def go_to(viewer, address):
    viewer.key("ctrl+l")
    viewer.key("ctrl+a")
    viewer.type(address)
    viewer.key("Return")


def test_a_remote_favorite_is_mounted_when_it_opens(viewer, server):
    _, address = server
    viewer.start()
    go_to(viewer, address)
    wait_for(lambda: viewer.columns()[-1][0] == "Casa", "the remote folder")
    viewer.drag(viewer.file("Casa", "Projetos"), viewer.cell(1))
    assert mount(viewer, "-u", address).returncode == 0
    viewer.restart()
    viewer.click(viewer.tile("Projetos", "Shelf"))
    wait_for(lambda: viewer.columns()[-1][0] == "Projetos", "the favorite")
    assert "/ on 127.0.0.1" in viewer.path()


def test_a_server_that_stops_answering_leaves_the_window_usable(viewer, server):
    process, address = server
    mount(viewer, address)
    viewer.start(address)
    send(process, signal.SIGSTOP)
    before = time.monotonic()
    viewer.key("F5")
    viewer.click(viewer.tile(viewer.home.name, "Shelf"))
    wait_for(lambda: viewer.path()[-1] == viewer.home.name, "the home folder")
    assert time.monotonic() - before < 5


def test_a_window_closed_while_it_mounts(viewer, server):
    process, address = server
    viewer.start()
    viewer.key("ctrl+n")
    wait_for(lambda: len(viewer.frames()) == 2, "the second window")
    send(process, signal.SIGSTOP)
    go_to(viewer, address)
    time.sleep(0.5)
    viewer.key("ctrl+w")
    wait_for(lambda: len(viewer.frames()) == 1, "one window")
    send(process, signal.SIGCONT)
    wait_for(lambda: b"-> sftp://" in mount(viewer, "-l").stdout, "the mount")
    viewer.key("F5")
    assert len(viewer.frames()) == 1


def test_a_closed_window_forgets_its_image_preview(viewer, server, tree):
    process, address = server
    image = tree / "Imagens/foto.ppm"
    for name, kind, value in (
        ("/last-image-preview-visible", "bool", "true"),
        ("/misc-image-preview-mode", "string", "THUNAR_IMAGE_PREVIEW_MODE_STANDALONE"),
    ):
        subprocess.run(
            ["xfconf-query", "-c", CHANNEL, "-p", name, "-n", "-t", kind, "-s", value],
            env=viewer.environment,
            check=True,
        )
    viewer.start(image.parent)
    viewer.key("ctrl+n")
    wait_for(lambda: len(viewer.frames()) == 2, "the second window")
    viewer.key("Down")
    viewer.find(Role.TOGGLE_BUTTON, image.name)
    send(process, signal.SIGSTOP)
    go_to(viewer, address)
    time.sleep(0.5)
    viewer.key("ctrl+w")
    wait_for(lambda: len(viewer.frames()) == 1, "one window")
    # the other window asks for the thumbnail of the same file
    image.write_bytes(image.read_bytes() + b"\n")
    time.sleep(1.5)
    viewer.key("Down")
    viewer.find(Role.TOGGLE_BUTTON, image.name)
    time.sleep(2)
    assert viewer.process.poll() is None
    send(process, signal.SIGCONT)

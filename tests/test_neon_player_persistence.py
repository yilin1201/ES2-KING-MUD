from pathlib import Path
import io
import tarfile

from tools.neon_player_persistence import (
    build_archive,
    has_player_saves,
    restore_archive,
)


def write_save(root: Path, category: str, player: str, content: bytes):
    target = root / category / player[0] / f"{player}.o"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(content)
    return target


def test_detects_canonical_player_save_files(tmp_path):
    data = tmp_path / "data"
    assert not has_player_saves(data)
    write_save(data, "user", "king", b"player-state")
    assert has_player_saves(data)


def test_archive_round_trip_restores_player_files_and_preserves_other_runtime_data(tmp_path):
    source = tmp_path / "source-data"
    write_save(source, "user", "king", b"body-save")
    write_save(source, "login", "king", b"link-save")
    (source / "mail" / "k").mkdir(parents=True)
    (source / "mail" / "k" / "king").write_text("mail-data", encoding="utf-8")
    archive = build_archive(source)

    destination = tmp_path / "destination-data"
    (destination / "board").mkdir(parents=True)
    (destination / "board" / "notice").write_text("keep-board", encoding="utf-8")
    assert restore_archive(archive, destination) is True
    assert (destination / "user" / "k" / "king.o").read_bytes() == b"body-save"
    assert (destination / "login" / "k" / "king.o").read_bytes() == b"link-save"
    assert (destination / "mail" / "k" / "king").read_text(encoding="utf-8") == "mail-data"
    assert (destination / "board" / "notice").read_text(encoding="utf-8") == "keep-board"


def test_restore_never_overwrites_existing_player_saves(tmp_path):
    source = tmp_path / "source-data"
    write_save(source, "user", "king", b"newer-snapshot")
    archive = build_archive(source)

    destination = tmp_path / "destination-data"
    existing = write_save(destination, "user", "king", b"live-current-save")
    assert restore_archive(archive, destination) is False
    assert existing.read_bytes() == b"live-current-save"


def test_archive_rejects_path_traversal(tmp_path):
    malicious = io.BytesIO()
    with tarfile.open(fileobj=malicious, mode="w:gz") as archive:
        info = tarfile.TarInfo("../outside.txt")
        info.size = 4
        archive.addfile(info, io.BytesIO(b"evil"))
    destination = tmp_path / "destination-data"
    try:
        restore_archive(malicious.getvalue(), destination)
    except RuntimeError as error:
        assert "不安全路徑" in str(error)
    else:
        raise AssertionError("path traversal archive was accepted")

def test_native_mudlib_save_is_enabled_and_disconnect_saves_body_and_link():
    mud = Path(__file__).resolve().parents[1] / "source" / "upstream" / "mudlib"
    login_header = (mud / "include" / "login.h").read_text(encoding="utf-8")
    user_source = (mud / "obj" / "user.c").read_text(encoding="utf-8")
    save_source = (mud / "feature" / "save.c").read_text(encoding="utf-8")
    assert "#define SAVE_USER" in login_header
    assert "if (save())" in user_source
    net_dead = user_source.split("private void net_dead()", 1)[1].split("void reconnect()", 1)[0]
    assert "save();" in net_dead
    assert "save_object (file)" in save_source

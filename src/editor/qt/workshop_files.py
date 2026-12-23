"""Stage a Workshop ZIP privately. The caller owns the staging directory."""
from contextlib import ExitStack
from hashlib import file_digest, sha256
import json
import os
from pathlib import Path
import re
import stat
import struct
import tempfile
import zipfile


_EXTENSIONS = {
    "models": {".mdl", ".vtx", ".vvd", ".phy", ".ani"},
    "materials": {".vtf", ".vmt"},
    "maps": {".bsp"},
    "particles": {".pcf"},
    "sound": {".wav", ".mp3"},
    "elements": {".dmx"},
}
_DEVICE = re.compile(r"(?:con|prn|aux|nul|conin\$|conout\$|(?:com|lpt)[0-9¹²³])", re.I)
_ENCODING = "mbcs" if os.name == "nt" else "utf-8"


def _validate(root, name, directory=False):
    parts = name.split("/")
    for part in parts:
        if (not part or part.endswith((" ", ".")) or re.search(r'[\\:*?"<>|\x00-\x1f]', part)
                or _DEVICE.fullmatch(part.split(".")[0].rstrip(" "))):
            raise ValueError(f"Unsafe Workshop path: {name!r}")
    allowed = _EXTENSIONS.get(parts[0].lower())
    if not allowed or (not directory and Path(name).suffix.lower() not in allowed):
        raise ValueError(f"Unsupported Workshop asset: {name}")
    full = str(root / name)
    encoded = full.encode(_ENCODING)
    if len(encoded) >= 260 or encoded.decode(_ENCODING) != full:
        raise ValueError(f"Path cannot be represented by Source: {full}")
    return encoded + b"\0"


def _inspect(path, directory=False):
    try:
        s = path.lstat()
    except FileNotFoundError:
        return None
    if (getattr(s, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT
            or not (stat.S_ISDIR(s.st_mode) if directory else stat.S_ISREG(s.st_mode))):
        raise ValueError(f"Unsafe Workshop location: {path}")
    return s


def _check_dirs(path, rollback=None):
    for folder in reversed(path.parents):
        if _inspect(folder, True) is None:
            if rollback is None:
                break
            folder.mkdir()
            rollback.callback(folder.rmdir)


def _digest(path):
    _check_dirs(path)
    if _inspect(path) is None:
        return None
    with path.open("rb") as stream:
        return file_digest(stream, "sha256").hexdigest()


def _extract(root, folder, archive):
    _check_dirs(archive)
    _inspect(archive)
    files = {}
    seen = set()
    with zipfile.ZipFile(archive) as z:
        entries = z.infolist()
        if len(entries) > 16384 or sum(e.file_size for e in entries) > 4 << 30:
            raise ValueError("Workshop ZIP exceeds 16,384 entries or 4 GiB expanded.")
        for index, entry in enumerate(entries):
            raw = entry.orig_filename.replace("\\", "/")
            directory = raw.endswith("/")
            name = raw.removesuffix("/")
            _validate(root, name, directory)
            kind = stat.S_IFMT(entry.external_attr >> 16)
            if (kind not in (0, stat.S_IFDIR if directory else stat.S_IFREG)
                    or entry.external_attr & stat.FILE_ATTRIBUTE_REPARSE_POINT
                    or entry.flag_bits & 1 or entry.compress_type not in (0, 8)
                    or (directory and entry.file_size) or name.casefold() in seen):
                raise ValueError(f"Unsafe, unsupported or duplicate ZIP entry: {name}")
            seen.add(name.casefold())
            if directory:
                continue
            # Flat numeric staging names keep all archive paths out of extraction.
            staged = folder / str(index)
            digest = sha256()
            with z.open(entry) as source, staged.open("xb") as out:
                while chunk := source.read(1024 * 1024):
                    digest.update(chunk)
                    out.write(chunk)
                if out.tell() != entry.file_size:
                    raise ValueError(f"Incomplete Workshop asset: {name}")
            files[name] = (staged, digest.hexdigest(), entry.file_size)
    if not files:
        raise ValueError("Empty Workshop ZIP.")
    files_folded = {name.casefold() for name in files}
    for name in files:
        if any(p.as_posix().casefold() in files_folded for p in Path(name).parents):
            raise ValueError(f"File also used as a folder: {name}")
    return files


def _metadata(root, title, updated, files):
    # Retail CUtlBuffer v1 has no count and no extra terminator.
    if "\0" in title or len(title.encode()) > 4088:
        raise ValueError("Invalid Workshop title.")
    header = struct.pack("<II", 1, updated) + title.encode() + b"\0"
    return header + b"".join(_validate(root, name) for name in files)


def _manifest(item, title, updated, files):
    record = dict(item=item, title=title, updated=updated, files=files)
    record["checksum"] = sha256(json.dumps(record).encode()).hexdigest()
    return json.dumps(record).encode()


def prepare(game: Path, staging: Path, archive: Path, item: str, title: str, updated: int):
    """Return preview rows and a zero-argument install callback for this preview."""
    if not re.fullmatch("[1-9][0-9]{0,19}", item) or int(item) >= 1 << 64:
        raise ValueError("Invalid Workshop ID.")
    game, staging = game.absolute(), staging.absolute()
    for directory in (game, staging):
        _check_dirs(directory / "_")
        if not directory.is_dir():
            raise FileNotFoundError(directory)
    if staging.is_relative_to(game) or staging.stat().st_dev != game.stat().st_dev:
        raise ValueError("Stage outside game on the same volume.")
    root = game / "workshop"
    folder = Path(tempfile.mkdtemp(dir=staging))
    files = _extract(root, folder, archive.absolute())
    dat = f"metadata/{item}.dat"
    manifest = f"metadata/{item}.sha256.json"
    previous = {name: _digest(root / name) for name in (dat, manifest)}
    rows = []
    old = {}
    if any(previous.values()):
        # A retail .dat alone cannot establish that the files are unmodified.
        try:
            if not all(previous.values()) or (root / manifest).stat().st_size > 32 << 20:
                raise ValueError
            record = json.loads((root / manifest).read_bytes())
            assets = record["files"]
            if not isinstance(assets, dict) or not assets:
                raise ValueError
            original = _manifest(item, record["title"], record["updated"], assets)
            if sha256(original).hexdigest() != previous[manifest]:
                raise ValueError
            expected = _metadata(root, record["title"], record["updated"], assets)
            if sha256(expected).hexdigest() != previous[dat]:
                raise ValueError
            for name, digest in assets.items():
                if not re.fullmatch("[a-f0-9]{64}", digest):
                    raise ValueError
            old = assets
        except (KeyError, TypeError, ValueError, AttributeError, struct.error):
            rows.append(dict(path=manifest if previous[manifest] else dat, size=0, state="conflict"))

    owned = {name.casefold(): name for name in old}
    incoming = {name.casefold() for name in files}
    changes = []
    for name in [*files, *(n for n in old if n.casefold() not in incoming)]:
        path = root / name
        current = previous[name] = _digest(path)
        staged, digest, size = files.get(name, (None, None, 0))
        if current is None:
            if staged is None:
                continue
            state = "new"
        elif current != old.get(owned.get(name.casefold())):
            state = "conflict"
        elif staged is None:
            state = "retire"
        elif current == digest:
            state = "unchanged"
        else:
            state = "replace"
        rows.append(dict(path=name, size=size if staged else path.stat().st_size, state=state))
        if state != "unchanged":
            changes.append(name)

    metadata = _metadata(root, title, updated, files)
    record = _manifest(item, title, updated, {n: f[1] for n, f in files.items()})
    for name, data in ((dat, metadata), (manifest, record)):
        staged = folder / Path(name).name
        with staged.open("xb") as out:
            out.write(data)
        files[name] = (staged, sha256(data).hexdigest(), len(data))
        if files[name][1] != previous[name]:
            changes.append(name)

    blocked = any(row["state"] == "conflict" for row in rows)

    def commit():
        if blocked:
            raise ValueError("Workshop installation has unresolved conflicts.")
        for name, digest in previous.items():
            if _digest(root / name) != digest:
                raise ValueError(f"Workshop destination changed since preview: {name}")
        with ExitStack() as rollback:
            for index, name in enumerate(changes):
                dest = root / name
                _check_dirs(dest, rollback)
                _check_dirs(folder / "_")
                # Windows rename refuses an existing target. Recheck the actual
                # file moved aside before publishing any replacement.
                if previous[name] is not None:
                    backup = folder / f"old-{index}"
                    dest.rename(backup)
                    rollback.callback(backup.rename, dest)
                    if _digest(backup) != previous[name]:
                        raise ValueError(f"Workshop file changed during install: {name}")
                if name in files:
                    staged, digest, _ = files[name]
                    if _digest(staged) != digest:
                        raise ValueError(f"Workshop staging file changed: {name}")
                    staged.rename(dest)
                    rollback.callback(dest.rename, staged)
            rollback.pop_all()

    return rows, commit

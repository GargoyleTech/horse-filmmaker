"""Game profile selection for the live sfm.exe tests.

The live tests (Qt boot, VGUI boot, Meet the Heavy, UI rounds) run once per game
profile. ``usermod`` uses TF2 (``tf/bin``) or TF Movies (``tf_movies/bin``);
``portal2`` uses the Portal 2 ones (``bin/sdk-games/portal2``); ``hl2`` the
Half-Life 2 + Episodes ones (``bin/sdk-games/hl2``).

``SFM_TEST_GAMES`` picks a comma-separated subset of tf2, tf_movies, portal2 and hl2.
TF profiles select their binaries through the launch arguments. Portal 2 and
Half-Life 2 use the launcher's gameinfo.txt mount layout. ``prepare`` mirrors the
launcher's gameinfo writer for every profile: Portal 2 / HL2 rows from earlier sessions
are removed first, then the selected game's rows are added. Steam detection follows the
launcher too (``SFM_STEAM_ROOT``, HKCU ``SteamPath``, HKLM ``InstallPath``, appmanifest
``StateFlags`` bit 4, ``SFM_PORTAL2_CONTENT`` / ``SFM_HL2_CONTENT`` overrides).
"""
from __future__ import annotations

import os
import re
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DIST = Path(os.environ["SFM_DIST"]).resolve() if os.environ.get("SFM_DIST") else ROOT / "dist"


@dataclass(frozen=True)
class Profile:
    key: str
    mod: str        # -game argument
    game_bin: str   # GameBin search path relative to dist/

    @property
    def dll_dir(self) -> Path:
        return DIST / self.game_bin


TF2 = Profile("tf2", "usermod", "tf/bin")
TF_MOVIES = Profile("tf_movies", "usermod", "tf_movies/bin")
PORTAL2 = Profile("portal2", "portal2", "bin/sdk-games/portal2")
HL2 = Profile("hl2", "hl2", "bin/sdk-games/hl2")
ALL = (TF2, TF_MOVIES, PORTAL2, HL2)

# Half-Life 2 + Episodes as ep2/gameinfo.txt mounts them: named VPKs, then loose folders.
HL2_VPKS = ("ep2/ep2_sound_vo_english_dir.vpk", "ep2/ep2_pak_dir.vpk",
            "episodic/ep1_sound_vo_english_dir.vpk", "episodic/ep1_pak_dir.vpk",
            "hl2/hl2_sound_vo_english_dir.vpk", "hl2/hl2_pak_dir.vpk",
            "hl2/hl2_textures_dir.vpk", "hl2/hl2_sound_misc_dir.vpk", "hl2/hl2_misc_dir.vpk")
HL2_DIRS = ("ep2", "episodic", "hl2")


def selected() -> list[Profile]:
    raw = os.environ.get("SFM_TEST_GAMES", "").strip().lower()
    if not raw:
        return list(ALL)
    wanted = {x for x in raw.replace(" ", "").split(",") if x}
    return [p for p in ALL if p.key in wanted or p.mod in wanted]


def current() -> Profile:
    """Profile for single-profile code paths (UI shim): first of SFM_TEST_GAMES."""
    key = os.environ.get("SFM_TEST_GAME", "").strip().lower()
    for p in ALL:
        if key in (p.key, p.mod):
            return p
    return TF2


# Rows the launcher writes for Portal 2, in Portal 2's own search order (portal2/gameinfo.txt).
PORTAL2_ROWS = ("update", "portal2_dlc2", "portal2_dlc1", "portal2")


@dataclass(frozen=True)
class _Content:
    appid: int
    folder: str          # Steam install folder name, used to recognise rows from earlier sessions
    override: str        # SFM_*_CONTENT variable: the content folder inside the install folder
    required: tuple      # files the profile mounts, relative to the install folder


_CONTENT = {
    "portal2": _Content(620, "Portal 2", "SFM_PORTAL2_CONTENT", ("portal2/pak01_dir.vpk",)),
    "hl2": _Content(220, "Half-Life 2", "SFM_HL2_CONTENT",
                    ("hl2/hl2_misc_dir.vpk", "hl2/hl2_pak_dir.vpk", "hl2/hl2_textures_dir.vpk")),
}
_STATE_FULLY_INSTALLED = 4


def _reg_string(hive_name: str, subkey: str, name: str) -> str:
    try:
        import winreg
        with winreg.OpenKey(getattr(winreg, hive_name), subkey) as k:
            value = winreg.QueryValueEx(k, name)[0]
    except (OSError, ImportError):
        return ""
    return value if isinstance(value, str) else ""


def _steam_libraries() -> list[Path]:
    """Steam libraries as the launcher finds them (launcher_ui.cpp steamlib::detectInstall)."""
    roots: list[str] = []
    custom = os.environ.get("SFM_STEAM_ROOT", "")
    if custom:
        roots.append(custom)  # exclusive, like the launcher
    else:
        roots += [_reg_string("HKEY_CURRENT_USER", r"Software\Valve\Steam", "SteamPath"),
                  _reg_string("HKEY_LOCAL_MACHINE", r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath"),
                  _reg_string("HKEY_LOCAL_MACHINE", r"SOFTWARE\Valve\Steam", "InstallPath")]
        if os.environ.get("ProgramFiles(x86)"):
            roots.append(str(Path(os.environ["ProgramFiles(x86)"]) / "Steam"))
    libs: list[Path] = []

    def add(raw: str) -> None:
        if raw:
            d = Path(raw)
            if d.is_dir() and all(os.path.normcase(str(d)) != os.path.normcase(str(x)) for x in libs):
                libs.append(d)

    for root in [r for r in roots if r]:
        add(root)
        vdf = Path(root) / "steamapps/libraryfolders.vdf"
        try:
            text = vdf.read_text("utf-8", errors="ignore")
        except OSError:
            continue
        # Current layout: "<n>" { "path" "<dir>" ... }; old layout: "<n>" "<absolute dir>" (the
        # absolute test keeps the numeric "apps" entries of the current layout out).
        for m in re.finditer(r'"path"\s+"([^"]+)"|^\s*"\d+"\s+"([A-Za-z]:[\\/][^"]*)"', text, re.M):
            add((m.group(1) or m.group(2)).replace("\\\\", "\\"))
    return libs


def _steam_app_dir(appid: int) -> Path | None:
    """Install folder of a fully installed Steam app (appmanifest StateFlags bit 4), else None.

    A stale manifest can linger in one library after a move, so every library is tried.
    """
    for lib in _steam_libraries():
        try:
            acf = (lib / f"steamapps/appmanifest_{appid}.acf").read_text("utf-8", errors="ignore")
        except OSError:
            continue
        fields = {k.lower(): v for k, v in re.findall(r'^\s*"(\w+)"\s+"([^"]*)"', acf, re.M)}
        flags = fields.get("stateflags", "")
        folder = fields.get("installdir", "")
        if fields.get("appid") != str(appid) or not flags.isdigit() or not folder or \
                folder in (".", "..") or re.search(r'[\\/:*?"<>|]', folder):
            continue
        install = lib / "steamapps/common" / folder
        if int(flags) & _STATE_FULLY_INSTALLED and install.is_dir():
            return install
    return None


def _install_dir(key: str) -> Path | None:
    """The launcher's availability check: SFM_*_CONTENT override, else a fully installed Steam
    app with the files the profile mounts."""
    c = _CONTENT[key]
    override = os.environ.get(c.override, "")
    if override:
        content = Path(override)
        return content.parent if content.is_absolute() and content.is_dir() else None
    install = _steam_app_dir(c.appid)
    if install and all((install / f).is_file() for f in c.required):
        return install
    return None


def content_available(profile: Profile) -> bool:
    """Portal 2 and HL2 need their retail install (the launcher's check); TF profiles ship."""
    return profile.key not in _CONTENT or _install_dir(profile.key) is not None


def _content_rows(key: str) -> list[Path]:
    """launcher_ui.cpp contentRowsFor(): the retail rows of one base game, in its search order."""
    install = _install_dir(key)
    if not install:
        return []
    if key == "portal2":
        return [install / s for s in PORTAL2_ROWS if (install / s).is_dir()]
    return [install / v for v in HL2_VPKS if (install / v).is_file()] + \
           [install / d for d in HL2_DIRS if (install / d).is_dir()]


def _is_managed_row(path: str, known: list[Path]) -> bool:
    """launcher_ui.cpp isManagedContentRow(): a Game row written for Portal 2 or HL2 by this or an
    older launcher, or by these tests. Relative rows and anything else a user wrote stay."""
    p = path.strip().replace("/", "\\")
    while len(p) > 3 and p.endswith("\\"):
        p = p[:-1]
    low = p.lower()
    if any(low == str(k).lower() for k in known):
        return True
    if not (re.match(r"^[a-z]:\\.", low) or low.startswith("\\\\")):
        return False
    tails = [(_CONTENT["portal2"].folder, t) for t in PORTAL2_ROWS] + \
            [(_CONTENT["hl2"].folder, t) for t in HL2_VPKS + HL2_DIRS]
    return any(low.endswith(f"\\{folder}\\{tail}".replace("/", "\\").lower()) for folder, tail in tails)


def _content_rows_insert_pos(text: str) -> int:
    """launcher_ui.cpp contentRowsInsertPos(): right after the mod's own |gameinfo_path| row, so
    the retail game outranks the bundled tf_movies/tf/left4dead2_movies/hl2 rows; without it,
    before the first Game row of SearchPaths, else at its end. -1 without a SearchPaths block."""
    block = re.search(r"SearchPaths\s*\{([^}]*\n)[ \t]*\}", text)
    if not block:
        return -1
    body, begin = block.group(1), block.start(1)
    m = re.search(r'(?im)^[ \t]*Game[ \t]+"?\|gameinfo_path\|[^\r\n]*\r?\n', body)
    if m:
        return begin + m.end()
    m = re.search(r"(?im)^[ \t]*Game[ \t]+", body)
    return begin + m.start() if m else block.end(1)


def prepare(profile: Profile) -> None:
    """Mirror SFM Launcher's syncGameInfoContent() for dist/<mod>/gameinfo.txt.

    Every profile first loses the Portal 2 and HL2 rows an earlier session wrote (so they never
    bleed into another profile); Portal 2 and HL2 then get their GameBin and their own rows, right
    after the mod's own row (a file written with the retail rows last is reordered).
    """
    gi = DIST / profile.mod / "gameinfo.txt"
    if not gi.is_file():
        src = ROOT / "assets" / profile.mod / "gameinfo.txt"
        gi.parent.mkdir(parents=True, exist_ok=True)
        gi.write_bytes(src.read_bytes())
    sdk_game = profile in (PORTAL2, HL2)
    text = gi.read_text("utf-8", errors="replace")
    # Rows the launcher marked as its own (kRowMarker): retail games and the user's mounts.
    updated = re.sub(r'(?im)^[ \t]*Game[ \t]+"[^"\r\n]*"[ \t]*// SFM Launcher[ \t]*\r?\n', "", text)
    if sdk_game:
        gamebin_re = re.compile(r'(^[ \t]*GameBin[ \t]+)"?[^"\r\n]+"?([ \t]*\r?\n)', re.M)
        if gamebin_re.search(updated):
            updated = gamebin_re.sub(lambda m: f'{m.group(1)}"{profile.game_bin}"{m.group(2)}', updated)
        else:
            updated = re.sub(r"(SearchPaths[ \t]*\r?\n[ \t]*\{[ \t]*\r?\n)",
                             lambda m: m.group(1) + f'\t\t\tGameBin\t\t"{profile.game_bin}"\n', updated, count=1)
    # Older launchers appended Portal 2's pak01_dir.vpk itself as a Game path, which mounts nothing.
    updated = re.sub(r'(?im)^[ \t]*Game[ \t]+"[^"\r\n]*[\\/]pak01_dir\.vpk"[ \t]*\r?\n', "", updated)
    rows = {key: _content_rows(key) for key in _CONTENT}
    known = rows["portal2"] + rows["hl2"]
    updated = re.sub(r'(?im)^[ \t]*Game[ \t]+"([^"\r\n]*)"[^\r\n]*\r?\n',
                     lambda m: "" if _is_managed_row(m.group(1), known) else m.group(0), updated)
    add = "".join(f'\t\t\tGame\t\t"{d}"\n' for d in rows.get(profile.key, [])) if sdk_game else ""
    at = _content_rows_insert_pos(updated)
    if add and at >= 0:
        updated = updated[:at] + add + updated[at:]
    if updated != text:
        gi.write_text(updated, "utf-8")


def launch_env(profile: Profile) -> dict:
    """Environment for a live sfm.exe run (PATH to dist/bin, no stray VPROJECT).

    ``SFM_TEST_ALLOW_MULTIPLE=1`` passes the engine's developer escape hatch
    (VPROJECT + -allowmultiple, see launcher.cpp) so a test run can share the
    machine with another Source instance holding hl2_singleton_mutex.
    """
    env = os.environ.copy()
    for k in ("VGAME", "VMOD", "VPROJECT", "VTOOLS"):
        env.pop(k, None)
    env["PATH"] = f"{DIST / 'bin'};{env.get('PATH', '')}"
    if allow_multiple():
        env["VPROJECT"] = str(DIST / profile.mod)
    return env


def allow_multiple() -> bool:
    return os.environ.get("SFM_TEST_ALLOW_MULTIPLE", "").strip() in ("1", "true", "yes")


def game_args(profile: Profile) -> list[str]:
    args = ["-game", profile.mod]
    if profile in (TF2, TF_MOVIES):
        args.extend(["-sfm_tf_profile", "tf" if profile == TF2 else "tf_movies"])
    if allow_multiple():
        args.append("-allowmultiple")
    return args


def per_profile(cls):
    """Expand ``_check_<name>(self, profile)`` methods into ``test_<name>_<key>`` per selected profile."""
    for attr in [a for a in vars(cls) if a.startswith("_check_")]:
        fn = getattr(cls, attr)
        for p in selected():
            def test(self, fn=fn, p=p):
                prepare(p)
                fn(self, p)
            test.__doc__ = f"{(fn.__doc__ or attr).strip()} [{p.key}]"
            setattr(cls, f"test_{attr[len('_check_'):]}_{p.key}", test)
    return cls

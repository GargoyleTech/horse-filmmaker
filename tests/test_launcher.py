"""Custom C++/Qt6 portable SFM Launcher CLI and launch-plan verification.

Base-game availability is checked against fake Steam trees: SFM_STEAM_ROOT makes the launcher read
only that root (its steamapps/libraryfolders.vdf and appmanifest_<id>.acf files), never the
machine's real Steam registry entries, and the SFM_*_CONTENT overrides are cleared unless a test
sets them.
"""
from __future__ import annotations

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

from sfm_game import DIST, ROOT

LAUNCHER = DIST / "SFM Launcher.exe"
CONTENT_VARS = ("SFM_TF2_CONTENT", "SFM_PORTAL2_CONTENT", "SFM_HL2_CONTENT", "SFM_CSGO_CONTENT", "SFM_RETAIL_GAME",
                "SFM_STEAM_ROOT")

# What each profile mounts (launcher_ui.cpp kGameSpecs / contentRowsFor).
TF2 = dict(appid=440, installdir="Team Fortress 2", files=("tf/tf2_misc_dir.vpk", "tf/tf2_textures_dir.vpk"))
PORTAL2 = dict(appid=620, installdir="Portal 2", files=("portal2/pak01_dir.vpk", "portal2_dlc1/pak01_dir.vpk",
                                                       "portal2_dlc2/pak01_dir.vpk", "update/pak01_dir.vpk"))
HL2 = dict(appid=220, installdir="Half-Life 2", files=("hl2/hl2_misc_dir.vpk", "hl2/hl2_pak_dir.vpk",
                                                      "hl2/hl2_textures_dir.vpk", "episodic/ep1_pak_dir.vpk",
                                                      "ep2/ep2_pak_dir.vpk"))
# The separate Episode apps install into a "Half-Life 2" folder of their own library.
EP1 = dict(appid=380, installdir="Half-Life 2", files=("episodic/ep1_pak_dir.vpk", "episodic/ep1_sound_vo_english_dir.vpk"))
EP2 = dict(appid=420, installdir="Half-Life 2", files=("ep2/ep2_pak_dir.vpk",))
SFM = dict(appid=1840, installdir="SourceFilmmaker", files=("game/tf_movies/gameinfo.txt",))
UNICODE_LIBRARY = "Biblioth\u00e8que Steam \u2603 \u96ea"


def vdf(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


class FakeSteam:
    """A Steam root with libraries and app manifests, written the way Steam writes them."""

    def __init__(self, base: Path, old_library_format: bool = False):
        self.root = base / "Steam"
        (self.root / "steamapps").mkdir(parents=True)
        self.libraries = [self.root]
        self.old_format = old_library_format
        self._write_library_folders()

    def add_library(self, path: Path) -> Path:
        (path / "steamapps").mkdir(parents=True, exist_ok=True)
        self.libraries.append(path)
        self._write_library_folders()
        return path

    def _write_library_folders(self):
        if self.old_format:
            body = '\t"TimeNextStatsReport"\t\t"1700000000"\n\t"ContentStatsID"\t\t"-1"\n'
            body += "".join(f'\t"{i}"\t\t{vdf(str(lib))}\n' for i, lib in enumerate(self.libraries[1:], 1))
            text = '"LibraryFolders"\n{\n' + body + "}\n"
        else:
            body = "".join(f'\t"{i}"\n\t{{\n\t\t"path"\t\t{vdf(str(lib))}\n\t\t"label"\t\t""\n'
                           f'\t\t"apps"\n\t\t{{\n\t\t}}\n\t}}\n' for i, lib in enumerate(self.libraries))
            text = '"libraryfolders"\n{\n' + body + "}\n"
        (self.root / "steamapps/libraryfolders.vdf").write_text(text, encoding="utf-8")

    def install(self, game: dict, library: Path | None = None, state_flags: int = 4,
                skip_files: tuple = ()) -> Path:
        lib = library or self.root
        manifest = (f'"AppState"\n{{\n\t"appid"\t\t"{game["appid"]}"\n\t"Universe"\t\t"1"\n'
                    f'\t"name"\t\t{vdf(game["installdir"])}\n\t"StateFlags"\t\t"{state_flags}"\n'
                    f'\t"installdir"\t\t{vdf(game["installdir"])}\n\t"UserConfig"\n\t{{\n\t\t"language"\t\t"english"\n'
                    f'\t}}\n}}\n')
        (lib / "steamapps" / f"appmanifest_{game['appid']}.acf").write_text(manifest, encoding="utf-8")
        install = lib / "steamapps/common" / game["installdir"]
        for rel in game["files"]:
            if rel in skip_files:
                continue
            f = install / rel
            f.parent.mkdir(parents=True, exist_ok=True)
            f.write_bytes(b"\x34\x12\xaa\x55")
        return install


def run_launcher(*args: str, steam_root: Path | None = None, env: dict | None = None,
                 mode: str = "--print-launch-plan") -> subprocess.CompletedProcess:
    e = {k: v for k, v in os.environ.items() if k.upper() not in CONTENT_VARS}
    if steam_root is not None:
        e["SFM_STEAM_ROOT"] = str(steam_root)
    e.update(env or {})
    return subprocess.run(
        [str(LAUNCHER), mode, *args],
        cwd=str(LAUNCHER.parent),
        capture_output=True,
        encoding="utf-8",
        errors="replace",
        timeout=20,
        env=e,
    )


def same_path(a, b) -> bool:
    return os.path.normcase(os.path.realpath(a)) == os.path.normcase(os.path.realpath(b))


# The rows every shipped mod gameinfo.txt lists after its own |gameinfo_path| row.
BUNDLED_ROWS = [("Game", "tf_movies"), ("Game", "tf"), ("Game", "left4dead2_movies"), ("Game", "hl2"),
                ("Game", "workshop")]


def search_rows(text: str) -> list[tuple[str, str]]:
    """(key, value) of each row of a gameinfo.txt's SearchPaths block, quotes and comments removed."""
    body = re.search(r"SearchPaths\s*\{([^}]*)\}", text).group(1)
    return [(m.group(1), m.group(2)) for m in re.finditer(r'(?m)^[ \t]*(\w+)[ \t]+"?([^"\r\n]*?)"?[ \t]*(?://.*)?\r?$', body)]


class TestLauncher(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # Saved user settings (e.g. ForceNoSteam=true) must not affect default-plan checks.
        cls._ini = LAUNCHER.parent / "sfm_launcher.ini"
        cls._ini_bak = cls._ini.with_suffix(".ini.testbak")
        cls._moved = False
        if cls._ini.exists():
            if cls._ini_bak.exists():
                cls._ini_bak.unlink()
            cls._ini.rename(cls._ini_bak)
            cls._moved = True
        # Every game installed: TF2 and Half-Life 2 in a second, non-ASCII library.
        cls._tmp = Path(tempfile.mkdtemp(prefix="sfm_launcher_test_"))
        cls.steam = FakeSteam(cls._tmp / "full")
        cls.library = cls.steam.add_library(cls._tmp / "full" / UNICODE_LIBRARY)
        cls.installs = {
            "tf2": cls.steam.install(TF2, library=cls.library),
            "portal2": cls.steam.install(PORTAL2, state_flags=6),  # installed, update queued
            "hl2": cls.steam.install(HL2, library=cls.library),
        }

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls._tmp, ignore_errors=True)
        if cls._moved:
            if cls._ini.exists():
                cls._ini.unlink()
            cls._ini_bak.rename(cls._ini)

    def tearDown(self):
        self._ini.unlink(missing_ok=True)

    # -- helpers ---------------------------------------------------------------------------------

    def plan(self, *args: str, steam_root: Path | None = None, env: dict | None = None) -> dict:
        res = run_launcher(*args, steam_root=steam_root or self.steam.root, env=env)
        self.assertEqual(res.returncode, 0, f"launcher failed: {res.stderr}")
        return json.loads(res.stdout)

    def fail_plan(self, *args: str, steam_root: Path | None = None, env: dict | None = None) -> str:
        res = run_launcher(*args, steam_root=steam_root or self.steam.root, env=env)
        self.assertNotEqual(res.returncode, 0, f"expected a failure, got plan: {res.stdout[:400]}")
        self.assertEqual(res.stdout.strip(), "")
        return res.stderr

    def ui_state(self, *args: str, steam_root: Path | None = None, env: dict | None = None) -> dict:
        res = run_launcher(*args, steam_root=steam_root or self.steam.root, env=env,
                           mode="--print-ui-state")  # never shown; dist ships only the windows platform plugin
        self.assertEqual(res.returncode, 0, f"launcher failed: {res.stderr}")
        return json.loads(res.stdout)

    def require_built(self, plan: dict, *keys: str):
        for key in keys:
            if not plan["games"][key]["built"]:
                self.skipTest(f"{key} game DLLs are not staged in {DIST}")

    def sync_gameinfo(self, path: Path, *args: str) -> list[tuple[str, str]]:
        """Rewrites path as a launch would (--sync-gameinfo); returns its SearchPaths rows."""
        res = run_launcher(str(path), *args, steam_root=self.steam.root, mode="--sync-gameinfo")
        self.assertEqual(res.returncode, 0, f"launcher failed: {res.stderr}")
        return search_rows(path.read_text(encoding="utf-8"))

    def scratch(self, name: str) -> Path:
        path = self._tmp / f"{self._testMethodName}_{name}"
        shutil.rmtree(path, ignore_errors=True)
        path.mkdir(parents=True)
        return path

    # -- launch policy ---------------------------------------------------------------------------

    def test_default_qt6_plan_and_steam_policy(self):
        plan = self.plan()
        self.assertEqual(Path(plan["executable"]).resolve(), (LAUNCHER.parent / "sfm.exe").resolve())
        self.assertEqual(Path(plan["working_dir"]).resolve(), LAUNCHER.parent.resolve())
        self.assertEqual(plan["editor_mode"], "qt")
        self.assertNotIn("-sfm_vgui", plan["args"])
        self.assertIn("-sfm_externalcursor", plan["args"])
        self.assertEqual(plan["nosteam"], not plan["steam_running"])
        self.assertEqual(plan["will_warn_nosteam"], not plan["steam_running"])
        if plan["nosteam"]:
            self.assertIn("-nosteam", plan["args"])
        else:
            self.assertNotIn("-nosteam", plan["args"])

    def test_explicit_nosteam_skips_warning_and_adds_flag(self):
        plan = self.plan("--nosteam")
        self.assertTrue(plan["nosteam"])
        self.assertFalse(plan["will_warn_nosteam"])
        self.assertIn("-nosteam", plan["args"])

    def test_renderer_selection(self):
        self.assertNotIn("-dx11", self.plan()["args"])
        self.assertEqual(self.plan("--dx11")["args"].count("-dx11"), 1)
        self.assertNotIn("-dx11", self.plan("--dx11", "--dx9")["args"])
        self._ini.write_text("[Launch]\nDX11=true\n", encoding="utf-8")
        self.assertIn("-dx11", self.plan()["args"])
        self.assertNotIn("-dx11", self.plan("-dx9")["args"])
        self._ini.write_text("[Launch]\nCustomArgs=-dx9 -nosound\n", encoding="utf-8")
        args = self.plan("-dx11")["args"]
        self.assertIn("-nosound", args)
        self.assertNotIn("-dx9", args)
        self.assertEqual(args.count("-dx11"), 1)

    def test_graphics_api_dropdown(self):
        ui = self.ui_state()
        self.assertEqual([i["key"] for i in ui["graphics_apis"]], ["dx9", "dx11"])
        self.assertEqual(ui["graphics_api"], "dx9")
        self.assertEqual(self.ui_state("--dx11")["graphics_api"], "dx11")
        self._ini.write_text("[Launch]\nDX11=true\n", encoding="utf-8")  # saved by the old checkbox
        self.assertEqual(self.ui_state()["graphics_api"], "dx11")

    def test_vgui_fallback_flag(self):
        plan = self.plan("--vgui", "--nosteam")
        self.assertEqual(plan["editor_mode"], "vgui")
        self.assertIn("-sfm_vgui", plan["args"])

    def test_vgui_modern_flag(self):
        plan = self.plan("--vgui-modern", "--nosteam")
        self.assertEqual(plan["editor_mode"], "vgui_modern")
        self.assertIn("-sfm_vgui_modern", plan["args"])
        self.assertNotIn("-sfm_vgui", plan["args"])
        self.assertNotIn("-sfm_externalcursor", plan["args"])

    def test_tf_profiles(self):
        self.require_built(self.plan(), "tf2")
        for base, profile in (("tf2", "tf"), ("tf", "tf"), ("tf_movies", "tf_movies")):
            args = self.plan("--game", "usermod", "--base-game", base, "--nosteam")["args"]
            self.assertEqual(args.count("-sfm_tf_profile"), 1)
            self.assertEqual(args[args.index("-sfm_tf_profile") + 1], profile)

    def test_modern_tf_shortcut_overrides_offline_mode(self):
        self.require_built(self.plan(), "tf2")
        script = (DIST / "Launch TF2.cmd").read_text(encoding="utf-8")
        flags = script.split('"%~dp0SFM Launcher.exe"', 1)[1].split("%*", 1)[0].split()
        self.assertIn("--direct", flags)
        plan = self.plan("--nosteam", *flags)
        self.assertEqual(plan["base_game"], "tf2")
        self.assertEqual(plan["mod"], "tf")
        self.assertEqual(plan["args"][plan["args"].index("-game") + 1], "tf")
        self.assertEqual(plan["args"][plan["args"].index("-sfm_tf_profile") + 1], "tf")
        self.assertEqual(plan["editor_mode"], "qt")
        self.assertEqual(plan["nosteam"], not plan["steam_running"])
        self.assertEqual(plan["will_warn_nosteam"], not plan["steam_running"])
        self.assertNotIn("--steam", plan["args"])

    def test_portal2_profile_and_session_arg(self):
        self.require_built(self.plan(), "portal2")
        plan = self.plan("--game", "portal2", "--base-game", "portal2", "--nosteam", "demo_shot.dmx")
        self.assertEqual(plan["mod"], "portal2")
        self.assertEqual(plan["base_game"], "portal2")
        self.assertNotIn("-sfm_tf_profile", plan["args"])
        self.assertIn("-game", plan["args"])
        self.assertIn("portal2", plan["args"])
        self.assertIn("-sfm_loadsession", plan["args"])
        self.assertIn("demo_shot.dmx", plan["args"])

    def test_sdk_game_rows_outrank_bundled_rows(self):
        """portal2 / hl2 mount the retail game right after the mod's own row, ahead of the
        bundled TF rows, so e.g. materials/console/background01 is the game's own. A gameinfo an
        older launcher wrote (retail rows last) is reordered; a current one is left byte for byte."""
        plan = self.plan()
        if not any(plan["games"][key]["built"] for key in ("portal2", "hl2")):
            self.skipTest(f"neither Portal 2 nor HL2 game DLLs are staged in {DIST}")
        for key, mod in (("portal2", "portal2"), ("hl2", "hl2")):
            if not plan["games"][key]["built"]:
                continue
            with self.subTest(key):
                retail = [("Game", row) for row in plan["games"][key]["content_rows"]]
                self.assertTrue(retail)
                asset = (ROOT / "assets" / mod / "gameinfo.txt").read_text(encoding="utf-8")
                game_bin = ("GameBin", f"bin/sdk-games/{key}")
                want = [game_bin, ("Game", "|gameinfo_path|.")] + retail + BUNDLED_ROWS
                # Shipped file, and the layout older launchers wrote: GameBin first, retail rows last.
                old = asset.replace("\t\t\tGame\t\t\t\t|gameinfo_path|.",
                                    f'\t\t\tGameBin\t\t"{game_bin[1]}"\n\t\t\tGame\t\t\t\t|gameinfo_path|.')
                old = old.replace("\t\t\tGame\t\t\t\tworkshop\n", "\t\t\tGame\t\t\t\tworkshop\n" +
                                  "".join(f'\t\t\tGame\t\t"{row}"\n' for _, row in retail))
                self.assertNotEqual(old, asset)
                for name, text in (("shipped", asset), ("retail_last", old)):
                    gi = self.scratch(f"{key}_{name}") / "gameinfo.txt"
                    gi.write_text(text, encoding="utf-8")
                    rows = self.sync_gameinfo(gi, "--game", mod, "--base-game", key)
                    self.assertEqual(rows, want, name)
                    once = gi.read_bytes()
                    self.assertEqual(self.sync_gameinfo(gi, "--game", mod, "--base-game", key), want, name)
                    self.assertEqual(gi.read_bytes(), once, f"{name}: second sync changed the file")
                    # A TF session (usermod, whose game can change) drops the retail rows and keeps
                    # the rest in place.
                    rows = self.sync_gameinfo(gi, "--game", "usermod", "--base-game", "tf_movies")
                    self.assertEqual(rows, [game_bin, ("Game", "|gameinfo_path|.")] + BUNDLED_ROWS, name)

    # -- mods ------------------------------------------------------------------------------------

    def test_named_mods_lock_their_base_game(self):
        games = self.plan()["games"]
        mods = {i["key"] for i in self.ui_state()["mods"]}
        self.assertLessEqual({"usermod", "tf", "portal2", "hl2"}, mods)
        self.assertFalse({m for m in mods if m.startswith("sfm_")}, mods)
        for mod, base in (("tf", "tf2"), ("portal2", "portal2"), ("hl2", "hl2")):
            if not games[base]["built"]:
                continue
            with self.subTest(mod):
                self.assertEqual(self.plan("--game", mod)["base_game"], base)
                ui = self.ui_state("--game", mod)
                self.assertEqual((ui["mod"], ui["base_game"], ui["base_game_locked"]), (mod, base, True))
                # Saved with another game chosen for usermod: still its own game.
                self._ini.write_text(f"[Launch]\nMod={mod}\nBaseGame=tf_movies\n", encoding="utf-8")
                self.assertEqual(self.plan()["base_game"], base)
                self.assertEqual(self.plan("--game", "usermod")["base_game"], "tf_movies")
                # Asking for another game: refused for a named mod, usermod when the mod was only saved.
                self.assertIn(f"The {mod} mod always runs", self.fail_plan("--game", mod, "--base-game", "tf_movies"))
                other = self.plan("--base-game", "tf_movies")
                self.assertEqual((other["mod"], other["base_game"]), ("usermod", "tf_movies"))
                self._ini.unlink()
        ui = self.ui_state()
        self.assertEqual((ui["mod"], ui["base_game"], ui["base_game_locked"]), ("usermod", "tf_movies", False))
        self.require_built({"games": games}, "hl2")
        ui = self.ui_state("--game", "usermod", "--base-game", "hl2")
        self.assertEqual((ui["mod"], ui["base_game"], ui["base_game_locked"]), ("usermod", "hl2", False))

    def test_old_mod_names_still_work(self):
        games = self.plan()["games"]
        for old, new in (("sfm_portal2", "portal2"), ("sfm_hl2", "hl2")):
            if not games[new]["built"]:
                continue
            with self.subTest(old):
                plan = self.plan("--game", old)
                self.assertEqual((plan["mod"], plan["base_game"]), (new, new))
                # Older launchers saved that mod's game as BaseGame; usermod does not inherit it.
                self._ini.write_text(f"[Launch]\nMod={old}\nBaseGame={new}\n", encoding="utf-8")
                plan = self.plan()
                self.assertEqual((plan["mod"], plan["base_game"]), (new, new))
                self.assertEqual(self.plan("--game", "usermod")["base_game"], "tf_movies")
                self._ini.unlink()

    # -- install folders and mounts ---------------------------------------------------------------

    def write_settings(self, install_dirs: dict | None = None, mounts: list | None = None, launch: str = ""):
        esc = lambda p: str(p).replace("\\", "\\\\")
        text = f"[Launch]\n{launch}\n"
        if install_dirs:
            text += "[InstallDirs]\n" + "".join(f'{k}="{esc(v)}"\n' for k, v in install_dirs.items())
        if mounts:
            text += "[Mounts]\n" + "".join(f'{i}\\Path="{esc(p)}"\n{i}\\Enabled={str(on).lower()}\n'
                                           f'{i}\\Override={str(over).lower()}\n'
                                           for i, (p, on, over) in enumerate(mounts, 1)) + f"size={len(mounts)}\n"
        self._ini.write_text(text, encoding="utf-8")

    def test_only_retail_sfm_installed(self):
        steam = FakeSteam(self.scratch("steam"))
        install = steam.install(SFM)
        plan = self.plan(steam_root=steam.root)
        self.assertTrue(plan["sfm"]["found"])
        self.assertTrue(same_path(plan["sfm"]["game_dir"], install / "game"))
        ui = self.ui_state(steam_root=steam.root)
        for bases in (ui["base_games"], ui["mount_editor"]["base_games"]):
            self.assertEqual({i["key"]: i["enabled"] for i in bases},
                             {"tf2": False, "tf_movies": True, "portal2": False, "hl2": False})
        self.assertEqual([i["key"] for i in ui["mount_editor"]["base_games"] if i["selected"]], ["tf_movies"])
        self.assertEqual({i["key"] for i in ui["mods"] if i["key"] in ("tf", "portal2", "hl2") and i["enabled"]}, set())
        for mod in ("tf", "portal2", "hl2"):
            self.assertIn("is not available", self.fail_plan("--game", mod, steam_root=steam.root))

    def test_manual_install_folders(self):
        steam = FakeSteam(self.scratch("steam"))
        away = FakeSteam(self.scratch("elsewhere"))  # only its folders are used, Steam is not told
        dirs = {"tf2": away.install(TF2), "hl2": away.install(HL2),
                "portal2": away.install(PORTAL2) / "portal2",  # the content folder works too
                "sfm": away.install(SFM)}
        self.write_settings(dirs)
        plan = self.plan(steam_root=steam.root)
        self.assertEqual((plan["sfm"]["found"], plan["sfm"]["source"]), (True, "manual"))
        want = {"SFM_RETAIL_GAME": dirs["sfm"] / "game"}
        for key, var, sub in (("tf2", "SFM_TF2_CONTENT", "tf"), ("portal2", "SFM_PORTAL2_CONTENT", "portal2"),
                              ("hl2", "SFM_HL2_CONTENT", "hl2")):
            g = plan["games"][key]
            if g["built"]:
                self.assertEqual((g["available"], g["source"]), (True, "manual"), g["reason"])
                want[var] = (dirs[key] if key != "portal2" else dirs[key].parent) / sub
        self.assertEqual(set(plan["environment"]), set(want))
        for var, path in want.items():
            self.assertTrue(same_path(plan["environment"][var], path), (var, plan["environment"][var]))
        # An environment variable wins and is passed on untouched.
        plan = self.plan(steam_root=steam.root, env={"SFM_TF2_CONTENT": str(self.installs["tf2"] / "tf")})
        self.assertNotIn("SFM_TF2_CONTENT", plan["environment"])
        self.assertTrue(same_path(plan["games"]["tf2"]["install_dir"], self.installs["tf2"]))
        # A wrong folder is reported, not quietly replaced by the Steam copy.
        self.write_settings({"tf2": self.scratch("empty")})
        tf2 = self.plan()["games"]["tf2"]
        self.assertFalse(tf2["available"])
        self.assertIn("The folder set for Team Fortress 2", tf2["reason"])
        self.assertEqual(self.plan()["environment"], {})

    def test_user_mounts(self):
        base = self.scratch("mounts")
        top, low, off = (base / n for n in ("my overrides", "extra", "off"))
        for d in (top, low, off):
            (d / "materials").mkdir(parents=True)
        vpk = base / "pack_dir.vpk"
        vpk.write_bytes(b"\x34\x12\xaa\x55")
        self.write_settings(mounts=[(low, True, False), (vpk, True, False), (off, False, False),
                                    (base / "gone", True, False), (top, True, True)])
        shown = self.ui_state()["mount_editor"]["mounts"]
        self.assertEqual([Path(m["path"]).name for m in shown], ["extra", "pack_dir.vpk", "off", "gone", "my overrides"])
        self.assertIn("Folder not found", shown[3]["status"])
        games = self.plan()["games"]
        for mod, key in (("usermod", "tf_movies"), ("tf", "tf2"), ("portal2", "portal2"), ("hl2", "hl2")):
            if not games[key]["built"]:
                continue
            with self.subTest(mod):
                gi = self.scratch(mod) / "gameinfo.txt"
                shutil.copyfile(ROOT / "assets" / mod / "gameinfo.txt", gi)
                before = gi.read_bytes()
                sdk = key in ("portal2", "hl2")
                want = [("GameBin", f"bin/sdk-games/{key}")] if sdk else []
                want += [("Game", "|gameinfo_path|."), ("Game", str(top))]
                want += [("Game", row) for row in games[key].get("content_rows", [])] if sdk else []
                want += BUNDLED_ROWS + [("Game", str(low)), ("Game", str(vpk))]
                self.assertEqual(self.sync_gameinfo(gi, "--game", mod), want)
                once = gi.read_bytes()
                self.assertEqual(self.sync_gameinfo(gi, "--game", mod), want)
                self.assertEqual(gi.read_bytes(), once, "second sync changed the file")
                # Removing the mounts leaves nothing behind.
                saved = self._ini.read_bytes()
                self._ini.unlink()
                rows = self.sync_gameinfo(gi, "--game", mod)
                self.assertEqual(rows, [w for w in want if w[1] not in (str(top), str(low), str(vpk))])
                if not sdk:
                    self.assertEqual(gi.read_bytes().split(), before.split())
                self._ini.write_bytes(saved)

    # -- base-game availability ------------------------------------------------------------------

    def test_availability_from_fake_steam_tree(self):
        plan = self.plan()
        steam = plan["steam"]
        self.assertEqual(steam["source"], "SFM_STEAM_ROOT")
        self.assertTrue(steam["found"])
        self.assertTrue(any(same_path(lib, self.library) for lib in steam["libraries"]), steam["libraries"])
        games = plan["games"]
        self.assertEqual(set(games), {"tf2", "tf_movies", "portal2", "hl2"})
        self.assertTrue(games["tf_movies"]["available"])
        self.assertEqual(games["tf_movies"]["source"], "bundled")
        for key, appid in (("tf2", 440), ("portal2", 620), ("hl2", 220)):
            g = games[key]
            self.assertEqual(g["app_id"], appid)
            self.assertTrue(g["manifest_found"], key)
            self.assertTrue(same_path(g["install_dir"], self.installs[key]), (key, g["install_dir"]))
            self.assertEqual(g["missing"], [], key)
            if g["built"]:
                self.assertTrue(g["available"], (key, g["reason"]))
                self.assertEqual(g["source"], "steam")
            else:
                self.assertFalse(g["available"])
                self.assertIn("Not built", g["reason"])
        self.assertEqual(games["portal2"]["state_flags"], 6)
        self.assertEqual(sorted(games["hl2"]["extras"]), ["Episode One", "Episode Two"])

    def test_partial_installs_are_unavailable(self):
        base = self.scratch("steam")
        steam = FakeSteam(base)
        steam.install(TF2, state_flags=1026)  # update running, not fully installed
        steam.install(PORTAL2, skip_files=("portal2/pak01_dir.vpk",))
        steam.install(HL2, state_flags=4, skip_files=("episodic/ep1_pak_dir.vpk", "ep2/ep2_pak_dir.vpk"))
        games = self.plan(steam_root=steam.root)["games"]
        tf2 = games["tf2"]
        self.assertFalse(tf2["available"])
        self.assertEqual(tf2["state_flags"], 1026)
        self.assertIn("Finish installing or updating Team Fortress 2 in Steam", tf2["reason"])
        p2 = games["portal2"]
        self.assertFalse(p2["available"])
        self.assertEqual(p2["missing"], ["portal2\\pak01_dir.vpk"])
        self.assertIn("verify its files in Steam", p2["reason"])
        hl2 = games["hl2"]
        self.assertEqual(hl2["extras"], [])  # the Episodes are optional
        if hl2["built"]:
            self.assertTrue(hl2["available"], hl2["reason"])
        self.assertTrue(games["tf_movies"]["available"])

    def test_episodes_installed_as_their_own_apps(self):
        base = self.scratch("steam")
        steam = FakeSteam(base)
        hl2_install = steam.install(HL2, skip_files=("episodic/ep1_pak_dir.vpk", "ep2/ep2_pak_dir.vpk"))
        ep1_install = steam.install(EP1, library=steam.add_library(base / "Episode One Library"))
        steam.install(EP2, state_flags=2, skip_files=EP2["files"])  # stale manifest beside HL2
        ep2_install = steam.install(EP2, library=steam.add_library(base / "Episode Two Library \u00e9"))
        plan = self.plan(steam_root=steam.root)
        hl2 = plan["games"]["hl2"]
        self.assertTrue(same_path(hl2["install_dir"], hl2_install))
        self.assertEqual(sorted(hl2["extras"]), ["Episode One", "Episode Two"])
        parts = hl2["part_installs"]
        self.assertEqual(set(parts), {"episodic", "ep2"})
        self.assertTrue(same_path(parts["episodic"], ep1_install), parts)
        self.assertTrue(same_path(parts["ep2"], ep2_install), parts)
        self.require_built(plan, "hl2")
        rows = hl2["content_rows"]
        expected = [ep2_install / "ep2/ep2_pak_dir.vpk",
                    ep1_install / "episodic/ep1_sound_vo_english_dir.vpk", ep1_install / "episodic/ep1_pak_dir.vpk",
                    hl2_install / "hl2/hl2_pak_dir.vpk", hl2_install / "hl2/hl2_textures_dir.vpk",
                    hl2_install / "hl2/hl2_misc_dir.vpk",
                    ep2_install / "ep2", ep1_install / "episodic", hl2_install / "hl2"]
        self.assertEqual(len(rows), len(expected), rows)
        for row, want in zip(rows, expected):
            self.assertTrue(same_path(row, want), (row, want))

        # An Episode app that is still installing is ignored; one inside the HL2 folder wins.
        base = self.scratch("steam_partial")
        steam = FakeSteam(base)
        steam.install(HL2, skip_files=("episodic/ep1_pak_dir.vpk",))
        steam.install(EP1, library=steam.add_library(base / "Other"), state_flags=1026)
        hl2 = self.plan(steam_root=steam.root)["games"]["hl2"]
        self.assertEqual(hl2["extras"], ["Episode Two"])
        self.assertEqual(hl2["part_installs"], {})

    def test_missing_games_explain_how_to_get_them(self):
        steam = FakeSteam(self.scratch("steam"))
        games = self.plan(steam_root=steam.root)["games"]
        for key, name in (("tf2", "Team Fortress 2"), ("portal2", "Portal 2"), ("hl2", "Half-Life 2")):
            self.assertFalse(games[key]["available"])
            self.assertFalse(games[key]["manifest_found"])
            self.assertEqual(games[key]["reason"], f"Install {name} in Steam")

    def test_missing_steam(self):
        plan = self.plan(steam_root=self._tmp / "no_such_steam")
        self.assertFalse(plan["steam"]["found"])
        for key in ("tf2", "portal2", "hl2"):
            self.assertFalse(plan["games"][key]["available"])
            self.assertIn("Steam was not found", plan["games"][key]["reason"])
        self.assertTrue(plan["games"]["tf_movies"]["available"])

    def test_explicit_unavailable_base_game_fails(self):
        steam = FakeSteam(self.scratch("steam"))
        for args, name in ((("--base-game", "tf2"), "Team Fortress 2"),
                           (("--base-game", "tf", "--direct"), "Team Fortress 2"),
                           (("--game", "portal2", "--base-game", "portal2"), "Portal 2"),
                           (("--game", "portal2"), "Portal 2"),
                           (("--game", "hl2"), "Half-Life 2")):
            err = self.fail_plan(*args, steam_root=steam.root)
            self.assertIn(f"{name} is not available", err)
            self.assertIn(f"Install {name} in Steam", err)
        self.assertIn("Unknown base game", self.fail_plan("--base-game", "csgo", steam_root=steam.root))
        # TF Movies needs nothing from Steam.
        self.assertEqual(self.plan("--base-game", "tf_movies", steam_root=steam.root)["base_game"], "tf_movies")

    def test_only_tf2_installed(self):
        # The common real-world split: TF2 present, Portal 2 and Half-Life 2 never installed.
        steam = FakeSteam(self.scratch("steam"))
        steam.install(TF2)
        plan = self.plan(steam_root=steam.root)
        games = plan["games"]
        if games["tf2"]["built"]:
            self.assertTrue(games["tf2"]["available"], games["tf2"]["reason"])
        self.assertTrue(games["tf_movies"]["available"])
        for key, name in (("portal2", "Portal 2"), ("hl2", "Half-Life 2")):
            g = games[key]
            self.assertFalse(g["manifest_found"], key)
            self.assertFalse(g["available"], key)
            self.assertIn(name, g["reason"])
        for args, name in ((("--base-game", "portal2"), "Portal 2"), (("--game", "portal2"), "Portal 2"),
                           (("--base-game", "hl2"), "Half-Life 2"), (("--game", "hl2"), "Half-Life 2")):
            self.assertIn(f"{name} is not available", self.fail_plan(*args, steam_root=steam.root))
        if games["tf2"]["built"]:
            self.assertEqual(self.plan("--base-game", "tf2", steam_root=steam.root)["base_game"], "tf2")

    def test_gui_greys_out_games_that_are_not_installed(self):
        # The GUI combo boxes must agree with detection: TF2 only -> Portal 2, HL2 and their mods disabled.
        steam = FakeSteam(self.scratch("steam"))
        steam.install(TF2)
        games = self.plan(steam_root=steam.root)["games"]
        ui = self.ui_state(steam_root=steam.root)
        base = {i["key"]: i for i in ui["base_games"]}
        self.assertEqual(set(base), {"tf2", "tf_movies", "portal2", "hl2"})
        for key, g in games.items():
            self.assertEqual(base[key]["enabled"], g["available"], (key, base[key]))
        self.assertFalse(base["portal2"]["enabled"])
        self.assertFalse(base["hl2"]["enabled"])
        self.assertTrue(base["tf_movies"]["enabled"])
        self.assertIn(ui["base_game"], [k for k, g in games.items() if g["available"]])
        mods = {i["key"]: i for i in ui["mods"]}
        for mod, name in (("portal2", "Portal 2"), ("hl2", "Half-Life 2")):
            if mod in mods:
                self.assertFalse(mods[mod]["enabled"], mods[mod])
                self.assertIn(name, mods[mod]["tooltip"])
        self.assertNotIn(ui["mod"], ("portal2", "hl2"))
        # Everything installed -> everything that is built is enabled.
        full = self.ui_state()
        full_games = self.plan()["games"]
        for item in full["base_games"]:
            self.assertEqual(item["enabled"], full_games[item["key"]]["available"], item)
        for item in full["mods"]:
            if item["key"] in ("portal2", "hl2"):
                want = full_games["portal2" if item["key"] == "portal2" else "hl2"]["available"]
                self.assertEqual(item["enabled"], want, item)

    def test_content_override_counts_as_installed(self):
        steam = FakeSteam(self.scratch("steam"))
        content = self.scratch("override") / "Portal 2 \u00fc" / "portal2"
        content.mkdir(parents=True)
        (content / "pak01_dir.vpk").write_bytes(b"\x34\x12\xaa\x55")
        env = {"SFM_PORTAL2_CONTENT": str(content)}
        plan = self.plan(steam_root=steam.root, env=env)
        p2 = plan["games"]["portal2"]
        self.assertTrue(same_path(p2["content_dir"], content))
        self.require_built(plan, "portal2")
        self.assertTrue(p2["available"], p2["reason"])
        self.assertEqual(p2["source"], "override")
        self.assertEqual(self.plan("--base-game", "portal2", steam_root=steam.root, env=env)["base_game"], "portal2")
        # An override naming a missing folder does not apply.
        err = self.fail_plan("--base-game", "portal2", steam_root=steam.root,
                             env={"SFM_PORTAL2_CONTENT": str(content.parent / "nope")})
        self.assertIn("SFM_PORTAL2_CONTENT does not name an existing folder", err)

    def test_saved_unavailable_preference_falls_back_to_tf_movies(self):
        steam = FakeSteam(self.scratch("steam"))
        self._ini.write_text("[Launch]\nMod=sfm_hl2\nBaseGame=hl2\n", encoding="utf-8")
        plan = self.plan(steam_root=steam.root)
        self.assertEqual(plan["base_game"], "tf_movies")
        self.assertEqual(plan["base_game_requested"], "hl2")
        self.assertEqual(plan["mod"], "usermod")
        self.assertIn("Half-Life 2 is not available", plan["base_game_notice"])
        self.assertIn("Using TF Movies instead", plan["base_game_notice"])
        self.assertEqual(plan["args"][plan["args"].index("-sfm_tf_profile") + 1], "tf_movies")
        # An explicit choice on the command line still wins over the saved one, and fails.
        self.fail_plan("--base-game", "hl2", steam_root=steam.root)

    def test_default_without_saved_preference_falls_back_silently(self):
        steam = FakeSteam(self.scratch("steam"))
        plan = self.plan(steam_root=steam.root)
        self.assertEqual(plan["base_game"], "tf_movies")
        self.assertEqual(plan["base_game_notice"], "")
        # usermod starts on legacy TF whatever else is installed.
        full = self.plan()
        self.assertEqual((full["mod"], full["base_game"], full["base_game_notice"]), ("usermod", "tf_movies", ""))

    def test_old_library_folder_format(self):
        base = self.scratch("steam")
        steam = FakeSteam(base, old_library_format=True)
        lib = steam.add_library(base / "Other Library")
        install = steam.install(TF2, library=lib)
        tf2 = self.plan(steam_root=steam.root)["games"]["tf2"]
        self.assertTrue(tf2["manifest_found"])
        self.assertTrue(same_path(tf2["install_dir"], install))

    def test_stale_manifest_in_another_library_is_skipped(self):
        base = self.scratch("steam")
        steam = FakeSteam(base)
        steam.install(PORTAL2, state_flags=2, skip_files=PORTAL2["files"])  # leftover in the root library
        lib = steam.add_library(base / "Second")
        install = steam.install(PORTAL2, library=lib)
        p2 = self.plan(steam_root=steam.root)["games"]["portal2"]
        self.assertTrue(same_path(p2["install_dir"], install))
        self.assertEqual(p2["missing"], [])

    def test_malformed_steam_files_are_tolerated(self):
        base = self.scratch("steam")
        steam = FakeSteam(base)
        apps = steam.root / "steamapps"
        (apps / "libraryfolders.vdf").write_bytes(
            b'"libraryfolders"\n{\n\t"0"\n\t{\n\t\t"path"\t\t"' + str(steam.root).replace("\\", "\\\\").encode("utf-8")
            + b'"\n\t}\n\t}}}{{ "1" { "path" "C:\\\\no\\\\such\\\\\xff\xfe library" \n\t"2" "unterminated')
        # Missing StateFlags, unterminated section.
        (apps / "appmanifest_440.acf").write_text('"AppState"\n{\n\t"appid"\t"440"\n\t"installdir"\t"Team Fortress 2"\n',
                                                  encoding="utf-8")
        # Escaping installdir.
        (apps / "appmanifest_620.acf").write_text('"AppState" { "appid" "620" "StateFlags" "4" "installdir" "..\\\\..\\\\x" }',
                                                  encoding="utf-8")
        # Wrong app id, then binary junk.
        (apps / "appmanifest_220.acf").write_text('"AppState" { "appid" "999" "StateFlags" "4" "installdir" "Half-Life 2" }',
                                                  encoding="utf-8")
        (apps / "appmanifest_1840.acf").write_bytes(bytes(range(256)) * 8)
        plan = self.plan(steam_root=steam.root)
        games = plan["games"]
        self.assertTrue(games["tf2"]["manifest_found"])
        self.assertEqual(games["tf2"]["state_flags"], 0)
        self.assertIn("Finish installing", games["tf2"]["reason"])
        self.assertFalse(games["portal2"]["manifest_found"])
        self.assertFalse(games["hl2"]["manifest_found"])
        for key in ("tf2", "portal2", "hl2"):
            self.assertFalse(games[key]["available"])
        self.assertTrue(games["tf_movies"]["available"])


if __name__ == "__main__":
    unittest.main()

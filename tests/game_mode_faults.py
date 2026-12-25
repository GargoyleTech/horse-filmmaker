"""Live checks of Game Mode fixes (save, props, guns, bodies, levels, portal2 elevator).

    python tests/game_mode_faults.py [check...]     SFM_TEST_GAMES selects profiles
Requires Windows, psutil and pywin32. Portal 2 elevator checks script selection (no Bink player).
"""
from __future__ import annotations

import contextlib
import re
import shutil
import struct
import sys
import time
from pathlib import Path

import live_game as lg
import memory_stress as ms
import sandbox
import sfm_game as sg
from client_bodies import Bodies

OUTPUT = sg.ROOT / "build/game_mode_faults"
STEP, SCRIPT = "sfm_test_step", "sfm_test_script"
KEY = "J"
TF_JOIN = ("jointeam red;joinclass scout;hidepanel all", "hidepanel all")

# The made levels: a flat, open place of d1_canals_02 without the map's own actors.
ARENA_MAP = "d1_canals_02"
ARENA, NEXT = "sfm_test_arena", "sfm_test_next"
MARK = "sfm_test_mark"
START = (2896, -2272, -640)
KEEP = ("worldspawn", "light_environment", "env_sun", "env_fog_controller", "shadow_control")
# Two models: the plain name of the second one must not be in the level at all.
PROP, DOT_PROP = "models/props_junk/metalbucket02a.mdl", "./models/props_c17/oildrum001.mdl"
SOLDIER = {"model": "models/combine_soldier.mdl", "NumGrenades": 0}
GUNS = {name: ("npc_combine_s", "weapon_" + weapon, SOLDIER) for name, weapon in
        {"smg": "smg1", "ar2": "ar2", "shotgun": "shotgun"}.items()}
GUN_SECONDS = 6
BODY_SECONDS = 5.0
BODY_HEIGHT = (-8, 40)  # of a body's middle over the feet of someone standing on the same floor: never lower, and in the end no higher

ELEVATOR_MAP, ELEVATOR_FILM = "sp_a2_laser_intro", r"media\laser_portal.bik"


def entity(classname: str, **keys) -> list[tuple[str, str]]:
    return [("classname", classname), *((k, str(v)) for k, v in keys.items())]


def near(dx: float = 0, dy: float = 0, dz: float = 0) -> str:
    return f"{START[0] + dx} {START[1] + dy} {START[2] + dz}"


def map_entities(data: bytes) -> list[list[tuple[str, str]]]:
    offset, size = struct.unpack_from("<ii", data, 8)
    text = data[offset:offset + size].split(b"\0")[0].decode("latin1")
    return [re.findall(r'"([^"]*)"\s+"([^"]*)"', block) for block in re.findall(r"\{([^{}]*)\}", text)]


def with_entities(data: bytes, entities) -> bytes:
    """The same map with this entity list: the entity lump moves to the end of the file."""
    text = "".join("{\n" + "".join(f'"{k}" "{v}"\n' for k, v in e) + "}\n" for e in entities).encode("latin1") + b"\0"
    out = bytearray(data) + bytes(-len(data) % 4)
    struct.pack_into("<ii", out, 8, len(out), len(text))
    return bytes(out + text)


def made_levels() -> dict[str, bytes]:
    source = next(row / f"maps/{ARENA_MAP}.bsp" for row in sg._content_rows("hl2")
                  if (row / f"maps/{ARENA_MAP}.bsp").is_file())
    data = source.read_bytes()
    own = map_entities(data)
    brush = next(dict(e)["model"] for e in own if dict(e)["classname"] == "trigger_changelevel")

    def level(other: str, extra=()) -> bytes:
        # "newunit" would make the game forget the visited levels, as it should at the start of a chapter.
        return with_entities(data, [[(k, v) for k, v in e if k != "newunit"] for e in own if dict(e)["classname"] in KEEP] + [
            entity("info_player_start", origin=near(), angles="0 90 0", spawnflags=1),
            entity("info_landmark", targetname=MARK, origin=near(dz=8)),
            # Only there to be listed: spawnflag 2 turns its touch off.
            entity("trigger_changelevel", model=brush, map=other, landmark=MARK, spawnflags=2),
            # Restrict transition to props inside this volume.
            entity("trigger_transition", targetname=MARK, model=brush), *extra])

    actors = [
        entity("prop_physics", targetname="test_plain", model=PROP, origin=near(-60, 130, 20)),
        entity("prop_physics", targetname="test_dot", model=DOT_PROP, origin=near(60, 130, 20)),
        entity("env_physexplosion", targetname="test_push", origin=near(0, 130), magnitude=200, radius=400, spawnflags=1),
        entity("prop_physics", targetname="test_taken", model=PROP, origin=near(-150, 0, 20)),
    ]
    npcs = {**{name: (*gun, 200) for name, gun in GUNS.items()}, "body": ("npc_citizen", "", {"citizentype": 1}, 110)}
    for name, (npc, weapon, keys, distance) in npcs.items():
        actors += [entity(npc, targetname=f"test_{name}", origin=near(0, distance, 4), angles="0 270 0",
                          **({"additionalequipment": weapon} if weapon else {}), **keys),
                   entity("point_template", targetname=f"make_{name}", Template01=f"test_{name}", spawnflags=2,
                          origin=near(0, distance, 20))]
    return {f"maps/{ARENA}.bsp": level(NEXT, actors), f"maps/{NEXT}.bsp": level(ARENA)}


def session(map_name: str, folder: Path) -> Path:
    """An empty session of one shot on this map."""
    path = folder / f"{map_name}.dmx"
    ms.write_session(path, [], 0, 0)
    data = path.read_bytes()
    if data.count(b"\0stage\0") != 1:
        raise RuntimeError("the generated session does not name its map once")
    path.write_bytes(data.replace(b"\0stage\0", b"\0" + map_name.encode() + b"\0"))
    return path


class Game:
    """One sfm.exe in Game Mode that runs console commands and server scripts."""

    def __init__(self, profile: sg.Profile, map_name: str = "", files: dict[str, bytes] | None = None):
        self.profile, self.map, self.mod = profile, map_name, sg.DIST / profile.mod
        self.files = {self.mod / name: data for name, data in (files or {}).items()}
        self.output = OUTPUT / "-".join(filter(None, (profile.key, map_name)))  # several may run at once
        self.steps, self.bodies = 0, None

    def __enter__(self):
        self.output.mkdir(parents=True, exist_ok=True)
        cfg, self.saves, self.console = self.mod / "cfg", self.mod / "save", self.mod / "console.log"
        self.step_cfg, self.script_file = cfg / f"{STEP}.cfg", self.mod / f"scripts/vscripts/{SCRIPT}.nut"
        with contextlib.ExitStack() as stack:
            stack.enter_context(self._without_saves())
            stack.enter_context(lg.prepared(self.profile))
            stack.enter_context(lg.restored(cfg / "config.cfg", cfg / "valve.rc", self.step_cfg, self.script_file, *self.files))
            for path, data in {self.step_cfg: b"", self.script_file: b"", **self.files}.items():
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
            rc = cfg / "valve.rc"
            rc.write_text((rc.read_text("utf-8", errors="replace") if rc.is_file() else "") + "\n".join(
                ("// tests/game_mode_faults.py, put back after the run", "volume 0", "sv_cheats 1", "developer 1",
                 f'bind "{KEY.lower()}" "exec {STEP}"')) + "\n", "utf-8")
            self.console_at = self.console.stat().st_size if self.console.is_file() else 0
            self.dumps = set(sg.DIST.glob("sfm_crash_*.mdmp"))
            self.sfm = lg.LiveSfm(self.profile, self.output, extra_args=("-condebug", "-sfm_noautosave"))
            if self.map:
                self.sfm.args[self.sfm.args.index("-sfm_loadsession") + 1] = str(session(self.map, self.output))
            stack.enter_context(self.sfm)
            stack.callback(lambda: (self.output / "console.txt").write_text(self.log(), "utf-8"))
            self.sfm.wait("Qt editor ready: session", 120)
            time.sleep(0.6)
            self.bodies = Bodies(self.sfm.proc.pid, self.profile.dll_dir / "client.dll")
            stack.callback(self.bodies.close)
            self.play()
            self.stack = stack.pop_all()
        return self

    def __exit__(self, *exc):
        return self.stack.__exit__(*exc)

    @contextlib.contextmanager
    def _without_saves(self):
        """The game starts without a ``save`` folder; the one that was there comes back unchanged."""
        aside = self.saves.with_name("save.sfm-test-aside")
        if aside.is_dir():  # left by a run that was killed: that is the original
            shutil.rmtree(self.saves, ignore_errors=True)
        elif self.saves.is_dir():
            self.saves.rename(aside)
        try:
            yield
        finally:
            shutil.rmtree(self.saves, ignore_errors=True)
            if aside.is_dir():
                aside.rename(self.saves)

    # -- driving -------------------------------------------------------------------------------
    def log(self) -> str:
        if not self.console.is_file():
            return ""
        with self.console.open("rb") as file:
            file.seek(self.console_at)
            return file.read().decode(errors="replace").replace("\r\n", "\n")

    def alive(self) -> None:
        self.sfm.alive()
        if new := set(sg.DIST.glob("sfm_crash_*.mdmp")) - self.dumps:
            raise RuntimeError(f"crash dump written: {sorted(p.name for p in new)}")

    def until(self, what: str, test, timeout: float):
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            if got := test():
                return got
            self.alive()
            time.sleep(0.1)
        raise TimeoutError(what)

    def play(self) -> None:
        """F11 in the editor; again if the first one came while the level was still settling."""
        for attempt in range(4):
            at = len(self.sfm.read())
            self.sfm.f11(self.sfm.editor())
            try:
                self.sfm.wait("Game mode active", 8, at)
                break
            except TimeoutError:
                if attempt == 3:
                    raise
        time.sleep(0.8)
        self.window = self.sfm.window(True)
        if self.profile in (sg.TF2, sg.TF_MOVIES):
            from game_mode_hooks import game_console
            for command in TF_JOIN:  # the team and class menus take every other key
                game_console(self.sfm, self.window, self.profile, command)
                time.sleep(1.5)
        self.run("echo ready")

    def post(self, *commands: str) -> int:
        """Start these console commands; returns where their output begins."""
        self.steps += 1
        self.step_cfg.write_text("\n".join((f"echo TEST_{self.steps}_BEGIN", *commands, f"echo TEST_{self.steps}_END")) + "\n")
        for attempt in range(3):
            at = len(self.log())
            self.sfm.key(self.window, ord(KEY))
            with contextlib.suppress(TimeoutError):
                self.until("begin", lambda: f"TEST_{self.steps}_BEGIN" in self.log()[at:], 5)
                return at
        raise TimeoutError(f"the game did not take the key for {commands}")

    def run(self, *commands: str, timeout: float = 20) -> str:
        at = self.post(*commands)
        self.until(f"end of {commands}", lambda: f"TEST_{self.steps}_END" in self.log()[at:], timeout)
        time.sleep(0.15)
        return self.log()[at:]

    def script(self, code: str) -> str:
        """Run Squirrel in the server's script VM and return what it printed."""
        self.script_file.write_text(code)
        return self.run(f"script_execute {SCRIPT}")

    def origin(self, name: str) -> tuple[float, ...] | None:
        """Where the entity with this name (or the player) is; None when there is none."""
        find = 'FindByClassname(null, "player")' if name == "player" else f'FindByName(null, "{name}")'
        text = self.script(f'local e = Entities.{find}; if (e == null) printl("AT|none"); '
                           'else { local o = e.GetOrigin(); printl("AT|" + o.x + " " + o.y + " " + o.z); }')
        found = re.search(r"^AT\|(.*)$", text, re.M)
        if not found:
            raise RuntimeError(f"no answer about {name}: {text[-400:]}")
        return None if found[1] == "none" else tuple(map(float, found[1].split()))

    def change_level(self, command: str) -> None:
        """A command that ends the level: Game Mode ends with it, and F11 enters the new one."""
        at, said = len(self.sfm.read()), self.post(command)

        def arrived():
            if "Level transition ERROR" in self.log()[said:]:
                raise AssertionError(f'"{command}" ended the game: Level transition ERROR')
            return "Client map initialized" in self.sfm.read()[at:]

        self.until(f"the level after {command}", arrived, 90)
        time.sleep(2)
        if "Level transition ERROR" in self.log()[said:]:
            raise AssertionError(f'"{command}" ended the game: Level transition ERROR')
        self.play()
        self.protect(True)

    def protect(self, on: bool) -> None:
        """NPCs leave the player alone, or not. Both commands only toggle, and saves keep the state."""
        def turned(command: str, said: str) -> str:
            at = self.post("sv_cheats 1", command)  # on a busy computer the answer comes after the end mark
            return self.until(f"answer to {command}", lambda: re.search(rf"{said} (ON|OFF)", self.log()[at:]), 20)[1]

        wanted = "ON" if on else "OFF"
        for command, said in (("god", "godmode"), ("notarget", "notarget")):
            expect(turned(command, said) == wanted or turned(command, said) == wanted, f"no {said} {wanted}")


def expect(ok, why: str) -> None:
    if not ok:
        raise AssertionError(why)


# -- hl2 -------------------------------------------------------------------------------------------
def check_save(game: Game) -> str:
    expect(not game.saves.is_dir(), "the save folder is already there")
    said = game.run("save sfm_test_first")
    path = game.saves / "sfm_test_first.sav"
    with contextlib.suppress(TimeoutError):
        game.until("save file", lambda: path.is_file() and path.stat().st_size, 8)
    failed = re.search(r"Save failed.*", said)
    expect(path.is_file() and not failed, failed[0] if failed else "no save file was written")
    return f"{path.stat().st_size} bytes"


def pushed(game: Game, *names: str) -> dict[str, float]:
    """How far each prop moves when the explosion pushes it."""
    before = {n: game.origin(n) for n in names}
    top = dict.fromkeys(names, 0.0)
    game.run("ent_fire test_push Explode")
    end = time.monotonic() + 1.5
    while time.monotonic() < end:
        for name in names:
            now = game.origin(name)
            top[name] = max(top[name], *(abs(a - b) for a, b in zip(now, before[name])))
    return {n: round(v) for n, v in top.items()}


def check_props(game: Game) -> str:
    fresh = pushed(game, "test_plain", "test_dot")
    expect(min(fresh.values()) > 10, f"before saving the props moved only {fresh}")
    time.sleep(2)
    game.saves.mkdir(exist_ok=True)  # its absence is check_save's business
    game.run("save sfm_test_props")
    game.until("save file", (game.saves / "sfm_test_props.sav").is_file, 15)
    time.sleep(1)
    game.change_level("load sfm_test_props")
    loaded = pushed(game, "test_plain", "test_dot")
    expect(min(loaded.values()) > 10, f"moved {fresh} before the save, but {loaded} after loading it")
    return f"moved {fresh} before the save, {loaded} after loading it"


def check_guns(game: Game) -> str:
    health = 'local p = Entities.FindByClassname(null, "player"); printl("HP|" + p.GetHealth()); p.SetHealth(100);'

    def lost() -> int:
        return 100 - int(re.search(r"^HP\|(-?\d+)", game.script(health), re.M)[1])

    lost()
    game.protect(False)
    hurt = {}
    try:
        for name in GUNS:
            game.run(f"ent_fire make_{name} ForceSpawn")
            total, end = 0, time.monotonic() + GUN_SECONDS
            while time.monotonic() < end:
                time.sleep(0.5)
                total += max(0, lost())
            hurt[name] = total
            game.run(f"ent_fire test_{name} Kill")
    finally:
        game.protect(True)
    expect(min(hurt.values()) > 0, f"health lost to each NPC's gun in {GUN_SECONDS} s: {hurt}")
    return f"health lost to each NPC's gun in {GUN_SECONDS} s: {hurt}"


def on_the_ground(game: Game, floor: float, old, seconds: float = BODY_SECONDS, each=lambda: None) -> str:
    """The new body's height above ``floor`` until ``seconds`` have passed; calls ``each`` between looks."""
    heights = []
    start = time.monotonic()
    while time.monotonic() - start < seconds:
        new = [o for o in game.bodies.origins() if all(sum((a - b) ** 2 for a, b in zip(o, q)) > 4 for q in old)]
        if new:
            heights.append(round(min(o[2] for o in new) - floor))
        each()
        game.alive()
        time.sleep(0.2)
    expect(heights, "there was no body")
    course = heights[::max(1, len(heights) // 6)]
    expect(BODY_HEIGHT[0] <= min(heights) and heights[-1] <= BODY_HEIGHT[1], f"height of the body over the floor: {course}, last {heights[-1]}")
    return f"height of the body over the floor: {course}"


def check_bodies(game: Game) -> str:
    floor = game.origin("player")[2]
    game.run("ent_fire make_body ForceSpawn")
    time.sleep(1.5)
    expect(game.origin("test_body"), "the NPC did not appear")
    old = game.bodies.origins()
    game.run("ent_fire test_body SetHealth 0")
    said = on_the_ground(game, floor, old)

    # Another one, saved while its body still falls over.
    game.run("ent_fire make_body ForceSpawn")
    time.sleep(1.5)
    old = game.bodies.origins()
    game.run("ent_fire test_body SetHealth 0")
    game.until("the second body", lambda: len(game.bodies.origins()) > len(old), 5)
    game.saves.mkdir(exist_ok=True)
    game.run("save sfm_test_bodies")
    game.until("save file", (game.saves / "sfm_test_bodies.sav").is_file, 15)
    time.sleep(1)
    game.change_level("load sfm_test_bodies")
    expect(len(game.bodies.origins()) == len(old) + 1, f"{len(game.bodies.origins())} bodies after loading the save, {len(old) + 1} in it")
    return f"{said}; after loading a save: {on_the_ground(game, floor, [])}"


def check_levels(game: Game) -> str:
    game.run("ent_fire test_taken Kill")
    expect(game.origin("test_taken") is None and game.origin("test_plain"), "the props to tell the visited level by are not there")
    game.saves.mkdir(exist_ok=True)
    game.change_level(f"changelevel2 {NEXT} {MARK}")
    expect(game.origin("test_plain") is None, f"{NEXT} has the props of {ARENA}")
    game.change_level(f"changelevel2 {ARENA} {MARK}")
    expect(game.origin("test_plain"), f"back in {ARENA}, its props are missing")
    expect(game.origin("test_taken") is None, f"back in {ARENA}, it is not as it was left")
    game.change_level(f"changelevel2 {NEXT} {MARK}")
    return "there, back and there again; the level is as it was left"


# -- tf2, tf_movies --------------------------------------------------------------------------------
def camera(text: str) -> list[float]:
    return [float(z) for z in re.findall(r"setpos \S+ \S+ (\S+?);", text)]


def check_player_body(game: Game) -> str:
    floor = game.origin("player")[2]
    old, eyes, fell = game.bodies.origins(), [], False
    game.run("kill")
    try:
        body = on_the_ground(game, floor, old, 3.5, lambda: eyes.extend(camera(game.run("getpos"))))
    except AssertionError as e:
        body, fell = str(e), True
    expect(eyes, f"{body}; getpos printed nothing")
    said = f"{body}; of the death camera: {[round(z - floor) for z in eyes[::max(1, len(eyes) // 6)]]}"
    expect(not fell and min(eyes) > floor, said)
    return said


# -- portal2 ---------------------------------------------------------------------------------------
def check_elevator(game: Game) -> str:
    at = len(game.log())
    game.run("ent_fire arrival_elevator-signs_on Trigger")
    time.sleep(2)
    said = game.log()[at:]
    missing = sorted(set(re.findall(r"the index '(\w+)' does not exist", game.log())))
    film = re.search(r"Setting arrival movie to (\S+)", said)
    expect(not missing, f"the script stops at a function that does not exist: {', '.join(missing)}")
    expect(film and film[1] == ELEVATOR_FILM, f"film chosen: {film and film[1]}, expected {ELEVATOR_FILM}")
    return f"the script chose {film[1]}"


CHECKS = {
    "hl2": {"save": check_save, "props": check_props, "guns": check_guns, "bodies": check_bodies, "levels": check_levels},
    "tf2": {"bodies": check_player_body},
    "tf_movies": {"bodies": check_player_body},
    "portal2": {"elevator": check_elevator},
}


def check(profile: sg.Profile, only=()) -> list[str]:
    """Runs the profile's checks in one game and returns what failed. A check that fails does not
    stop the next ones as long as the game still answers."""
    checks = {name: test for name, test in CHECKS[profile.key].items() if not only or name in only}
    if not checks:
        return []
    failures = []
    start = {"hl2": (ARENA, made_levels), "portal2": (ELEVATOR_MAP, dict)}.get(profile.key, ("", dict))
    with Game(profile, start[0], start[1]()) as game:
        if profile == sg.HL2:
            game.protect(True)
        for name, test in checks.items():
            try:
                game.run("echo next")
                result, said = "ok", test(game)
            except (AssertionError, TimeoutError, RuntimeError) as e:
                result, said = "FAIL", f"{type(e).__name__}: {e}" if not isinstance(e, AssertionError) else str(e)
                failures.append(f"{name}: {said}")
            print(f"{profile.key} {name}: {result}: {said}", flush=True)
            if game.sfm.proc.poll() is not None:
                failures.append("the program ended")
                break
    return failures


if __name__ == "__main__":
    sandbox.ensure()
    sys.exit(bool([f for p in sg.selected() if sg.content_available(p) for f in check(p, sys.argv[1:])]))

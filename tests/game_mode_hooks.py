"""Live check of the Game Mode hooks (sfm_game_mode_hooks.h) in each staged profile.

Starts sfm.exe hidden with -sfm_trace_hooks, enters Game Mode with F11 and posts the TF key
fallback keys (F, H, M) to the Game Mode window, then leaves with F11. client.dll and server.dll
each write an "[SFM hooks] enter|leave client|server impl=<name> <hook>=<n> ..." line to
sfm-movie.log on entering and leaving (SfmGameModeHooksReport). ``check`` asserts that the
registered implementation is the profile's and that each hook behaved as designed.

Hooks whose effect needs more than the round trip are exercised as well:
 - GetSoundSpatialization (Portal 2 and HL2): the engine runs its sound system on the silent
   device (-sfm_silent_audio: channels start and spatialize, the mix is discarded and no audio
   endpoint is opened, so nothing is ever heard). Portal 2 places a linked portal pair, whose
   opening sounds run Portal 2's operator stacks; the hook must add listener origins through
   the portals (GetSoundSpatialization.origins). The HL2 default adds none.
 - RemapViewModelParticleEvent (tf2): sfm_tf_scene_weapons gives the Scout Mad Milk, and switching
   to it plays the draw animation whose shared "energydrink_splash" event the TF hook rewrites to
   "energydrink_milk_splash" (tf.drink_from / tf.drink_to).
 - GetRecordedItemTint (tf2): a second Game Mode session is a Record Game take (Record > Record
   Game..., bound to F7 for the run). It stops during its pre-roll, so the session keeps no take,
   but the entity recorder has run the common recording path for the player and its items.
   sfm_tf_scene_wearables gives the Scout a painted cosmetic offline, so the TF hook returns its
   paint and the take records it as sfm_item_tint.

The editor also reports how the engine's client started the sounds the server sent
("[SFM hooks] <when> engine engine.server_entries=..."; cl_main.cpp SfmEngineSoundTrace).
Soundentries travel as their 32-bit name hash, so Portal 2's portal opening sounds, whose emitter
indices are past the old 13-bit limit (8192), start as soundentries with operator stacks and are
heard through the portals instead of falling back to a wave.

Messages only go to windows of the process this test starts (live_game.py). Run directly
(``python tests/game_mode_hooks.py``, SFM_TEST_GAMES selects profiles) or through
test_game_mode_hooks.py. Requires Windows, psutil and pywin32.
"""
from __future__ import annotations

import re
import time
from dataclasses import dataclass, field
from pathlib import Path

import win32con
import win32gui

import live_game as lg
import sfm_game as sg

OUTPUT = sg.ROOT / "build/game_mode_hooks"

# The implementation each profile registers in client.dll and server.dll.
IMPLEMENTATION = {"tf2": "tf", "tf_movies": "tf_movies", "portal2": "portal2", "hl2": "default"}

# Console commands for the run go in cfg/valve.rc: the engine executes it right after config.cfg
# (Host_Init), and dist/ ships none, so "+command" arguments other than cvars never run. The TF
# fallbacks act only on unbound keys; the TF client's default config binds M to open_charinfo.
# A TF listen server greets the player with the MOTD, then the team and class menus, which take
# every key but the console key (CEngineVGui::Key_Event). The first console-key press joins a team
# and class, the second closes the class menu the server opened, as a player would with the mouse.
# valve.rc and config.cfg (which sfm.exe rewrites) are put back after the run (live_game.restored).
RC_LINES = ("unbind m", "unbind f", "unbind h")
TF_RC_LINES = ()
# TF joins through the Game Mode Console (the team and class menus take the keyboard, so a bound
# key would not reach the engine): the join, then the class menu the server opens is closed.
TF_JOIN = ("jointeam red;joinclass scout;hidepanel all", "hidepanel all")
# Modern TF: the Scout's secondary is Mad Milk (definition 222) for this session only, and 2
# switches to it at once, playing its draw animation.
DRINK_DEFINITION = 222
# Offline, the Scout also wears Ye Olde Baker Boy (107, a paintable head cosmetic) in Australium
# Gold (schema "Paint Can 11", 15185211): sfm_tf_scene_wearables, applied at the join's spawn.
WEARABLE_DEFINITION = 107
WEARABLE_TINT = 15185211  # 0xE7B53B, the same on both teams
TF2_RC_LINES = (f'sfm_tf_scene_weapons "-1 {DRINK_DEFINITION}"',
                f'sfm_tf_scene_wearables "{WEARABLE_DEFINITION}:{WEARABLE_TINT}"',
                "hud_fastswitch 1", 'bind "2" "slot2"')
# The stage map is a box with walls at x=+-320 (tests/ui/rounds/round315.py): J opens a linked
# pair facing each other there (the server emits Portal.open_red / Portal.open_blue, entries the
# Portal 2 hook appends past index 8192), K plays a Portal 2 sound script entry with operator
# stacks on the client.
SOUND_KEYS = (("J", ord("J")), ("K", ord("K")))
# The silent device already discards every mix (and live_game refuses an engine without it);
# master volume 0 as well, so even a real device would play nothing.
PORTAL2_RC_LINES = ("volume 0", "sv_cheats 1",
                    'alias sfm_test_portals "portal_place 0 0 319.5 0 54 0 180 0; portal_place 0 1 -319.5 0 54 0 0 0"',
                    'bind "j" "sfm_test_portals"', 'bind "k" "playgamesound Portal.red_rock"')
HL2_RC_LINES = ("volume 0", 'bind "j" "playgamesound Weapon_Pistol.Single"', 'bind "k" "playgamesound Weapon_Pistol.Single"')
KEYS = (("F", ord("F")), ("H", ord("H")), ("M", ord("M")))
# ButtonCode_t of each key (inputsystem/buttoncode.h: KEY_NONE 0, KEY_0..KEY_9 1..10, KEY_A 11).
BUTTON = {name: 11 + ord(name) - ord("A") for name, _ in KEYS}
VK_BACKQUOTE = 0xC0  # VK_OEM_3

# The Record Game take (tf2). Settings the editor reads from ../qt-layout.ini, written for the
# run and put back afterwards: F7 opens Record > Record Game..., the dialog records the players
# and props in first person with the longest pre-roll, so F11 stops the take before its first
# frame and the session is left as it was. Sounds stay off (SFM_QT_SILENT disables them anyway).
QT_LAYOUT = sg.DIST.parent / "qt-layout.ini"
VK_RECORD_GAME = win32con.VK_F7
RECORD_SETTINGS = {
    "MenuBindings": {"RecordGame": "F7"},
    "RecordGameDialog": {
        "recordCameraPos": "true", "recordCameraAng": "true", "recordCameraFOV": "true",
        "recordPlayers": "true", "recordCombatChars": "false", "recordProps": "true",
        "recordMiscEnts": "false", "recordBrushModels": "false", "recordEffects": "false",
        "recordParticles": "false", "recordSprites": "false", "recordSounds": "false",
        "TeleportPlayer": "false", "ViewPlayerCam": "true", "NoClip": "false",
        "WaitForStart": "false", "StatusSounds": "false", "RecordStationary": "true",
        "UseThirdPersonCamera": "false", "PreRoll": "30", "PostRoll": "0",
    },
}
RECORD_SECONDS = 3.0


@dataclass
class Report:
    when: str
    side: str
    values: dict

    def __getitem__(self, key: str) -> str:
        return self.values[key]

    def int(self, key: str) -> int:
        return int(self.values[key], 0)


def parse(log: str) -> list[Report]:
    reports = []
    for when, side, rest in re.findall(r"^\[SFM hooks\] (\w+) (client|server|engine) (.*)$", log, re.M):
        values = dict(token.split("=", 1) for token in rest.split() if "=" in token)
        reports.append(Report(when, side, values))
    return reports


def sessions(reports: list[Report]) -> list[list[Report]]:
    """The reports of each Game Mode session, in order (the client reports first on entering)."""
    out: list[list[Report]] = []
    for r in reports:
        if (r.when, r.side) == ("enter", "client") or not out:
            out.append([])
        out[-1].append(r)
    return out


@dataclass
class Observation:
    profile: sg.Profile
    reports: list[Report]
    log: str = ""
    expected_sessions: int = 1
    sessions: list[list[Report]] = field(init=False)

    def __post_init__(self):
        self.sessions = sessions(self.reports)

    def get(self, when: str, side: str, session: int = 0) -> Report:
        if len(self.sessions) != self.expected_sessions:
            raise AssertionError(f"{self.profile.key}: expected {self.expected_sessions} Game Mode sessions, "
                                 f"got {len(self.sessions)}")
        found = [r for r in self.sessions[session] if r.when == when and r.side == side]
        if len(found) != 1:
            raise AssertionError(f"{self.profile.key}: expected one '{when} {side}' report in session {session}, "
                                 f"got {len(found)}")
        return found[0]

    def delta(self, side: str, key: str, session: int = 0) -> int:
        return self.get("leave", side, session).int(key) - self.get("enter", side, session).int(key)

    def key_delta(self, code: int) -> tuple[int, int]:
        """(OnKeyEvent calls, swallowed events) of one ButtonCode_t during Game Mode."""
        def counts(when: str) -> tuple[int, int]:
            calls, _, eaten = self.get(when, "client").values.get(f"OnKeyEvent.key{code}", "0/0").partition("/")
            return int(calls), int(eaten or 0)
        (c0, s0), (c1, s1) = counts("enter"), counts("leave")
        return c1 - c0, s1 - s0

    def lines(self, text: str) -> list[str]:
        return [line for line in self.log.splitlines() if text in line]


def with_settings(text: str, sections: dict[str, dict[str, str]]) -> str:
    """QSettings INI text with these keys set (existing values of the same keys replaced)."""
    newline = "\r\n" if "\r\n" in text else "\n"
    out, seen, current = [], set(), None
    for line in text.splitlines():
        header = re.match(r"^\[(.*)\]\s*$", line)
        if header:
            current = header.group(1)
            out.append(line)
            if current in sections and current not in seen:
                seen.add(current)
                out.extend(f"{k}={v}" for k, v in sections[current].items())
            continue
        if current in sections and line.split("=", 1)[0].strip() in sections[current]:
            continue
        out.append(line)
    for name, values in sections.items():
        if name not in seen:
            out.extend(["", f"[{name}]", *(f"{k}={v}" for k, v in values.items())])
    return newline.join(out) + newline


def rc_lines(profile: sg.Profile) -> tuple[str, ...]:
    extra = {sg.TF2: TF_RC_LINES + TF2_RC_LINES, sg.TF_MOVIES: TF_RC_LINES,
             sg.PORTAL2: PORTAL2_RC_LINES, sg.HL2: HL2_RC_LINES}[profile]
    return ("// tests/game_mode_hooks.py, put back after the run", *RC_LINES, *extra)


CONSOLE_TITLE = "Game Mode Console"
CONSOLE_LOG = "sfm_game_console.log"
CONSOLE_MARK = "sfm_game_console_ok"


def game_console(sfm: lg.LiveSfm, game: int, profile: sg.Profile, command: str = "") -> None:
    """Backquote drops the Console over the game; a typed command runs; backquote hides it again
    and the game has the keyboard back (the keys posted after this must reach OnKeyEvent)."""
    log = sg.DIST / profile.mod / CONSOLE_LOG
    log.unlink(missing_ok=True)
    had_keyboard = win32gui.GetForegroundWindow() == game
    sfm.key(game, VK_BACKQUOTE)
    console = None
    until = time.monotonic() + 5
    while console is None and time.monotonic() < until:
        time.sleep(0.1)
        console = sfm.dialog(CONSOLE_TITLE)
    if not console:
        raise AssertionError(f"{profile.key}: backquote in Game Mode did not show the '{CONSOLE_TITLE}'")
    time.sleep(0.4)
    gx, gy, gr, _ = win32gui.GetWindowRect(game)
    cx, cy, cr, cb = win32gui.GetWindowRect(console)
    if not (cx >= gx and cr <= gr and cy >= gy and cr - cx > (gr - gx) // 2):
        raise AssertionError(f"{profile.key}: the console {(cx, cy, cr, cb)} is not across the top of the game {win32gui.GetWindowRect(game)}")
    for ch in f'{command + ";" if command else ""}con_logfile {CONSOLE_LOG};echo {CONSOLE_MARK};con_logfile ""':
        win32gui.PostMessage(console, win32con.WM_CHAR, ord(ch), 1)
    time.sleep(0.2)
    sfm.key(console, win32con.VK_RETURN)
    until = time.monotonic() + 5
    while time.monotonic() < until and not (log.is_file() and CONSOLE_MARK in log.read_text(errors="ignore")):
        time.sleep(0.1)
    try:
        if not (log.is_file() and CONSOLE_MARK in log.read_text(errors="ignore")):
            raise AssertionError(f"{profile.key}: the command typed into the Game Mode Console did not run")
    finally:
        time.sleep(0.3)
        log.unlink(missing_ok=True)
    sfm.key(console, VK_BACKQUOTE)
    # The toggle is taken on the next frame; TF2's join loads the player's items first.
    until = time.monotonic() + 5
    while win32gui.IsWindowVisible(console) and time.monotonic() < until:
        time.sleep(0.1)
    if win32gui.IsWindowVisible(console):
        raise AssertionError(f"{profile.key}: backquote in the Game Mode Console did not hide it")
    time.sleep(0.3)
    if had_keyboard and win32gui.GetForegroundWindow() != game:
        raise AssertionError(f"{profile.key}: hiding the Game Mode Console did not give the game the keyboard back")


def record_take(sfm: lg.LiveSfm, after: int) -> int:
    """Second Game Mode session: a Record Game take, stopped during its pre-roll."""
    time.sleep(1.5)  # the viewport catches up with the restored movie frame
    dialog = None
    for _ in range(8):
        sfm.key(sfm.editor(), VK_RECORD_GAME)
        until = time.monotonic() + 2
        while dialog is None and time.monotonic() < until:
            time.sleep(0.1)
            dialog = sfm.dialog("Record Game")
        if dialog:
            break
    if not dialog:
        raise RuntimeError("Record > Record Game... (F7) did not open its dialog")
    time.sleep(0.5)
    sfm.key(dialog, win32con.VK_RETURN)  # the default button, Record
    entered = sfm.wait("Game mode active", 30, after)
    sfm.wait("[SFM hooks] enter server", 5, entered)
    time.sleep(RECORD_SECONDS)
    sfm.f11(sfm.window(True))
    return sfm.wait("Game mode ended", 12, entered)


def observe(profile: sg.Profile, output: Path = OUTPUT) -> Observation:
    """One Game Mode round trip with the hook keys (and a Record Game take in tf2)."""
    cfg = sg.DIST / profile.mod / "cfg"
    rc = cfg / "valve.rc"
    tf = profile in (sg.TF2, sg.TF_MOVIES)
    record = profile == sg.TF2
    sound = profile in (sg.PORTAL2, sg.HL2)
    with lg.prepared(profile), lg.restored(cfg / "config.cfg", rc, QT_LAYOUT):
        cfg.mkdir(parents=True, exist_ok=True)
        original = rc.read_text("utf-8", errors="replace") if rc.is_file() else ""
        rc.write_text(original + "\n".join(rc_lines(profile)) + "\n", "utf-8")
        if record:
            layout = QT_LAYOUT.read_text("utf-8", errors="replace") if QT_LAYOUT.is_file() else ""
            QT_LAYOUT.write_bytes(with_settings(layout, RECORD_SETTINGS).encode("utf-8"))
        with lg.LiveSfm(profile, output, extra_args=("-sfm_trace_hooks",), sound=sound) as sfm:
            sfm.wait("Qt editor ready: session", 90)
            time.sleep(0.6)
            sfm.check_modules()
            sfm.f11(sfm.editor())
            entered = sfm.wait("Game mode active")
            sfm.wait("[SFM hooks] enter server", 5, entered)
            game = sfm.window(True)
            time.sleep(1.5)  # let the client take a few network updates
            if tf:
                for command in TF_JOIN:
                    game_console(sfm, game, profile, command)
                    time.sleep(1.5)
            else:
                game_console(sfm, game, profile)
            if record:
                sfm.key(game, ord("2"))  # Mad Milk: its draw animation fires the shared drink event
                time.sleep(1.5)
            if sound:
                for _, vk in SOUND_KEYS:
                    sfm.key(game, vk)
                    time.sleep(1.5)
            for _, vk in KEYS:
                sfm.key(game, vk, hold=0.3)
                time.sleep(0.6)
            time.sleep(0.5)
            sfm.f11(sfm.window(True))
            ended = sfm.wait("Game mode ended", 12, entered)
            if record:
                ended = record_take(sfm, ended)
            time.sleep(0.3)
            sfm.alive()
            log = sfm.read(lg.MOVIE)
    return Observation(profile, parse(log), log, 2 if record else 1)


def check(profile: sg.Profile, output: Path = OUTPUT) -> Observation:
    obs = observe(profile, output)
    for line in summary(obs):
        print(line, flush=True)
    failures = verify(obs)
    if failures:
        raise AssertionError(f"{profile.key}: " + "; ".join(failures))
    return obs


def summary(obs: Observation) -> list[str]:
    lines = [f"{obs.profile.key} session {i} {r.when} {r.side}: " + " ".join(f"{k}={v}" for k, v in r.values.items())
             for i, session in enumerate(obs.sessions) for r in session]
    return lines + [f"{obs.profile.key} log: {line}" for line in obs.lines("Game entity recording") + obs.lines("[SFM startup]")]


def verify(obs: Observation) -> list[str]:
    """Every mismatch between the reports and the profile's designed hook behaviour."""
    key = obs.profile.key
    failures: list[str] = []

    def expect(ok: bool, what: str):
        if not ok:
            failures.append(what)

    verify_startup_graphic(obs, expect)
    if len(obs.sessions) != obs.expected_sessions:
        return failures + [f"expected {obs.expected_sessions} Game Mode sessions, got {len(obs.sessions)}"]
    tf = key in ("tf2", "tf_movies")
    portal = key == "portal2"
    modern_tf = key == "tf2"
    for side in ("client", "server"):
        for when in ("enter", "leave"):
            r = obs.get(when, side)
            expect(r["impl"] == IMPLEMENTATION[key], f"{when} {side} impl={r['impl']}, expected {IMPLEMENTATION[key]}")
        r = obs.get("leave", side)
        # Shared hooks.
        expect(r.int("UseViewModelPitchOffset") == (0 if portal else 1), f"{side} UseViewModelPitchOffset={r['UseViewModelPitchOffset']}")
        expect(r.int("OnParticleManifestsParsed") >= 1, f"{side} OnParticleManifestsParsed never ran")
        expect(r.int("OnSoundEmitterInit") >= 1, f"{side} OnSoundEmitterInit never ran")
        # Particle files listed by GetParticleManifests. TF reads only the first manifest (SFM's
        # TF one); the default reads every particles_manifest.txt on the GAME path plus the .pcf
        # copies a higher row hides (manifests_all).
        manifests, every = r.int("manifests"), r.int("manifests_all")
        expect(manifests > 0 and (manifests < every if tf else manifests == every),
               f"{side} manifests={manifests} manifests_all={every}")
        has_tf_detail = any(k.startswith("tf.") for k in r.values)
        expect(has_tf_detail == modern_tf, f"{side} modern TF trace detail present={has_tf_detail}")
    client, server = obs.get("leave", "client"), obs.get("leave", "server")
    verify_server_sounds(obs, expect)
    expect(client.int("manifests") == server.int("manifests"),
           f"client manifests={client['manifests']} server manifests={server['manifests']}")
    # Client hooks.
    expect(client.int("ShouldDrawDropdownConsole") == 1, f"ShouldDrawDropdownConsole={client['ShouldDrawDropdownConsole']}")
    expect(client.int("WantsPaintmapRender") == (1 if portal else 0), f"WantsPaintmapRender={client['WantsPaintmapRender']}")
    expect(obs.delta("client", "OnPostDataUpdate") > 0, "OnPostDataUpdate did not fire in Game Mode")
    # TF player skins ship "$detailblendfactor" .01 (the BurnLevel result var). Before the TF
    # player joins nothing has bound the material, so this is what every puppet draw shows: the
    # proxy's neutral 0, not a faint fire overlay. -1 = the TF material is not mounted here.
    burn = float(obs.get("enter", "client")["BurnLevel.scout_red"])
    expect(burn == 0.0 or (burn == -1.0 and not tf), f"scout_red $detailblendfactor={burn} before any TF player bound it")
    if tf or portal:
        # The TF player joined as the Scout; Portal 2 starts with the portal gun.
        expect(obs.delta("client", "OnViewModelDrawn") > 0, "OnViewModelDrawn did not fire in Game Mode")
    if not tf:
        # TF's viewmodel has its own CalcViewModelLag; the other games reach the hook.
        expect(obs.delta("client", "UseViewModelPitchOffset.calls") > 0, "UseViewModelPitchOffset was not consulted in Game Mode")
    expect(obs.delta("client", "OnKeyEvent") >= 2 * len(KEYS), f"OnKeyEvent fired {obs.delta('client', 'OnKeyEvent')} times for {len(KEYS)} keys")
    swallowed = obs.delta("client", "OnKeyEvent.swallowed")
    # Each posted key reached OnKeyEvent itself, once down and once up (nothing before the hook
    # ate it), and only the modern TF fallbacks swallowed it.
    for name, _ in KEYS:
        calls, eaten = obs.key_delta(BUTTON[name])
        expect(calls == 2, f"key {name} reached OnKeyEvent {calls} times, expected 2 (down and up)")
        expect(eaten == (2 if modern_tf else 0), f"key {name}: OnKeyEvent swallowed {eaten} of its events")
    # Sound spatialization. TF runs -nosound: no channel starts, the hook is never reached.
    calls, origins = obs.delta("client", "GetSoundSpatialization"), obs.delta("client", "GetSoundSpatialization.origins")
    if portal:
        # Each opening sound of the linked pair (and K) is also heard through both portals.
        expect(calls > 0, "GetSoundSpatialization did not fire for the portal sounds")
        expect(origins > 0, f"GetSoundSpatialization fired {calls} times but added no origin through the portals")
    elif tf:
        expect(calls == 0 and origins == 0, f"-nosound: GetSoundSpatialization fired {calls} times, added {origins} origins")
    else:
        # The default adds nothing (HL2 content defines no operator stacks, so its sounds may not
        # reach the hook at all; when they do, they keep their own origin only).
        expect(origins == 0, f"the default GetSoundSpatialization added {origins} origins in {calls} calls")
    # Server hooks.
    expect(server.int("WeaponActivityUsesWorldModel") == (1 if portal else 0),
           f"WeaponActivityUsesWorldModel={server['WeaponActivityUsesWorldModel']}")
    if modern_tf:
        # F, H and M are unbound: each key-down and key-up is the TF fallback's.
        expect(swallowed == 2 * len(KEYS), f"OnKeyEvent swallowed {swallowed} key events, expected {2 * len(KEYS)}")
        for name in ("charinfo", "inspect", "action"):
            n = obs.delta("client", f"tf.key_{name}")
            expect(n == 1, f"tf.key_{name} dispatched {n} times")
        expect(obs.delta("client", "tf.inspect_presses") >= 1, "F: +inspect did not run")
        expect(obs.delta("client", "tf.action_sent") >= 1, "H: +use_action_slot_item sent no sfm_tf_action_down")
        expect(obs.delta("server", "tf.action_received") >= 1, "H: sfm_tf_action_down did not reach the server")
        expect(obs.get("enter", "client").int("tf.loadout_visible") == 0, "the loadout was already up on entering Game Mode")
        expect(client.int("tf.loadout_visible") == 1, "M: open_charinfo_direct did not open the loadout")
        # Waiting for players is cancelled by default and stays cancelled (not one-shot).
        for when in ("enter", "leave"):
            r = obs.get(when, "server")
            expect(r.int("tf.waiting_for_players") == 0, f"{when}: the server is waiting for players")
            expect(r.int("tf.waitingforplayers_cancel") == 1, f"{when}: mp_waitingforplayers_cancel={r['tf.waitingforplayers_cancel']}, expected the default 1")
        verify_drink(obs, expect)
        verify_take(obs, expect)
    else:
        # No other game has key fallbacks: the keys reach the input system.
        expect(swallowed == 0, f"OnKeyEvent swallowed {swallowed} key events")
        # Nor a viewmodel event remap: the call site fired every event with its own options.
        changed = obs.delta("client", "RemapViewModelParticleEvent.changed")
        expect(changed == 0, f"{changed} viewmodel particle events were fired with rewritten options")
    return failures


# The startup background each profile shows (sys_getmodes.cpp SetupStartupGraphic writes
# "[SFM startup] graphic=<file>[ (fallback, <requested> missing)] from=<resolved>"). Portal 2's
# chapterbackgrounds.txt names "background_menu", which has no console texture, so the mod's own
# scripts/ChapterBackgrounds.txt picks a Portal 2 product shot; HL2's own chapterbackgrounds.txt
# picks one of its backgrounds. Both must resolve in the retail game, which outranks the bundled
# TF rows: TF ships console/background01 of its own, the fallback these profiles used to show.
STARTUP_GRAPHIC = {
    "portal2": r"materials/console/portal2_product_[12](_widescreen)?\.vtf",
    "hl2": r"materials/console/(ep[12]_)?background\d+[a-z]?(_widescreen)?\.vtf",  # e.g. ep2_background02a
    # TF's chapterbackgrounds.txt picks one of its backgrounds at random.
    "tf2": r"materials/console/background\d+(_widescreen)?\.vtf",
    "tf_movies": r"materials/console/background\d+(_widescreen)?\.vtf",
}


def _norm(path: str) -> str:
    return path.replace("/", "\\").rstrip("\\").lower()


def verify_startup_graphic(obs: Observation, expect) -> None:
    """The startup background is the profile's own, loaded from the profile's own content."""
    key = obs.profile.key
    found = re.findall(r"^\[SFM startup\] graphic=(\S+)( \(fallback, \S+ missing\))? from=(.*?)\s*$", obs.log, re.M)
    expect(len(found) == 1, f"expected one '[SFM startup] graphic=' line, got {len(found)}")
    if len(found) != 1:
        return
    graphic, fallback, source = found[0]
    expect(re.fullmatch(STARTUP_GRAPHIC[key], graphic) is not None,
           f"startup graphic={graphic}{fallback}, expected {STARTUP_GRAPHIC[key]}")
    src = _norm(source)
    expect(src.endswith(_norm(graphic)), f"startup graphic {graphic} resolved to {source!r}")
    if key in sg._CONTENT:
        # The retail game's own copy, not a fallback and not TF's background.
        expect(not fallback, f"startup graphic fell back: {graphic}{fallback}")
        install = sg._install_dir(key)
        expect(install is not None and src.startswith(_norm(str(install)) + "\\"),
               f"{key} startup graphic loaded from {source!r}, not from the retail install {install}")
    else:
        # TF content (retail SFM's tf or tf_movies, mounted for the bundled rows), never another game's.
        parts = src.split("\\")
        expect(any(p in ("tf", "tf_movies") or p.startswith("tf2_") for p in parts),
               f"{key} startup graphic loaded from {source!r}, not from TF content")
        for other in sg._CONTENT.values():
            expect(f"\\{other.folder.lower()}\\" not in src, f"{key} startup graphic loaded from {source!r}")


def verify_server_sounds(obs: Observation, expect) -> None:
    """How the engine's client started the sounds the server sent (cl_main.cpp SfmEngineSoundTrace).

    Every soundentry hash the server sent resolves in the client's emitter. In Portal 2 the portal
    opening sounds (emitter index >= 8192) start as soundentries, not as a wave fallback, and the
    Portal 2 GetSoundSpatialization adds listener origins through the portals for them."""
    key = obs.profile.key
    for session in range(obs.expected_sessions):
        engine = obs.get("leave", "engine", session)
        expect("engine.server_entries" in engine.values, f"session {session}: no engine sound trace: {engine.values}")
        if "engine.server_entries" not in engine.values:
            return
    unresolved = obs.delta("engine", "engine.server_entries_unresolved")
    expect(unresolved == 0, f"{unresolved} server soundentry hashes did not resolve on the client")
    if key != "portal2":
        return
    engine = obs.get("leave", "engine")
    entries, high = obs.delta("engine", "engine.server_entries"), obs.delta("engine", "engine.server_entries_high")
    last = engine["engine.server_entry_high_last"]
    name, _, index = last.rpartition("@")
    expect(high > 0, f"no server soundentry past index 8192 started as a soundentry ({entries} entries in all)")
    expect(name in ("Portal.open_red", "Portal.open_blue") and index.isdigit() and int(index) >= 8192,
           f"last high server soundentry {last!r}, expected a portal opening sound at index >= 8192")
    # Not the pre-hash wave fallback: no wave of the opening sounds came from the server.
    wave = engine["engine.server_wave_last"].lower()
    expect("portal_open" not in wave, f"the server sent a portal opening wave {wave!r}")
    origins = obs.delta("engine", "engine.server_entry_high_origins")
    expect(origins > 0, f"the high server soundentries got no listener origins through the portals ({high} started)")


def verify_drink(obs: Observation, expect) -> None:
    """Mad Milk's draw event: the TF hook rewrote the shared drink effect."""
    client = obs.get("leave", "client")
    expect(obs.delta("client", "RemapViewModelParticleEvent") > 0, "RemapViewModelParticleEvent was not called")
    events, remaps = obs.delta("client", "tf.drink_events"), obs.delta("client", "tf.drink_remaps")
    expect(events > 0, "no viewmodel event carried energydrink_splash (Mad Milk draw)")
    expect(remaps == events, f"{remaps} of {events} energydrink_splash events were remapped")
    before, after = client["tf.drink_from"].replace("|", " "), client["tf.drink_to"].replace("|", " ")
    effect, _, rest = before.partition(" ")
    expect(effect == "energydrink_splash", f"tf.drink_from={before!r}")
    expected = " ".join(["energydrink_milk_splash", *([rest] if rest else [])])
    expect(after == expected, f"tf.drink_to={after!r}, expected {expected!r}")
    # Observed at the common call site (c_baseviewmodel.cpp), not by the hook: the events fired
    # with rewritten options are the hook's remaps, and the last one fired is the milk splash.
    changed = obs.delta("client", "RemapViewModelParticleEvent.changed")
    fired = client["RemapViewModelParticleEvent.fired"].replace("|", " ")
    expect(changed == remaps, f"the call site fired {changed} rewritten events, the hook remapped {remaps}")
    expect(fired == expected, f"the call site last fired {fired!r}, expected {expected!r}")


def verify_take(obs: Observation, expect) -> None:
    """The Record Game take ran the common recording path through GetRecordedItemTint.

    -nosteam: the live inventory is offline, but sfm_tf_scene_wearables gave the Scout a painted
    cosmetic, so the TF hook returns its paint (WEARABLE_TINT) for that prop and the recorded
    messages carry it as sfm_item_tint."""
    expect(obs.delta("client", "GetRecordedItemTint") == 0, "GetRecordedItemTint was called outside a recording")
    expect(obs.delta("client", "GetRecordedItemTint.tinted") == 0, "a tint was recorded outside a recording")
    calls = obs.delta("client", "GetRecordedItemTint", 1)
    tinted = obs.delta("client", "GetRecordedItemTint.tinted", 1)
    client = obs.get("leave", "client", 1)
    expect(calls > 0, "GetRecordedItemTint was not called during the Record Game take")
    expect(tinted > 0, "GetRecordedItemTint returned no tint for the painted scene wearable")
    expect(client.int("GetRecordedItemTint.last") == WEARABLE_TINT,
           f"GetRecordedItemTint.last={client['GetRecordedItemTint.last']}, expected {WEARABLE_TINT:#08x}")
    # The TF override produced every recorded tint: it looked the player's props up and returned
    # exactly the non-zero tints the call site recorded, the last one the wearable's paint.
    owned = obs.delta("client", "tf.tint_owned", 1)
    returned = obs.delta("client", "tf.tint_returned", 1)
    expect(owned > 0, "the TF GetRecordedItemTint looked up no prop of the local player")
    expect(returned == tinted, f"the TF GetRecordedItemTint returned {returned} tints, the call site recorded {tinted}")
    expect(client.int("tf.tint_last") == WEARABLE_TINT,
           f"tf.tint_last={client['tf.tint_last']}, expected {WEARABLE_TINT:#08x}")
    # Every call the common recording path made reached the TF override (not the default, which
    # also returns 0): its own count must match the call site's, in both sessions.
    for session, expected in ((0, 0), (1, calls)):
        reached = obs.delta("client", "tf.tint_calls", session)
        expect(reached == expected, f"session {session}: the TF GetRecordedItemTint ran {reached} times, "
                                    f"the call site called it {expected} times")
    recorded = [re.search(r"received=(\d+) .*tinted=(\d+) tint=(0x[0-9a-f]+)", line)
                for line in obs.lines("Game entity recording received=")]
    expect(len(recorded) == 1 and recorded[0] is not None, f"entity recording log lines: {len(recorded)}")
    if len(recorded) == 1 and recorded[0]:
        received, samples, tint = int(recorded[0][1]), int(recorded[0][2]), int(recorded[0][3], 16)
        expect(received > 0, "the entity recorder received no entity_state message")
        # The recorded data agrees with the hook: as many sfm_item_tint keys as non-zero returns,
        # the last one the wearable's paint.
        expect(samples == tinted and tint == WEARABLE_TINT,
               f"recorded sfm_item_tint samples={samples} tint={tint:#x}, hook tinted={tinted}, "
               f"expected tint {WEARABLE_TINT:#x}")


if __name__ == "__main__":
    import sys
    failed = []
    for profile in sg.selected():
        if not sg.content_available(profile):
            print(f"{profile.key}: skipped, retail content not installed", flush=True)
            continue
        try:
            check(profile)
            print(f"{profile.key}: Game Mode hooks OK", flush=True)
        except Exception as e:  # report every profile
            print(f"{profile.key}: FAILED {e}", flush=True)
            failed.append(profile.key)
    sys.exit(1 if failed else 0)

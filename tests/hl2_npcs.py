"""Live checks of HL2 NPCs (metrocop, turret, monk, ichthyosaur, crane) with save/load mid-check.

    python tests/hl2_npcs.py [check...]
Requires Windows, psutil and pywin32.
"""
from __future__ import annotations

import contextlib
import itertools
import math
import re
import sys
import time
from typing import NamedTuple

import sandbox
import sfm_game as sg
from game_mode_faults import Game, expect

SAVE = "sfm_test_npc"


class Seen(NamedTuple):
    health: int
    origin: tuple[float, ...]


def look(game: Game, name: str) -> tuple[Seen | None, int]:
    """The NPC with this name, or None, and the health the player lost since the last look."""
    text = game.script(
        f'local e = Entities.FindByName(null, "{name}"); local p = Entities.FindByClassname(null, "player");'
        'if (e == null) printl("NPC|none"); else { local o = e.GetOrigin();'
        ' printl("NPC|" + e.GetHealth() + " " + o.x + " " + o.y + " " + o.z); }\n'
        'printl("HP|" + p.GetHealth()); p.SetHealth(100);')
    npc, player = (re.search(rf"^{key}\|(.*)$", text, re.M) for key in ("NPC", "HP"))
    if not (npc and player):
        raise RuntimeError(f"no answer about {name}: {text[-400:]}")
    seen = None
    if npc[1] != "none":
        health, *origin = npc[1].split()
        seen = Seen(int(health), tuple(map(float, origin)))
    return seen, max(0, 100 - int(player[1]))


def watch(game: Game, name: str, seconds: float, done, each=lambda: None) -> tuple[Seen, float, int]:
    """Looks at the NPC until ``done(way, hurt)`` or ``seconds`` have passed.
    Returns how it was last, the way it went, and the health the player lost."""
    last, way, hurt = None, 0.0, 0
    look(game, name)  # what came before does not count
    end = time.monotonic() + seconds
    while True:
        seen, lost = look(game, name)
        expect(seen, f"{name} is gone after {way:.0f} units of way")
        way += math.dist(seen.origin, last.origin) if last else 0
        last, hurt = seen, hurt + lost
        if done(way, hurt) or time.monotonic() > end:
            return last, way, hurt
        each()
        time.sleep(0.2)


def stand(game: Game, origin, yaw: float = 0, pitch: float = 0) -> None:
    game.run(f"setpos_exact {origin[0]} {origin[1]} {origin[2]}", f"setang {pitch} {yaw} 0")


def create(game: Game, npc: str, name: str, weapon: str = "", seconds: float = 5) -> None:
    """A new NPC where the player looks."""
    game.run(f'npc_create_equipment "{weapon}"', f"npc_create {npc} {name}", 'npc_create_equipment ""')
    game.until(f"{npc} {name}", lambda: look(game, name)[0], seconds)


def die(game: Game, name: str) -> None:
    game.run(f"ent_fire {name} SetHealth 0")


def reload(game: Game) -> None:
    """Saves, and loads that save. The player is protected afterwards."""
    game.saves.mkdir(exist_ok=True)
    game.run(f"save {SAVE}")
    path = game.saves / f"{SAVE}.sav"
    game.until("save file", lambda: path.is_file() and path.stat().st_size, 15)
    time.sleep(1)
    game.change_level(f"load {SAVE}")


def check_metrocop(game: Game) -> str:
    game.run("ent_fire massacre_relationship_player RevertRelationship")  # the map's cops wait for a massacre
    stand(game, (1700, 6100, -50), 180, 12)
    game.protect(False)

    def alone() -> None:
        """The map's own metrocops would shoot the player, and hit ours."""
        game.script('local e = null; while ((e = Entities.FindByClassname(e, "npc_metropolice")) != null)\n'
                    'if (e.GetName().find("test_") != 0) EntFireByHandle(e, "Kill", "", 0, null, null);')

    losses = {}
    for weapon in ("pistol", "smg1", "stunstick"):
        cop = f"test_{weapon}"
        alone()
        create(game, "npc_metropolice", cop, f"weapon_{weapon}")
        need = 40 if weapon == "stunstick" else 0  # that one has to come close
        _, way, losses[weapon] = watch(game, cop, 25, lambda way, hurt: hurt and way >= need, alone)
        expect(losses[weapon] and way >= need, f"health lost to the {weapon}: {losses[weapon]}, the metrocop went {way:.0f} units")
        if weapon != "stunstick":
            game.run(f"ent_fire {cop} Kill")

    game.run(f"ent_fire {cop} SetHealth 31")
    reload(game)
    seen = look(game, cop)[0]
    expect(seen and seen.health == 31, f"after loading the metrocop is {seen}, its health was 31")
    game.protect(False)
    again = watch(game, cop, 25, lambda way, hurt: hurt, alone)[2]
    expect(again, "the metrocop did not hurt the player after loading a save")
    old = game.bodies.origins()
    die(game, cop)
    game.until("the metrocop's body", lambda: len(game.bodies.origins()) > len(old), 5)
    game.until("the metrocop's end", lambda: not look(game, cop)[0], 5)
    return f"health lost to each weapon: {losses}, after loading a save: {again}"


def check_turret(game: Game) -> str:
    turret, relay = "eastwing_turret_1a", "eastwing_turrets1_detected_relay"
    game.run("ent_fire eastwing_turret_1b Kill")  # it would shoot too
    stand(game, (3900, -600, 520), 180)
    game.protect(False)
    hidden = look(game, turret)[0]
    expect(hidden, f"{turret} is not there")
    game.run(f"ent_fire {relay} Trigger")
    seen, _, hurt = watch(game, turret, 20, lambda way, hurt: hurt)
    up = seen.origin[2] - hidden.origin[2]
    expect(hurt and up > 16, f"the turret came up {up:.0f} units, health lost to it: {hurt}")

    reload(game)
    after = look(game, turret)[0]
    expect(after and after.health == seen.health and math.dist(after.origin, seen.origin) < 8, f"after loading the turret is {after}, it was {seen}")
    game.protect(False)
    again = watch(game, turret, 15, lambda way, hurt: hurt)[2]
    expect(again, "the turret did not shoot the player after loading a save")
    die(game, turret)
    time.sleep(1)
    dead, _, late = watch(game, turret, 5, lambda way, hurt: False)
    expect(dead.health <= 0 and not late, f"the destroyed turret has health {dead.health} and took {late}")
    return f"up {up:.0f} units, health lost to it: {hurt}, after loading a save: {again}"


YARD = (-5710, 2222, -3315)  # in d1_town_02a


def check_monk(game: Game) -> str:
    monk = "monk"

    path = []  # where he was: open ground, whichever way he went this time

    def beside() -> None:
        path.append(look(game, monk)[0].origin)
        x, y, z = path[-1]
        stand(game, (x + 60, y, z + 4), 180, 5)

    def fight(name: str) -> str:
        """He shoots a zombie that comes for them."""
        end = time.monotonic() + 120
        for number in itertools.count():
            expect(time.monotonic() < end, f"Father Grigori shot no zombie, he is {look(game, monk)[0]}")
            zombie = f"{name}_{number}"
            stand(game, YARD, (180, 90, 270, 0)[number % 4], 5)
            with contextlib.suppress(TimeoutError):  # no room there, or he does not get to see it
                create(game, "npc_zombie", zombie, seconds=2)
                beside()
                # He backs away from one that is too near.
                near = [at for at in path if 180 < math.dist(at, path[-1]) < 400 and abs(at[2] - path[-1][2]) < 30]
                if near:
                    x, y, z = near[-1]
                    game.script(f'Entities.FindByName(null, "{zombie}").SetOrigin(Vector({x}, {y}, {z + 4}));')
                    start = time.monotonic()
                    game.until("its end", lambda: not (seen := look(game, zombie)[0]) or seen.health <= 0, 20)
                    return f"{time.monotonic() - start:.0f} s"
            game.run(f"ent_fire {zombie} Kill")
            beside()

    def lead(units: float) -> float:
        way = watch(game, monk, 20, lambda way, hurt: way > units, beside)[1]
        expect(way > units, f"Father Grigori went {way:.0f} units")
        return way

    for name in ("g_dead_fade", "g_dead_text"):  # they end the game when he dies
        game.run(f"ent_fire {name} Kill")
    # Past the fence of the first yard: its model in Episode One's files, which come before HL2's, blocks his way.
    stand(game, YARD, 180)
    game.script(f'Entities.FindByName(null, "{monk}").SetOrigin(Vector(-5800, 2216, -3326));')
    game.protect(False)  # he does not lead a player that NPCs leave alone
    first = lead(250)
    took = fight("test_zombie_1")

    armed = 'local e = Entities.FindByName(null, "monk_weapon"); printl("GUN|" + (e != null));'
    game.run("ai_setenabled 0")  # he stands still, else he is far away by the time the game answers again
    was = look(game, monk)[0]
    reload(game)
    seen = look(game, monk)[0]
    expect(seen and math.dist(seen.origin, was.origin) < 200 and "GUN|true" in game.script(armed),
           f"after loading Father Grigori is {seen}, he was {was}")
    game.run("ai_setenabled 1")
    game.protect(False)
    again = fight("test_zombie_2")
    second = lead(100)
    die(game, monk)
    game.until("the end of Father Grigori", lambda: not look(game, monk)[0], 5)
    return f"led {first:.0f} units and shot a zombie dead in {took}, after loading a save {second:.0f} units and {again}"


def check_ichthyosaur(game: Game) -> str:
    fish = "icky"

    def float_there() -> None:
        # The player sinks. They also change place: right above one who never moves the ichthyosaur is too
        # near to swim there and may not face them, and then it does not bite.
        stand(game, ((-7304, 4712, 10625), (-7270, 4712, 10530))[int(time.monotonic() / 5) % 2], 180)

    float_there()
    game.protect(False)
    game.run("ent_fire icky_water_spawn_1 Spawn")
    game.until("the ichthyosaur", lambda: look(game, fish)[0], 5)
    game.run("ent_fire icky_get_player_1 BeginSequence")  # it waits for this scene
    _, way, hurt = watch(game, fish, 25, lambda way, hurt: hurt and way > 150, float_there)
    expect(hurt and way > 150, f"the ichthyosaur swam {way:.0f} units, health lost to it: {hurt}")

    game.run(f"ent_fire {fish} SetHealth 143")
    reload(game)
    seen = look(game, fish)[0]
    expect(seen and seen.health == 143, f"after loading the ichthyosaur is {seen}, its health was 143")
    game.protect(False)
    again = watch(game, fish, 25, lambda way, hurt: hurt, float_there)[2]
    expect(again, "the ichthyosaur did not bite the player after loading a save")
    die(game, fish)
    time.sleep(3)  # its last bite and its fall
    dead, _, after = watch(game, fish, 5, lambda way, hurt: False, float_there)
    expect(dead.health <= 0 and not after, f"the dead ichthyosaur has health {dead.health} and took {after}")
    return f"swam {way:.0f} units, health lost to it: {hurt}, after loading a save: {again}"


def check_crane(game: Game) -> str:
    car, driver = "jeep", "cranedriver"
    start = look(game, car)[0].origin[2]
    expect(look(game, driver)[0], "there is no crane driver")
    game.run("ent_fire logic_startcraneseq Trigger")

    def height() -> float:
        return look(game, car)[0].origin[2] - start

    game.until("the car in the air", lambda: height() > 100, 40)
    reload(game)
    held = height()
    expect(held > 100 and look(game, driver)[0], f"after loading the car is {held:.0f} units up, the driver {look(game, driver)[0]}")
    game.until("the car put down on the beach", lambda: height() < -250, 60)
    game.until("the driver's end", lambda: not look(game, driver)[0], 30)  # the map removes him; nothing hurts him
    return f"the car was {held:.0f} units up when the save was loaded, and {-height():.0f} units down in the end"


CHECKS = {
    "metrocop": ("d1_canals_01a", check_metrocop),
    "turret": ("d3_c17_10b", check_turret),
    "monk": ("d1_town_02a", check_monk),
    "ichthyosaur": ("d1_trainstation_05", check_ichthyosaur),
    "crane": ("d2_coast_01", check_crane),
}


def check(only=()) -> list[str]:
    """Runs the checks, each in a game of its own, and returns what failed."""
    failures = []
    for name, (map_name, test) in CHECKS.items():
        if only and name not in only:
            continue
        try:
            with Game(sg.HL2, map_name) as game:
                game.protect(True)
                result, said = "ok", test(game)
        except (AssertionError, TimeoutError, RuntimeError) as e:
            result, said = "FAIL", str(e) if isinstance(e, AssertionError) else f"{type(e).__name__}: {e}"
            failures.append(f"{name}: {said}")
        print(f"hl2 {name}: {result}: {said}", flush=True)
    return failures


if __name__ == "__main__":
    sandbox.ensure()
    sys.exit(bool(check(sys.argv[1:])))

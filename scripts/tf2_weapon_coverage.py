"""Inventory TF Game Mode loadouts from local files. Python 3.9+, standard library only.

Run python scripts/tf2_weapon_coverage.py for Markdown or add --json for source
locations, grouped defindices and attribute comparisons. No Steam client required.
"""

import argparse
from collections import defaultdict
from itertools import groupby
import json
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
SDK = ROOT.parents[1] / "SFM decomp/SDKs/source-sdk-2013"
SCHEMA = Path(r"C:\Program Files\Steam\steamapps\common\Team Fortress 2\tf\scripts\items\items_game.txt")
CLASSES = "scout sniper soldier demoman medic heavy pyro spy engineer".split()  # TF_CLASS order
SLOTS = "primary secondary melee building pda pda2 action utility".split()
MODES = {"tf_weapon_spellbook": "Halloween", "tf_powerup_bottle": "MvM",
         "tf_weapon_grapplinghook": "Mannpower", "tf_weapon_passtime_gun": "PASS Time"}


def read_schema(path):
    """Read the KeyValues subset used by the TF item schema."""
    text = path.read_text(encoding="utf-8-sig")
    tokens = (m[0] for m in re.finditer(r'//[^\n]*|"(?:\\.|[^"\\])*"|[{}]|[^\s"{}]+', text)
              if not m[0].startswith("//"))

    def block():
        data = {}
        for key in tokens:
            if key == "}":
                return data
            value = next(tokens, None)
            if key == "{" or value in (None, "}"):
                raise ValueError(f"invalid KeyValues pair near {key}")
            key = key.strip('"').lower()
            value = block() if value == "{" else value.strip('"')
            # Some weapons repeat whole attribute blocks, e.g. the Huo-Long Heater.
            if key in ("attributes", "static_attrs", "used_by_classes") and isinstance(value, dict):
                data.setdefault(key, {}).update(value)
            else:
                data[key] = value
        raise ValueError("unterminated KeyValues block")

    if next(tokens, "").strip('"').lower() != "items_game" or next(tokens, "") != "{":
        raise ValueError(f"expected items_game in {path}")
    return block()


def inherit(out, item, prefabs, stack=()):
    # SDK MergeDefinitionPrefab applies rightmost first, then the item itself.
    for key in reversed(item.get("prefab", "").lower().split()):
        if key in stack or key not in prefabs:
            raise ValueError(f"cyclic or missing prefab: {' -> '.join((*stack, key))}")
        inherit(out, prefabs[key], prefabs, (*stack, key))
    for key in ("name", "base_item_name", "item_class", "item_slot", "baseitem"):
        if key in item:
            out[key] = item[key]
    for key, values in item.items():
        if key in ("attributes", "static_attrs"):
            out.setdefault("attributes", {}).update(values)
        elif key == "used_by_classes":
            out.setdefault(key, {}).update(values)


# Don't merge just by base_item_name. The Back Scatter inherits the Scattergun's
# name and the Second Banana inherits the Sandvich's. Keep gameplay differences.
IGNORE = ("weapon_stattrak", "weapon_uses_stattrak", "weapon_allow_inspect", "kill eater",
          "min_viewmodel_offset", "inspect_viewmodel_offset", "disable fancy class select anim",
          "is marketable", "texture_wear", "paintkit_", "has team color paintkit", "cannot trade",
          "always tradable", "limited quantity item", "special taunt", "ragdolls ",
          "sapper voice pak", "fish damage override", "is giger counter")


def signature(item):
    attrs = item.get("attributes", {})
    values = {k: v["value"] if isinstance(v, dict) else v
              for k, v in attrs.items() if not k.startswith(IGNORE)}
    # SDK tf_shareddefs.h festive/bread projectile skins and tf_weapon_lunchbox.h
    # model variants. Keep other overrides (e.g. rescue bolts), even on the same gun.
    if values.get("override projectile type") in {"19", "22", "23", "24", "25"}:
        del values["override projectile type"]
    if item["item_class"] == "tf_weapon_lunchbox":
        if values.get("lunchbox adds minicrits") in {"3", "4"}:
            del values["lunchbox adds minicrits"]
        if values.get("lunchbox adds maxhealth bonus") == "7":
            values["lunchbox adds maxhealth bonus"] = "1"
    return tuple(sorted(values.items()))


def loadouts(schema, translations):
    groups = defaultdict(list)
    for key, raw in schema["items"].items():
        if not key.isdigit():
            continue
        item = {}
        inherit(item, raw, schema["prefabs"])
        kind = item.get("item_class", "").lower()
        slot = item.get("item_slot", "").lower()
        # Action also contains gift packages, noisemakers and a campaign pass.
        if slot not in SLOTS or (slot == "action" and not kind.startswith(("tf_weapon_", "tf_powerup_"))):
            continue
        # Match inventory/catalog.cpp for stock class restrictions (#22 vs #23).
        # Hidden stock and enabled=0 definitions (e.g. #810) still have gameplay.
        stock = item.get("baseitem") == "1"
        users = item.get("used_by_classes", {})
        if stock:
            users = raw.get("used_by_classes", users)
        # List identical, all-class mode equipment only once.
        shared = (kind in MODES and set(users) == set(CLASSES)
                  and len(set(users.values())) == 1 and kind not in translations)
        for player, use in users.items():
            if player not in CLASSES or use in ("", "0") or (shared and player != CLASSES[0]):
                continue
            actual_slot = slot if use == "1" else use.lower()
            entity = translations.get(kind, {}).get(player, kind)
            if not entity or actual_slot not in SLOTS:
                raise ValueError(f"unresolved class or slot for #{key} {player} {kind}")
            who = "all classes" if shared else player
            name = item["name"]
            rank = (not stock, name != item.get("base_item_name", name), int(key))
            groups[who, actual_slot, entity, kind, signature(item)].append((rank, int(key), name))

    rows = []
    for (player, slot, entity, kind, attrs), members in groups.items():
        (_, index, name), *variants = sorted(members)
        rows.append(dict(player=player, slot=slot, mode=MODES.get(kind), entity=entity, item_class=kind, defindex=index,
                         name=name, attributes=dict(attrs), variants={i: n for _, i, n in variants}))
    if not rows:
        raise ValueError("no class loadouts found")
    order = "scout soldier pyro demoman heavy engineer medic sniper spy".split() + ["all classes"]
    return sorted(rows, key=lambda r: (order.index(r["player"]), SLOTS.index(r["slot"]),
                                       r["entity"], r["item_class"], r["defindex"]))


def translations(game):
    source = (game / "shared/tf/tf_shareddefs.cpp").read_text(encoding="utf-8", errors="replace")
    table = re.search(r"pszWpnEntTranslationList\s*\[\]\s*=\s*\{(.*?)\};", source, re.S)
    if not table:
        raise ValueError("missing SDK weapon translation table")
    result = {}
    for name, body in re.findall(r'"(\w+)"\s*,\s*\{([^}]*)\}', table[1]):
        names = re.findall(r'"(\w*)"', body)[1:]  # Skip TF_CLASS_UNDEFINED.
        if len(names) != len(CLASSES):
            raise ValueError(f"unexpected SDK translation row for {name}")
        result[name] = dict(zip(CLASSES, names))
    return result


def legacy_units(root, side):
    for unit in (root / f"{side}_units.txt").read_text().splitlines():
        if unit and unit != "public/tier0/memoverride.cpp":
            yield root / side / unit
    if side == "server":
        yield from (root / "server_aux").glob("*.cpp")
    # Include existing side-specific units and additions shared by both TF targets.
    cmake = root.parent / "CMakeLists.txt"
    if not cmake.is_file():
        return
    for target, block in re.findall(r"target_sources\(\s*(\S+)\s+([^)]*)\)", cmake.read_text(encoding="utf-8")):
        if target not in (f"tf2_{side}", "${tf_target}"):
            continue
        for unit in re.findall(r'\btf2/([\w./-]+\.cpp)\b', block):
            if (root / unit).is_file():
                yield root / unit


def sdk_units(game):
    vpc = (game / "server/server_tf.vpc").read_text(errors="replace").replace("\\", "/")
    for line in vpc.splitlines():
        match = re.match(r'\s*\$File\s+"((?:\$SRCDIR/game/\w+/)?tf/[^"]+\.cpp)"', line, re.I)
        if match and "[!$SOURCESDK]" not in line:
            unit = match[1]
            yield game / (unit.removeprefix("$SRCDIR/game/") if unit.startswith("$") else "server/" + unit)


LINK = re.compile(r"^\s*(LINK_ENTITY_TO_CLASS|CREATE_SIMPLE_WEAPON_TABLE|STUB_WEAPON_CLASS_IMPLEMENT)"
                  r"\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)", re.M)


def links(root, units):
    result = {}
    for path in units:
        source = path.read_bytes()
        if b"tf_weapon_" not in source and b"tf_wearable" not in source and b"tf_powerup_" not in source:
            continue
        text = re.sub(r"//[^\n]*|/\*.*?\*/", lambda m: "\n" * m[0].count("\n"),
                      source.decode("utf-8", errors="replace"), flags=re.S)
        for match in LINK.finditer(text):
            macro, entity, cls = match.groups()
            if macro == "CREATE_SIMPLE_WEAPON_TABLE":
                entity, cls = cls, "C" + entity
            if entity.startswith(("tf_weapon_", "tf_wearable", "tf_powerup_")):
                line = text.count("\n", 0, match.start(1)) + 1
                result[entity] = dict(source=f"{path.relative_to(root).as_posix()}:{line}",
                                      cpp_class=cls, macro=macro)
    if not result:
        raise ValueError(f"no entity registrations found under {root}")
    return result


LIMIT = ("Source links alone do not verify loadout selection, item attributes, prediction, "
         "projectiles, conditions, animation or gameplay. A missing name may use a stock entity "
         "with separate behavior in `tf2/modern`. This scan does not preprocess C++.")


def inventory(args):
    game = args.sdk / "src/game"
    schema = read_schema(args.schema)
    rows = loadouts(schema, translations(game))
    entities = {r["entity"] for r in rows}
    server = links(args.legacy, legacy_units(args.legacy, "server"))
    client = links(args.legacy, legacy_units(args.legacy, "client"))
    sdk = links(game, sdk_units(game))
    refs = {e: dict(server=server.get(e), client=client.get(e), sdk=sdk.get(e))
            for e in sorted(entities)}
    missing = entities - server.keys() - client.keys()
    mode_gear = {r["entity"] for r in rows if r["slot"] in ("action", "utility")}
    summary = dict(definitions=len({i for r in rows for i in [r["defindex"], *r["variants"]]}),
                   representatives=len({r["defindex"] for r in rows}),
                   schema_classes=len({r["item_class"] for r in rows}), entities=len(entities),
                   both=len(entities & server.keys() & client.keys()),
                   server_only=len((entities & server.keys()) - client.keys()),
                   client_only=len((entities & client.keys()) - server.keys()),
                   missing_both=len(missing), missing_regular=len(missing - mode_gear),
                   missing_mode=len(missing & mode_gear), sdk_links=len(entities & sdk.keys()),
                   missing_sdk=len(entities - sdk.keys()))
    if args.missing:
        refs = {e: ref for e, ref in refs.items() if not all(ref.values())}
        rows = [r for r in rows if r["entity"] in refs]
    used = {k for row in rows for k in row["attributes"]}
    classes = {a["name"].lower(): a["attribute_class"] for a in schema.get("attributes", {}).values()
               if a.get("name", "").lower() in used and "attribute_class" in a}
    return dict(scope=LIMIT, totals=summary, links=refs, loadouts=rows, attribute_classes=classes)


def markdown(report):
    totals = report["totals"]
    print("# TF Game Mode weapon inventory\n")
    print(("{definitions} schema definitions reduce to {representatives} representative IDs. "
           "After class translation, {schema_classes} item classes resolve to **{entities} distinct entities**. "
           "The SDK server has registrations for {sdk_links}.\n\n"
           "Legacy has **{both}** on both sides, {server_only} on the server alone and {client_only} "
           "on the client alone. **{missing_both} lack both legacy links**, including {missing_regular} "
           "in regular slots and {missing_mode} in action or utility slots.\n").format(**totals))
    print(LIMIT + "\n")
    print("Run `python scripts/tf2_weapon_coverage.py` to refresh. Add `--missing` to show gaps "
          "or `--json` for source paths, normalized attributes, hook names and grouped variant IDs.\n")
    print("- Arrows apply the SDK's `TranslateWeaponEntForClass`. A match on the right "
          "does not verify that legacy code performs that translation.")
    print("- Legacy columns use the TF client/server unit lists and direct game sources. "
          "SDK locations refer to server project units under `src/game`.")
    print("- Representatives group the same class, slot and schema entity by normalized static "
          "attributes. Stock IDs take priority. Some effect and mode variants remain distinct.")
    print("- Weapon slots include passive wearables, PDAs and builders. Action and utility include "
          "mode gear. Cosmetics, gifts and tokens are excluded. IDs do not imply obtainability.")
    print("""
## Gameplay checks beyond entity links

Follow the equipped definition through `ManageRegularWeapons` or `ManageBuilderWeapons` in legacy
`server/game/server/tf/tf_player.cpp`. Check passive effects separately from models attached by
`inventory/server_equipment.cpp`. Helper entities such as `tf_wearable_robot_arm` and `tf_wearable_vm`
are outside the loadout counts.

| Definition | Behavior to check | SDK source and symbol |
| --- | --- | --- |
| #998 Vaccinator | Reload cycles damage resistances | `shared/tf/tf_weapon_medigun.cpp` / `CycleResistType` |
| #1103 Back Scatter | Close rear hits mini-crit, front hits do not | `shared/tf/tf_gamerules.cpp` / `closerange_backattack_minicrits` |
| #133 Gunboats | Rocket jumps reduce self-damage | `shared/tf/tf_gamerules.cpp` / `rocket_jump_dmg_reduction` |
| #1101 B.A.S.E. Jumper | Deploy in midair on Soldier and Demoman | `shared/tf/tf_gamemovement.cpp` / `parachute_attribute` |
| #810 Red-Tape Recorder | Reverse building upgrades | `server/tf/tf_obj_sapper.cpp` / `sapper_degenerates_buildings` |""")
    for player, rows in groupby(report["loadouts"], key=lambda r: r["player"]):
        print(f"\n## {player.capitalize()}\n")
        print("| Slot | Schema and SDK entity | Legacy links | SDK server | Representative definitions |")
        print("| --- | --- | --- | --- | --- |")
        for (slot, entity, kind), group in groupby(rows, key=lambda r: (r["slot"], r["entity"], r["item_class"])):
            refs = report["links"][entity]
            legacy = (", ".join(s for s in ("server", "client") if refs[s]) or "**missing**")
            source = "`" + refs["sdk"]["source"] + "`" if refs["sdk"] else "**missing**"
            label = f"`{kind}` -> `{entity}`" if kind != entity else f"`{entity}`"
            if kind in MODES:
                slot += f" ({MODES[kind]})"
            names = ", ".join(f"#{r['defindex']} {r['name']}" for r in group)
            print(f"| {slot} | {label} | {legacy} | {source} | {names} |")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--schema", type=Path, default=SCHEMA, help="retail scripts/items/items_game.txt")
    parser.add_argument("--sdk", type=Path, default=SDK, help="source-sdk-2013 root")
    parser.add_argument("--legacy", type=Path, default=ROOT / "src/games/tf2", help="legacy tf2 source root")
    parser.add_argument("--missing", action="store_true", help="only list entities lacking a link, keep overall totals")
    parser.add_argument("--json", action="store_true", help="emit machine-readable data instead of Markdown")
    args = parser.parse_args()
    try:
        report = inventory(args)
    except (OSError, KeyError, ValueError) as error:
        parser.error(str(error))
    if args.json:
        print(json.dumps(report, indent=2))
    else:
        markdown(report)


if __name__ == "__main__":
    main()

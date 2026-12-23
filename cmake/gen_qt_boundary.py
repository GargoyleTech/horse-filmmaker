"""Generate mutual .def files for the /MT ifm.dll <-> /MD sfm_widgets.dll boundary, or assemble script_api.inc."""
import argparse
from pathlib import Path
import subprocess
import sys


def gen_script_api(qt_dir: Path, out_inc: Path):
    api = (qt_dir / "script_api.py").read_text("ascii")
    head, tail = api.split("# Selection API")
    scripts = [
        "messages", "inputs", "files", "colors", "widgets", "timers", "controls",
        "containers", "menus", "application", "layouts", "selection", "rig",
        "groups", "attachment", "ik", "operators", "scene", "bookmarks", "layers",
    ]
    parts = [head] + [(qt_dir / f"script_{name}.py").read_text("ascii") for name in scripts] + [tail]
    for body in parts:
        if ')SFM"' in body:
            raise ValueError('Unexpected )SFM" delimiter in script API Python source')
    out_inc.parent.mkdir(parents=True, exist_ok=True)
    out_inc.write_text(
        "static const char scriptApi[]=\n"
        + "\n".join('R"SFM(' + part + '\n)SFM"' for part in parts)
        + ";\n",
        encoding="utf8",
    )


def gen_defs(dumpbin: str, libtool: str, ui_objs: list[Path], host_objs: list[Path], out_dir: Path):
    def scan(objs):
        defined, used = set(), set()
        for obj in objs:
            out = subprocess.check_output([dumpbin, "/symbols", str(obj)], text=True, errors="replace")
            for line in out.splitlines():
                if " External " in line and "| ?Qt" in line:
                    sym = line.split("| ")[1].split()[0]
                    (used if "UNDEF" in line else defined).add(sym)
        return defined, used - defined

    ui_defs, ui_refs = scan(ui_objs)
    host_defs, host_refs = scan(host_objs)

    ifm_syms = sorted(host_defs & ui_refs)
    widgets_syms = sorted(ui_defs & host_refs)
    if not ifm_syms:
        raise SystemExit("Missing ifm boundary symbols")
    if not widgets_syms:
        raise SystemExit("Missing sfm_widgets boundary symbols")

    out_dir.mkdir(parents=True, exist_ok=True)
    ifm_def = out_dir / "ifm.def"
    widgets_def = out_dir / "sfm_widgets.def"
    ifm_def.write_text("LIBRARY ifm.dll\nEXPORTS\n" + "\n".join(ifm_syms) + "\n", encoding="ascii")
    widgets_def.write_text("LIBRARY sfm_widgets.dll\nEXPORTS\n" + "\n".join(widgets_syms) + "\n", encoding="ascii")

    # Also build import libraries directly so linkers don't collide on circular dependency
    subprocess.run([libtool, "/nologo", "/machine:x64", f"/def:{ifm_def}", f"/out:{out_dir / 'ifm_host.lib'}"], check=True)
    subprocess.run([libtool, "/nologo", "/machine:x64", f"/def:{widgets_def}", f"/out:{out_dir / 'sfm_widgets_ui.lib'}"], check=True)


def main():
    p = argparse.ArgumentParser()
    sub = p.add_subparsers(dest="cmd", required=True)

    p_api = sub.add_parser("script-api")
    p_api.add_argument("--qt-dir", type=Path, required=True)
    p_api.add_argument("--out", type=Path, required=True)

    p_def = sub.add_parser("defs")
    p_def.add_argument("--dumpbin", required=True)
    p_def.add_argument("--lib", required=True)
    p_def.add_argument("--out-dir", type=Path, required=True)
    p_def.add_argument("--ui", nargs="+", type=Path, required=True)
    p_def.add_argument("--host", nargs="+", type=Path, required=True)

    args = p.parse_args()
    if args.cmd == "script-api":
        gen_script_api(args.qt_dir, args.out)
    else:
        gen_defs(args.dumpbin, args.lib, args.ui, args.host, args.out_dir)


if __name__ == "__main__":
    main()

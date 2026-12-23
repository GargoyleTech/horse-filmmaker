"""Compile one game unit for every game DLL that builds it, without touching the ninja state.

    scripts\\check_game_unit.cmd client game/client/c_rope.cpp [--games tf2,portal2] [--like game/client/c_sprite.cpp]

<side> is client or server, <rel> the unit path inside src/games/<layer>/<side>/ (as listed in
<game>/<side>_units.txt). The unit is found in whichever layer holds it now (common or the game),
so it can be checked right after it moved. A unit no game lists yet (a new file) borrows the
flags of --like, or of another unit in the same directory. Objects go to a temp folder.
Requires build/release/compile_commands.json (configure with -DCMAKE_EXPORT_COMPILE_COMMANDS=ON)
and an MSVC environment (the .cmd wrapper provides it).
"""
import argparse, concurrent.futures, json, os, re, shlex, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAMES = ROOT / 'src' / 'games'
CC = ROOT / 'build' / 'release' / 'compile_commands.json'
TARGETS = {'tf2': 'tf2', 'tf_movies': 'tf2', 'portal2': 'portal2', 'hl2': 'hl2'}


def load():
    out = {}
    for e in json.loads(CC.read_text()):
        m = re.search(r'CMakeFiles[\\/](\w+?)_(client|server)\.dir', e['command'])
        if not m:
            continue
        f = e['file'].replace('\\', '/')
        mm = re.search(r'/src/games/[^/]+/(client|server|shared)/(.+)$', f)
        if not mm:
            continue
        out.setdefault((m.group(1), m.group(2)), {})[mm.group(2)] = e
    return out


def locate(game_dir, side, rel):
    hits = [GAMES / l / s / rel for l in (game_dir, 'common') for s in (side, 'shared')]
    hits = [p for p in hits if p.exists()]
    return hits


def run(game, side, rel, entry, tmp):
    game_dir = TARGETS[game]
    hits = locate(game_dir, side, rel)
    if len(hits) != 1:
        return game, False, f'{rel}: found in {len(hits)} layers of {game} ({[str(h) for h in hits]})'
    cmd = entry['command']
    cmd = re.sub(r'(?<=\s)/Fo\S+', lambda m: f'/Fo"{tmp}\\{game}.obj"', cmd)
    cmd = re.sub(r'(?<=\s)/Fd\S+', lambda m: f'/Fd"{tmp}\\{game}.pdb"', cmd)
    src = entry['file']
    cmd = cmd.replace(src, str(hits[0]).replace('\\', '/'))
    cmd = cmd.replace(src.replace('/', '\\'), str(hits[0]))
    r = subprocess.run(cmd, shell=True, capture_output=True, text=True, errors='replace', cwd=entry['directory'])
    lines = [l for l in (r.stdout + r.stderr).splitlines() if re.search(r'\berror\b|fatal', l)]
    return game, r.returncode == 0, '\n'.join(lines[:40])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('side', choices=['client', 'server', 'file'])
    ap.add_argument('rel', nargs='+')
    ap.add_argument('--games', default='tf2,tf_movies,portal2,hl2')
    ap.add_argument('--like')
    a = ap.parse_args()
    ok_all = True
    tmp = tempfile.mkdtemp(prefix='sfm_unit_')
    if a.side == 'file':
        # Any source outside the game layers (engine, core, editor...): compile every target's command.
        entries = json.loads(CC.read_text())
        for rel in a.rel:
            want = (ROOT / rel).resolve()
            hits = [e for e in entries if Path(e['file']).resolve() == want]
            if not hits:
                print(f'[skip] {rel}: no compile command')
            for i, e in enumerate(hits):
                cmd = re.sub(r'(?<=\s)/Fo\S+', lambda m: f'/Fo"{tmp}\\f{i}.obj"', e['command'])
                cmd = re.sub(r'(?<=\s)/Fd\S+', lambda m: f'/Fd"{tmp}\\f{i}.pdb"', cmd)
                r = subprocess.run(cmd, shell=True, capture_output=True, text=True, errors='replace', cwd=e['directory'])
                tgt = re.search(r'CMakeFiles[\\/]([^\\/]+)\.dir', e['command'])
                ok_all &= r.returncode == 0
                print(f'[{"ok" if r.returncode == 0 else "FAIL"}] {tgt.group(1) if tgt else "?"} {rel}')
                if r.returncode:
                    print('\n'.join(l for l in (r.stdout + r.stderr).splitlines() if re.search(r'\berror\b|fatal', l))[:4000])
        sys.exit(0 if ok_all else 1)
    db = load()
    jobs = []
    for rel in a.rel:
        rel = rel.replace('\\', '/')
        for game in a.games.split(','):
            units = db.get((game, a.side), {})
            entry = units.get(rel) or (units.get(a.like) if a.like else None)
            if entry is None and not a.like:
                d = rel.rsplit('/', 1)[0]
                listed = (GAMES / TARGETS[game] / f'{a.side}_units.txt').read_text().split()
                if rel not in listed:
                    print(f'[skip] {game}: {rel} is not in {TARGETS[game]}/{a.side}_units.txt')
                    continue
                entry = next((e for r, e in units.items() if r.startswith(d + '/')), None)
            if entry is None:
                print(f'[skip] {game}: no compile command to borrow for {rel}')
                continue
            sub = os.path.join(tmp, re.sub(r'\W', '_', rel))
            os.makedirs(sub, exist_ok=True)
            jobs.append((game, rel, entry, sub))
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as ex:
        futs = {ex.submit(run, g, a.side, r, e, t): (g, r) for g, r, e, t in jobs}
        for f in concurrent.futures.as_completed(futs):
            g, r = futs[f]
            game, ok, msg = f.result()
            ok_all &= ok
            print(f'[{"ok" if ok else "FAIL"}] {game} {a.side}/{r}')
            if not ok:
                print(msg)
    sys.exit(0 if ok_all else 1)


if __name__ == '__main__':
    main()

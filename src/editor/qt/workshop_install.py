"""Download one SFM legacy Workshop ZIP, review it, and await explicit approval."""
import argparse
import ctypes as c
import json
import os
import threading
from pathlib import Path
import sys
import tempfile
import time

# The UI runs isolated Python. Only import our own sibling modules.
sys.path.insert(0, str(Path(__file__).resolve().parent))
from workshop_account import APP, Account, DownloadResult, B, H, I, P, U


def send(event, **details):
    print('SFM_INSTALL ' + json.dumps(dict(event=event, **details), ensure_ascii=True), flush=True)


def download(api, item, account, archive, canceled=lambda: False):
    if not api.init():
        raise RuntimeError('Start Steam and sign in before downloading.')
    try:
        api.connect()
        if api.account != account:
            raise RuntimeError('Steam account changed. Refresh Steam Lists.')
        if item not in api.items(6):
            raise RuntimeError('This item is no longer subscribed. Refresh Steam Lists.')
        row = api.find(item, 1)[0].get(item, {})
        if not row.get('eligible'):
            raise RuntimeError('Steam did not return an available SFM item.')
        handle = int(row['file'])
        if handle in (0, 2**64 - 1):
            raise RuntimeError('This item does not provide a legacy SFM Workshop file.')
        storage = api.interface('RemoteStorage_v016')
        start = api.bind('ISteamRemoteStorage_UGCDownload', H, P, H, U)
        read = api.bind('ISteamRemoteStorage_UGCRead', I, P, H, P, I, U, I)
        status = api.bind('ISteamRemoteStorage_GetUGCDownloadProgress', B, P, H, P, P)
        last = 0

        def progress():
            nonlocal last
            if canceled():
                raise InterruptedError('Download canceled.')
            now = time.monotonic()
            if now - last < .3:
                return
            last = now
            done, total = I(), I()
            if status(storage, handle, c.byref(done), c.byref(total)):
                send('download', done=done.value, total=total.value)

        result = api.receive(start(storage, handle, 0), DownloadResult(), 1317, progress)
        if result.result != 1 or result.app != APP or result.handle != handle or result.size <= 0:
            raise RuntimeError('Steam could not deliver this SFM file (result %d).' % result.result)
        if row['size'] > 0 and result.size != row['size']:
            raise RuntimeError('The file size changed during download. Refresh the list.')
        offset = 0
        chunk = c.create_string_buffer(min(result.size, 4 * 1024**2))
        with archive.open('xb') as f:
            while offset < result.size:
                if canceled():
                    raise InterruptedError('Download canceled.')
                count = min(len(chunk), result.size - offset)
                received = read(storage, handle, chunk, count, offset, 0)
                if not 0 < received <= count:
                    raise RuntimeError('Steam returned an incomplete Workshop file.')
                f.write(memoryview(chunk)[:received])
                offset += received
        return row
    finally:
        api.shutdown()


def main():
    from workshop_files import prepare
    parser = argparse.ArgumentParser()
    parser.add_argument('item')
    parser.add_argument('account', type=int)
    args = parser.parse_args()
    if str(int(args.item)) != args.item or not 0 < int(args.item) < 2**64 - 1:
        raise ValueError('Invalid Workshop ID.')
    game = Path(__file__).resolve().parents[3] / 'build/native/game'
    if Path.cwd().resolve() != game or c.sizeof(DownloadResult) != 296:
        raise RuntimeError('Run the x64 Workshop installer from the private game folder.')
    with tempfile.TemporaryDirectory(dir=game.parent, prefix='sfm-workshop-') as folder:
        stage = Path(folder)
        archive = stage / 'download.zip'
        api = Account(c.CDLL(str(game / 'bin/steam_api64.dll')))
        # The dialog closes its write channel on cancellation. Watch EOF even
        # during Steam polling so ordinary cancellation cleans up the stage.
        reply = []
        ready = threading.Event()
        def listen():
            try:
                data = os.read(sys.stdin.fileno(), 80)
                reply.append(data.strip() if ready.is_set() else b'')
            except OSError:
                reply.append(b'')
        reader = threading.Thread(target=listen, daemon=True)
        reader.start()
        row = download(api, args.item, args.account, archive, lambda: bool(reply))
        if reply:
            return
        send('checking')
        files, commit = prepare(game, stage, archive, args.item, row['title'], row['updated'])
        ready.set()
        send('review', id=args.item, title=row['title'], files=files)
        # EOF, a closed dialog or a failed preview must never authorize a commit.
        reader.join()
        if reply != [('install ' + args.item).encode('ascii')]:
            send('canceled')
            return
        if not files or any(f['state'] == 'conflict' for f in files):
            raise RuntimeError('Resolve file conflicts before installing this item.')
        commit()
        send('installed', id=args.item)


if __name__ == '__main__':
    try:
        main()
    except Exception as error:
        send('error', message=str(error)[:1500])
        sys.exit(1)

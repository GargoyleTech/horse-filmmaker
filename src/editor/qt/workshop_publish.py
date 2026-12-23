"""One explicitly confirmed SFM Workshop ZIP submission per isolated process."""
import ctypes as c
import json
from pathlib import Path
import sys
import uuid
import zipfile

# -I excludes the script directory. Import the adjacent helper, never the game cwd.
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from workshop_account import APP, Account, B, Completed, Details, H, I, P, U
sys.path.pop(0)

S = c.c_char_p
INVALID = 2**64 - 1
CATEGORIES = {'sound', 'models', 'maps', 'particles', 'scripts', 'materials', 'elements'}


# source-sdk-2013 public/steam/isteamremotestorage.h (v016, Win64)
class Tags(c.Structure):
    _fields_ = [('strings', c.POINTER(S)), ('count', I)]


class PublishResult(c.Structure):
    # RemoteStoragePublishFileResult_t and RemoteStorageUpdatePublishedFileResult_t
    _fields_ = [('result', I), ('id', H), ('legal', B)]


def validate(data):
    for key in ('title', 'description', 'category', 'zip', 'preview', 'id', 'changes', 'account'):
        if not isinstance(data.get(key), str) or '\0' in data[key]:
            raise ValueError('Missing or invalid ' + key + '.')
    for key, limit in [('account', 2**32), ('id', INVALID)]:
        value = data[key]
        if key == 'id' and not value:
            continue
        if not value.isascii() or not value.isdecimal() or value.startswith('0') or int(value) >= limit:
            raise ValueError('Invalid Workshop ' + key + '.')
    # CQWorkshopUploadDialog file type 0 (Image) publishes one picture as
    # k_EWorkshopFileTypeArt (MapWorkshopEnum_1b30e0). Art is never updated here.
    if 'art' in data and type(data['art']) is not bool:
        raise ValueError('Invalid art flag.')
    if data.get('art'):
        if data['category'] != 'images' or data['id']:
            raise ValueError('Images are published as new art items only.')
    elif data['category'] not in CATEGORIES:
        raise ValueError('Unknown SFM ZIP category.')
    if type(data.get('visibility')) is not int or data['visibility'] not in (0, 1, 2):
        raise ValueError('Unknown Workshop visibility.')
    if not data['title'].strip():
        raise ValueError('A title is required.')
    for key, limit in [('title', 128), ('description', 7999), ('changes', 7999)]:
        if len(data[key].encode()) > limit:
            raise ValueError('%s exceeds %d UTF-8 bytes.' % (key, limit))
    tags = data.get('tags')
    if not isinstance(tags, list) or any(not isinstance(t, str) or not t.strip()
                                         or ',' in t or '\0' in t for t in tags):
        raise ValueError('Expected a list of individual Workshop tags.')
    if len(','.join(tags).encode()) > 1024:
        raise ValueError('Workshop tags exceed 1024 UTF-8 bytes.')
    for key in ('zip', 'preview'):
        path = Path(data[key])
        if not path.is_absolute() or not path.is_file():
            raise ValueError('Expected an absolute file path for ' + key + '.')


class Publisher(Account):
    def remote(self, name, result, *args):
        return self.bind('ISteamRemoteStorage_' + name, result, P, *args)

    def check_user(self, expected):
        user = self.interface('User_v023')
        steam_id = self.bind('ISteamUser_GetSteamID', H, P)(user)
        if (not self.bind('ISteamUser_BLoggedOn', B, P)(user)
                or self.account != int(expected) or steam_id & 0xffffffff != self.account):
            raise RuntimeError('Steam account changed. Refresh the Workshop lists.')
        return steam_id

    def upload(self, source, name, size, account):
        start = self.remote('FileWriteStreamOpen', H, S)
        write = self.remote('FileWriteStreamWriteChunk', B, H, P, I)
        close = self.remote('FileWriteStreamClose', B, H)
        cancel = self.remote('FileWriteStreamCancel', B, H)
        source.seek(0)
        self.check_user(account)
        stream = start(self.storage, name)
        if stream == INVALID:
            raise RuntimeError('Could not open a Steam Cloud stream.')
        try:
            while size:
                chunk = source.read(min(size, 8 * 1024 * 1024))
                if not chunk or not write(self.storage, stream, chunk, len(chunk)):
                    raise RuntimeError('Could not upload ' + name.decode() + '.')
                size -= len(chunk)
            if source.read(1):
                raise RuntimeError('File changed during upload.')
        except BaseException:
            cancel(self.storage, stream)
            raise
        if not close(self.storage, stream):
            raise RuntimeError('Steam Cloud could not finish writing ' + name.decode() + '.')

    def submit(self, data, archive, preview):
        item, account = data['id'], data['account']
        steam_id = self.check_user(account)
        if item:
            row = self.find(item, 1)[0].get(item, {})
            if not row.get('eligible') or row['owner'] != str(steam_id):
                raise RuntimeError('Only your own available SFM community items can be updated.')

        self.storage = self.interface('RemoteStorage_v016')
        total, available = H(), H()
        quota = self.remote('GetQuota', B, P, P)
        if not quota(self.storage, c.byref(total), c.byref(available)):
            raise RuntimeError('Unable to check Steam Cloud quota.')
        size, preview_size = archive.seek(0, 2), preview.seek(0, 2)
        if size + preview_size > available.value:
            raise RuntimeError('Insufficient Steam Cloud space for the ZIP and preview.')

        base = (data['category'] + '/' + str(uuid.uuid4())).encode()
        art = bool(data.get('art'))
        if art:
            archive.seek(0)
            extension = b'.png' if archive.read(4) == b'\x89PNG' else b'.jpg'
        file_name, preview_name = base + (extension if art else b'.zip'), base + b'_preview.jpg'
        self.upload(preview, preview_name, preview_size, account)
        self.upload(archive, file_name, size, account)
        self.check_user(account)

        strings = (S * len(data['tags']))(*(t.encode() for t in data['tags']))
        tags = Tags(strings, len(strings))
        title, description = data['title'].encode(), data['description'].encode()
        if item:
            create = self.remote('CreatePublishedFileUpdateRequest', H, H)
            handle = create(self.storage, int(item))
            if handle == INVALID:
                raise RuntimeError('Steam refused the Workshop update request.')
            for field, kind, value in (
                ('File', S, file_name), ('PreviewFile', S, preview_name),
                ('Title', S, title), ('Description', S, description),
                ('SetChangeDescription', S, (data['changes'] or 'Changed by SFM').encode()),
                ('Visibility', I, data['visibility']), ('Tags', P, c.byref(tags)),
            ):
                setter = self.remote('UpdatePublishedFile' + field, B, H, kind)
                if not setter(self.storage, handle, value):
                    raise RuntimeError('Steam rejected the update field ' + field + '.')
            call = self.remote('CommitPublishedFileUpdate', H, H)(self.storage, handle)
        else:
            publish = self.remote('PublishWorkshopFile', H, S, S, U, S, S, I, P, I)
            call = publish(self.storage, file_name, preview_name, APP, title, description,
                           data['visibility'], c.byref(tags), 3 if art else 0)
        if not call:
            raise RuntimeError('Steam refused the Workshop submission.')
        try:
            # Use Account.receive's long transfer timeout and keep pumping callbacks.
            reply = self.receive(call, PublishResult(), 1316 if item else 1309,
                                 lambda: self.check_user(account))
        except RuntimeError as exc:
            raise RuntimeError('Submission unconfirmed. Check your published items before retrying.') from exc
        if reply.result != 1:
            return dict(ok=False, id=item, legal=reply.legal,
                        error='Workshop submission failed (Steam result %d).' % reply.result)
        if reply.id in (0, INVALID) or (item and str(reply.id) != item):
            raise RuntimeError('Unexpected result ID. Check your published items before retrying.')
        return dict(ok=True, id=str(reply.id), legal=reply.legal)


def main():
    root = HERE.parents[2] / 'build/native/game'
    if Path.cwd().resolve() != root.resolve():
        raise RuntimeError('Run the publisher from the staged SFM game folder.')
    if (c.sizeof(P), c.sizeof(Details), c.sizeof(Completed), c.sizeof(PublishResult)) != (8, 9776, 280, 24):
        raise RuntimeError('Use 64-bit Python with the supported Steam API layout.')
    if len(sys.argv) != 2 or not Path(sys.argv[1]).is_absolute():
        raise ValueError('Expected one absolute JSON request path.')
    data = json.loads(Path(sys.argv[1]).read_text(encoding='utf-8-sig'))
    validate(data)
    expected = 'publish %s %s\n' % (data['account'], data['id'] or 'new')
    if sys.stdin.readline(128) != expected:
        raise RuntimeError('Missing or incorrect publish confirmation.')
    with open(data['zip'], 'rb') as archive, open(data['preview'], 'rb') as preview:
        if data.get('art'):
            # The art file is the picture itself: a JPEG or PNG, never a ZIP.
            magic = archive.read(8)
            if not (magic.startswith(b'\xff\xd8\xff') or magic == b'\x89PNG\r\n\x1a\n'):
                raise ValueError('A JPEG or PNG image is required.')
        else:
            with zipfile.ZipFile(archive) as package:
                if not any(not entry.is_dir() for entry in package.infolist()):
                    raise ValueError('The Workshop ZIP is empty.')
        if preview.read(3) != b'\xff\xd8\xff':
            raise ValueError('A JPEG preview is required.')
        client = Publisher(c.CDLL(str(root / 'bin/steam_api64.dll')))
        if not client.init():
            raise RuntimeError('Steam is unavailable. Sign in and try again.')
        try:
            client.connect()
            return client.submit(data, archive, preview)
        finally:
            client.shutdown()


if __name__ == '__main__':
    try:
        result = main()
    except Exception as error:
        result = dict(ok=False, id='', legal=False, error=str(error))
    print('SFM_PUBLISH ' + json.dumps(result, ensure_ascii=True))
    sys.exit(0 if result['ok'] else 1)

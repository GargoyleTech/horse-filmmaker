"""Isolated x64 Workshop client. Read-only unless given an explicit item action."""
import argparse
import ctypes as c
import json
from pathlib import Path
import sys
import time

APP = 1840
U, I, H, P, B = c.c_uint32, c.c_int32, c.c_uint64, c.c_void_p, c.c_bool


# source-sdk-2013 public/steam/isteamugc.h, STEAMUGC_INTERFACE_VERSION017
class Details(c.Structure):
    _fields_ = [('id', H), ('result', I), ('kind', I), ('creator', U), ('consumer', U),
                ('title', c.c_char * 129), ('description', c.c_char * 8000),
                ('owner', H), ('created', U), ('updated', U), ('added', U),
                ('visibility', I), ('banned', B), ('accepted', B), ('truncated', B),
                ('tags', c.c_char * 1025), ('file', H), ('preview', H),
                ('filename', c.c_char * 260), ('size', I), ('preview_size', I),
                ('url', c.c_char * 256), ('up', U), ('down', U),
                ('score', c.c_float), ('children', U)]


class Completed(c.Structure):
    _fields_ = [('handle', H), ('result', I), ('count', U), ('total', U),
                ('cached', B), ('cursor', c.c_char * 256)]


class DownloadResult(c.Structure):
    _fields_ = [('result', I), ('handle', H), ('app', U), ('size', I),
                ('filename', c.c_char * 260), ('owner', H)]


class SubscriptionResult(c.Structure):
    _fields_ = [('result', I), ('id', H)]


class DeleteItemResult(c.Structure):
    # DeleteItemResult_t uses k_iSteamUGCCallbacks + 17.
    _fields_ = [('result', I), ('id', H)]


class Account:
    def __init__(self, dll):
        self.dll = dll
        self.pump = self.bind('RunCallbacks', None)
        self.init = self.bind('Init', B)
        self.shutdown = self.bind('Shutdown', None)

    def bind(self, name, result, *args):
        fn = getattr(self.dll, 'SteamAPI_' + name)
        fn.argtypes, fn.restype = args, result
        return fn

    def interface(self, name):
        obj = self.bind('Steam' + name, P)()
        if not obj:
            raise RuntimeError('Steam did not provide the ' + name + ' interface.')
        return obj

    def connect(self):
        self.utils = self.interface('Utils_v010')
        if self.bind('ISteamUtils_GetAppID', U, P)(self.utils) != APP:
            raise RuntimeError('The Steam client is not running under SFM app ID 1840.')
        user = self.interface('User_v023')
        if not self.bind('ISteamUser_BLoggedOn', B, P)(user):
            raise RuntimeError('Sign in to Steam and reconnect.')
        self.steam_id = self.bind('ISteamUser_GetSteamID', H, P)(user)
        self.account = self.steam_id & 0xffffffff
        if not self.account:
            raise RuntimeError('Steam did not return an account.')
        self.ugc = self.interface('UGC_v017')
        self.friends = self.interface('Friends_v017')
        self.create = self.bind('ISteamUGC_CreateQueryUserUGCRequest', H, P, U, I, I, I, U, U, U)
        self.send = self.bind('ISteamUGC_SendQueryUGCRequest', H, P, H)
        self.release = self.bind('ISteamUGC_ReleaseQueryUGCRequest', B, P, H)
        self.detail = self.bind('ISteamUGC_GetQueryUGCResult', B, P, H, U, P)
        self.done = self.bind('ISteamUtils_IsAPICallCompleted', B, P, H, P)
        self.result = self.bind('ISteamUtils_GetAPICallResult', B, P, H, P, I, I, P)
        self.request = self.bind('ISteamFriends_RequestUserInformation', B, P, H, B)
        self.name = self.bind('ISteamFriends_GetFriendPersonaName', c.c_char_p, P, H)

    def receive(self, call, data, callback, progress=None):
        if not call:
            raise RuntimeError('Steam refused the Workshop query.')
        failed = B()
        limit = time.monotonic() + (900 if progress else 15)
        while not self.done(self.utils, call, c.byref(failed)):
            if time.monotonic() > limit:
                raise RuntimeError('Steam timed out. Please retry.')
            self.pump()
            if progress:
                progress()
            time.sleep(.03)
        if failed.value or not self.result(self.utils, call, c.byref(data), c.sizeof(data), callback,
                                           c.byref(failed)) or failed.value:
            raise RuntimeError('Steam could not return the Workshop results.')
        return data

    def wait(self, handle):
        data = self.receive(self.send(self.ugc, handle), Completed(), 3401)
        if data.handle != handle or data.result != 1 or data.count > 50:
            raise RuntimeError('Steam Workshop query failed (result %d).' % data.result)
        return data

    def query(self, handle, text=None):
        if handle in (0, 2**64 - 1):
            raise RuntimeError('Could not start the Workshop query.')
        try:
            if text:
                search = self.bind('ISteamUGC_SetSearchText', B, P, H, c.c_char_p)
                if not search(self.ugc, handle, text.encode('utf8')):
                    raise RuntimeError('Steam rejected the search text.')
            # Short summaries could silently replace a full description on update.
            long_text = self.bind('ISteamUGC_SetReturnLongDescription', B, P, H, B)
            if not long_text(self.ugc, handle, True):
                raise RuntimeError('Steam could not request full Workshop descriptions.')
            data = self.wait(handle)
            rows = {}
            for index in range(data.count):
                d = Details()
                if not self.detail(self.ugc, handle, index, c.byref(d)) or not d.id:
                    raise RuntimeError('Steam returned incomplete item details.')
                if d.result != 1:
                    rows[str(d.id)] = dict(title='', owner='0', updated=0, tags='', error=d.result)
                    continue
                if d.consumer != APP:
                    raise RuntimeError('This item does not belong to the SFM Workshop.')
                rows[str(d.id)] = dict(title=d.title.decode('utf8', 'replace'), owner=str(d.owner),
                                       updated=d.updated, tags=d.tags.decode('utf8', 'replace'),
                                       eligible=d.kind == 0 and not d.banned, file=str(d.file), size=d.size,
                                       filename=d.filename.decode('utf8', 'replace'), kind=d.kind,
                                       url=d.url.decode('utf8', 'replace'),
                                       description=d.description.decode('utf8', 'replace'),
                                       visibility=d.visibility, truncated=d.truncated)
            return rows, data.total
        finally:
            self.release(self.ugc, handle)

    def find(self, text, page):
        if not 1 <= page <= 1000 or len(text.encode('utf8')) > 512:
            raise RuntimeError('Invalid Workshop search page or text length.')
        if text.isascii() and text.isdecimal():
            if not 0 < int(text) < 2**64 - 1:
                raise RuntimeError('Invalid Workshop item number.')
            create = self.bind('ISteamUGC_CreateQueryUGCDetailsRequest', H, P, P, U)
            return self.query(create(self.ugc, c.byref(H(int(text))), 1))
        create = self.bind('ISteamUGC_CreateQueryAllUGCRequestPage', H, P, I, I, U, U, U)
        return self.query(create(self.ugc, 11 if text else 0, 0, 0, APP, page), text)

    def change(self, action, item, expected_account):
        if self.account != expected_account:
            raise RuntimeError('The signed-in Steam account changed. Refresh the lists.')
        if str(int(item)) != item or not 0 < int(item) < 2**64 - 1:
            raise RuntimeError('Invalid Workshop ID.')
        adding = action == 'subscribe'
        if action not in ('subscribe', 'unsubscribe'):
            raise RuntimeError('Invalid Workshop action.')
        if (item in self.items(6)) == adding:
            raise RuntimeError('Subscription state changed. Refresh the lists.')
        if adding and not self.find(item, 1)[0].get(item, {}).get('eligible'):
            raise RuntimeError('This is not an available SFM community item.')
        fn = self.bind('ISteamUGC_' + ('SubscribeItem' if adding else 'UnsubscribeItem'), H, P, H)
        reply = self.receive(fn(self.ugc, int(item)), SubscriptionResult(), 1313 if adding else 1315)
        if reply.id != int(item) or reply.result != 1:
            raise RuntimeError('Steam could not confirm the subscription change (result %d).' % reply.result)
        return dict(action=action, id=item, account=str(self.account))

    def delete(self, item, expected_account):
        if expected_account is None or self.account != expected_account:
            raise RuntimeError('The signed-in Steam account changed. Refresh the lists.')
        if not item.isascii() or not item.isdecimal() or str(int(item)) != item or not 0 < int(item) < 2**64 - 1:
            raise RuntimeError('Invalid Workshop ID.')
        row = self.items(0).get(item)
        if not row or row.get('owner') != str(self.steam_id) or row.get('error'):
            raise RuntimeError('Only your own published SFM Workshop items can be deleted.')
        user = self.interface('User_v023')
        if not self.bind('ISteamUser_BLoggedOn', B, P)(user) or self.bind('ISteamUser_GetSteamID', H, P)(user) != self.steam_id:
            raise RuntimeError('The signed-in Steam account changed. Refresh the lists.')
        delete = self.bind('ISteamUGC_DeleteItem', H, P, H)
        result = self.receive(delete(self.ugc, int(item)), DeleteItemResult(), 3417)
        if result.id != int(item) or result.result != 1:
            raise RuntimeError('Steam could not confirm deletion (result %d).' % result.result)
        return dict(action='delete', id=item, account=str(self.account))

    def details(self, item, expected_account):
        # Retail RequestFileDetails_1b7e10: refresh a single file's details.
        if expected_account is None or self.account != expected_account:
            raise RuntimeError('The signed-in Steam account changed. Refresh the lists.')
        if not item.isascii() or not item.isdecimal() or str(int(item)) != item or not 0 < int(item) < 2**64 - 1:
            raise RuntimeError('Invalid Workshop ID.')
        row = self.find(item, 1)[0].get(item)
        if not row:
            raise RuntimeError('Steam returned no details for this item. Refresh the lists.')
        return dict(action='details', id=item, account=str(self.account), item=row)

    def quota(self):
        # The v016 interface and uint64 outputs are also used by the publisher.
        try:
            storage = self.interface('RemoteStorage_v016')
            quota = self.bind('ISteamRemoteStorage_GetQuota', B, P, P, P)
            total, available = H(), H()
            if quota(storage, c.byref(total), c.byref(available)):
                return dict(quotaTotal=total.value, quotaAvailable=available.value)
        except (AttributeError, RuntimeError, OSError):
            pass
        return {}

    def items(self, kind, deadline=None):
        rows = {}
        for page in range(1, 1001):
            # An optional overall deadline keeps a slow or long list read inside
            # the caller's process timeout (each page may still take up to 15 s).
            if deadline is not None and time.monotonic() > deadline:
                raise RuntimeError('Steam timed out. Please retry.')
            # All content types for SFM as consumer, regardless of creator app.
            handle = self.create(self.ugc, self.account, kind, -1, 0, 0, APP, page)
            batch, total = self.query(handle)
            rows.update(batch)
            if len(rows) >= total:
                return rows
            if not batch:
                break
        raise RuntimeError('Steam returned a partial list. Refresh to try again.')

    def dlc(self, action=None, app=None):
        # mainwindow_filemenu_r20.cpp OnAboutToShowFileMenu and CQSteamController
        # InstallDLC_163670/UninstallDLC_163760: list subscribed, available DLC and
        # pass one explicitly chosen install or uninstall request to Steam.
        apps = self.interface('Apps_v008')
        count = self.bind('ISteamApps_GetDLCCount', I, P)(apps)
        entry = self.bind('ISteamApps_BGetDLCDataByIndex', B, P, I, P, P, P, I)
        owned = self.bind('ISteamApps_BIsSubscribedApp', B, P, U)
        present = self.bind('ISteamApps_BIsDlcInstalled', B, P, U)
        rows = []
        for index in range(max(0, min(count, 4096))):
            app_id, available, name = U(), B(), c.create_string_buffer(256)
            if not entry(apps, index, c.byref(app_id), c.byref(available), name, 256):
                continue
            if not available.value or not owned(apps, app_id.value):
                continue
            rows.append(dict(id=app_id.value, name=name.value.decode('utf8', 'replace'),
                             installed=bool(present(apps, app_id.value))))
        result = dict(dlc=rows, count=count, account=str(self.account))
        if action:
            row = next((r for r in rows if r['id'] == app), None)
            if row is None:
                raise RuntimeError('This DLC is no longer available to this account. Refresh the DLC list.')
            if row['installed'] != (action == 'uninstall'):
                raise RuntimeError('The DLC install state changed. Refresh the DLC list.')
            fn = self.bind('ISteamApps_' + ('InstallDLC' if action == 'install' else 'UninstallDLC'), None, P, U)
            fn(apps, app)
            result.update(action=action, id=app)
        return result

    def read(self, args):
        if not self.init():
            raise RuntimeError('Steam is unavailable. Start Steam with an account that owns SFM.')
        try:
            self.connect()
            if getattr(args, 'dlc', False) or getattr(args, 'install_dlc', None) or getattr(args, 'uninstall_dlc', None):
                if (args.install_dlc or args.uninstall_dlc) and self.account != args.account:
                    raise RuntimeError('The signed-in Steam account changed. Refresh the DLC list.')
                if args.install_dlc:
                    return self.dlc('install', args.install_dlc)
                if args.uninstall_dlc:
                    return self.dlc('uninstall', args.uninstall_dlc)
                return self.dlc()
            if getattr(args, 'identity', False):
                persona = self.bind('ISteamFriends_GetPersonaName', c.c_char_p, P)(self.friends)
                result = dict(account=str(self.account), persona=(persona or b'').decode('utf8', 'replace'))
                if getattr(args, 'published', False):
                    # ValidateUpload_1c3380 checks m_Published before a new upload.
                    # A failed list read only skips that check; the identity stays usable.
                    # Bounded well below the Qt helper's 120 s kill (last page <= 15 s more).
                    try:
                        result['published'] = self.items(0, time.monotonic() + 60)
                    except RuntimeError:
                        pass
                return result
            if getattr(args, 'delete', None):
                return self.delete(args.delete, args.account)
            if getattr(args, 'details', None):
                return self.details(args.details, args.account)
            if args.subscribe or args.unsubscribe:
                return self.change('subscribe' if args.subscribe else 'unsubscribe',
                                   args.subscribe or args.unsubscribe, args.account)
            found, total = self.find(args.search, args.page) if args.search is not None else ({}, 0)
            subscribed, published = self.items(6), self.items(0)
            owners = {int(row['owner']) for items in (subscribed, published, found)
                      for row in items.values()} - {0}
            pending = {n for n in owners if self.request(self.friends, n, True)}
            limit = time.monotonic() + 2
            while pending and time.monotonic() < limit:
                self.pump()
                pending = {n for n in pending if self.name(self.friends, n) in
                           (None, b'', b'[unknown]', b'[unassigned]')}
                time.sleep(.05)
            names = {str(n): (self.name(self.friends, n) or b'').decode('utf8', 'replace')
                     for n in owners if n not in pending}
            result = dict(subscribed=subscribed, published=published, names=names,
                          account=str(self.account), found=found, total=total, page=args.page)
            result.update(self.quota())
            return result
        finally:
            self.shutdown()


def main():
    if c.sizeof(P) != 8 or c.sizeof(Details) != 9776 or c.sizeof(Completed) != 280:
        raise RuntimeError('Use 64-bit Python with the supported Steam API layout.')
    root = Path(__file__).resolve().parents[3] / 'build/native/game'
    if Path.cwd().resolve() != root.resolve():
        raise RuntimeError('Run the Workshop reader from the staged SFM game folder.')
    parser = argparse.ArgumentParser()
    operations = parser.add_mutually_exclusive_group()
    operations.add_argument('--subscribe', type=str)
    operations.add_argument('--unsubscribe', type=str)
    operations.add_argument('--delete', type=str)
    operations.add_argument('--details', type=str)
    operations.add_argument('--search', type=str)
    operations.add_argument('--identity', action='store_true')
    operations.add_argument('--dlc', action='store_true')
    operations.add_argument('--install-dlc', type=int)
    operations.add_argument('--uninstall-dlc', type=int)
    parser.add_argument('--page', type=int, default=1)
    parser.add_argument('--account', type=int)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--published', action='store_true')
    args = parser.parse_args()
    if args.published and not args.identity:
        parser.error('--published is only read with --identity.')
    if args.check and (args.subscribe or args.unsubscribe or args.delete or args.install_dlc or args.uninstall_dlc):
        parser.error('Check mode is read-only.')
    for value in (args.install_dlc, args.uninstall_dlc):
        if value is not None and not 0 < value < 2**32:
            parser.error('Invalid DLC app ID.')
    if (args.install_dlc or args.uninstall_dlc) and args.account is None:
        parser.error('DLC changes require the expected account.')
    data = Account(c.CDLL(str(root / 'bin/steam_api64.dll'))).read(args)
    if args.check:
        print({k: len(v) for k, v in data.items() if isinstance(v, dict)}, data.get('total'))
    else:
        print('SFM_WORKSHOP ' + json.dumps(data, ensure_ascii=True))


if __name__ == '__main__':
    try:
        main()
    except (OSError, AttributeError, RuntimeError, ValueError) as error:
        print('SFM_ERROR ' + str(error))
        sys.exit(1)

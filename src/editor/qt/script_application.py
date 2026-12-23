# PySide keyboard events. Qt supplies the key table used by this build.
# A frontend without Qt widgets has no native key table or qApp object.
for _keyName, _keyCode in (call('widget', 0, 'keyNames') or []):
    setattr(_Qt, _keyName, _keyCode)
_Qt.NoModifier = 0
_Qt.ShiftModifier, _Qt.ControlModifier = 0x02000000, 0x04000000
_Qt.AltModifier, _Qt.MetaModifier = 0x08000000, 0x10000000
_Qt.KeypadModifier, _Qt.GroupSwitchModifier = 0x20000000, 0x40000000
_Qt.SHIFT, _Qt.CTRL, _Qt.ALT, _Qt.META = _Qt.ShiftModifier, _Qt.ControlModifier, _Qt.AltModifier, _Qt.MetaModifier
_Qt.NormalEventPriority, _Qt.LowEventPriority, _Qt.HighEventPriority = 0, -1, 1

class QEvent(object):
    KeyPress, KeyRelease, ShortcutOverride = 6, 7, 51
    def __init__(self, kind):
        self._kind = int(kind)
        self._accepted = self._kind != self.ShortcutOverride
    def type(self): return self._kind
    def isAccepted(self): return self._accepted
    def setAccepted(self, value): self._accepted = bool(value)
    def accept(self): self.setAccepted(True)
    def ignore(self): self.setAccepted(False)
    def spontaneous(self): return False

class QKeyEvent(QEvent):
    def __init__(self, type, key, modifiers, text='', autorep=False, count=1):
        QEvent.__init__(self, type)
        self._key, self._modifiers = int(key), int(modifiers)
        self._text, self._repeat, self._count = text, bool(autorep), int(count)
    def key(self): return self._key
    def modifiers(self): return self._modifiers
    def text(self): return self._text
    def isAutoRepeat(self): return self._repeat
    def count(self): return self._count

def _keyDelivery(target, event, posted, priority=0):
    if not isinstance(target, QWidget) or not isinstance(event, QKeyEvent):
        raise TypeError('Expected a QWidget and QKeyEvent')
    result = target._call('postKey' if posted else 'sendKey', event.type(), event.key(),
                          event.modifiers(), event.text(), event.isAutoRepeat(), event.count(),
                          event.isAccepted(), int(priority))
    if not posted:
        event.setAccepted(result[1])
        return result[0]

def _qtObject(info):
    if not info: return None
    handle, kind = info
    return _wrapObject(handle, getattr(PySide.QtGui, kind, QObject))

class _MetaInfo(object):
    def __init__(self, obj): self._obj = obj
    def className(self): return self._obj._call('className')

QObject.metaObject = lambda self: _MetaInfo(self)
QObject.inherits = lambda self, name: self._call('inherits', name)
QObject.property = lambda self, name: self._call('readProperty', name)
QObject.children = lambda self: [_qtObject(i) for i in self._call('childObjects')]
QWidget.isAncestorOf = lambda self, other: self._call('isAncestorOf', other._id)
QWidget.window = lambda self: _qtObject(self._call('widgetWindow'))
QWidget.parentWidget = lambda self: _qtObject(self._call('parentWidget'))
QWidget.hasFocus = lambda self: self._call('hasFocus')
QWidget.isActiveWindow = lambda self: self._call('isActiveWindow')

class QCoreApplication(QObject):
    # Borrowed handle for the editor application (CQSFMApplication). Never
    # construct a second native owner; QCoreApplication.instance() is qApp.
    @staticmethod
    def instance(): return _application
    @staticmethod
    def postEvent(receiver, event, priority=0): _keyDelivery(receiver, event, True, priority)
    @staticmethod
    def sendEvent(receiver, event): return _keyDelivery(receiver, event, False)

class QApplication(QCoreApplication):
    @staticmethod
    def topLevelWidgets(): return [_qtObject(i) for i in call('widget',0,'topWidgets')]
    @staticmethod
    def focusWidget(): return _qtObject(call('widget',0,'focusWidget'))
    @staticmethod
    def activeWindow(): return _qtObject(call('widget',0,'activeWindow'))
    @staticmethod
    def activeModalWidget(): return _qtObject(call('widget',0,'activeModalWidget'))
    @staticmethod
    def activePopupWidget(): return _qtObject(call('widget',0,'activePopupWidget'))
    @staticmethod
    def keyboardModifiers(): return call('widget',0,'keyboardModifiers')

# CQSFMApplication signals (moc_CQSFMApplication.cpp). The editor emits them
# on qApp and the bridge queues each for its subscribed scripts.
_application = _wrapObject(call('widget', 0, 'application'), QApplication)
if _application is not None:
    _controlSignals(_application, 'InteractiveRenderFinished LevelLoadingStarted LevelLoadingFinished '
                    'DocumentLoaded DocumentSaved DocumentClosed RescanMenusFinished '
                    'EngineWindowGotActivated EngineWindowGotDeactivated BackquoteHasBeenPressed EscapeHasBeenPressed')

class _KeyEventSignal(_BoundSignal):
    # KeyPressedEvent(QKeyEvent*) / KeyReleasedEvent(QKeyEvent*): the editor
    # queues the event fields and slots receive a QKeyEvent copy.
    def emit(self, *args):
        if len(args) == 6 and not isinstance(args[0], QKeyEvent):
            args = (QKeyEvent(*args),)
        _BoundSignal.emit(self, *args)
    __call__ = emit

if _application is not None:
    for _keySignalName in ('KeyPressedEvent', 'KeyReleasedEvent'):
        _keySignal = _application._signal(_keySignalName)
        _keySignal.__class__ = _KeyEventSignal
        setattr(_application, _keySignalName, _keySignal)
    del _keySignalName, _keySignal
# CQSFMApplication slots: LoadStyleSheets_99340 reapplies valve_base, sfm and
# propertyeditor .qss from tools:stylesheets; RemoveStyleSheet clears it.
if _application is not None:
    _application.LoadStyleSheets = lambda: call('widget', 0, 'loadStyleSheets')
    _application.RemoveStyleSheet = lambda: call('widget', 0, 'removeStyleSheet')
PySide.QtCore.QEvent = QEvent
PySide.QtCore.QCoreApplication = QCoreApplication
PySide.QtGui.QKeyEvent = QKeyEvent
PySide.QtGui.QApplication = QApplication
PySide.QtGui.qApp = _application

# pyglue_tabwindow.cpp 0x15b560: retail accepts a null widget handle and empties
# the wrapped extension page (CQWrappedExtensionEditor::SetHostedWidget).
_registerLiveTabWindow = sfmApp.RegisterTabWindow
def _registerTabWindowOrClear(name, title, handle):
    if handle is None or (isinstance(handle, (int, long)) and not isinstance(handle, bool) and handle == 0):
        return call('widget', 0, 'registerTab', name, title, 0)
    return _registerLiveTabWindow(name, title, handle)
sfmApp.RegisterTabWindow = _registerTabWindowOrClear

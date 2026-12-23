# Native IDs are never reused. The native host retains visible tools and active timers.
_widgets = {}
_widgetError = None
_widgetSenders = []

def _releaseWidgets(success):
    global _widgetError
    _widgetError = None
    live = set(call('widget', 0, 'collect', success))
    for i, w in _widgets.items():
        if i in live: continue
        for s in w._signals.values():
            s._slots[:] = []
        del _widgets[i]

def _deliverWidgetEvent():
    event = call('widget', 0, 'event')
    owner = _widgets.get(event[0])
    if owner and event[1] in owner._signals:
        owner._signals[event[1]].emit(*event[2:])

def _widgetSignal(i, name, args):
    global _widgetError
    if _widgetError is not None:
        return False
    try:
        owner = _widgets.get(i)
        if owner and name in owner._signals:
            owner._signals[name].emit(*args)
        return True
    except:
        _widgetError = sys.exc_info()
        return False

class _BoundSignal(object):
    def __init__(self, owner=None, name=None):
        self._name = name
        self._owner, self._slots = owner, []
    def __getitem__(self, kind):
        return self
    def connect(self, slot):
        if not callable(slot):
            raise TypeError('Expected a callable slot')
        if not self._slots and isinstance(self._name, basestring):
            self._owner._call('subscribe', self._name)
        self._slots.append(slot)
        return True
    def disconnect(self, slot=None):
        if slot is None:
            self._slots[:] = []
        else:
            self._slots.remove(slot)
        if not self._slots and isinstance(self._name, basestring):
            self._owner._call('unsubscribe', self._name)
        return True
    def emit(self, *args):
        if self._owner and self._owner._blocked:
            return
        _widgetSenders.append(self._owner)
        try:
            for slot in list(self._slots):
                # Qt permits a shorter slot. Never retry after TypeError as
                # the slot itself may already have edited the session.
                code = getattr(slot, 'func_code', None)
                values = args
                if code and not (code.co_flags & 4):
                    n = code.co_argcount - int(getattr(slot, 'im_self', None) is not None)
                    values = args[:max(0,n)]
                slot(*values)
        finally:
            _widgetSenders.pop()
    __call__ = emit

class Signal(object):
    def __init__(self, *types, **kw):
        pass
    def __get__(self, instance, owner):
        if instance is None: return self
        return instance._signal(self)

def Slot(*types, **kw):
    return lambda func: func

class QObject(object):
    def __init__(self, parent=None, kind='QObject'):
        self._signals, self._blocked = {}, False
        self._id = call('widget', 0, kind, parent._id if parent is not None else 0)
        _widgets[self._id] = self
    def _call(self, op, *args):
        global _widgetError
        if _widgets.get(self._id) is not self:
            raise ReferenceError('This script tool is no longer active')
        value = call('widget', self._id, op, *args)
        if _widgetError is not None:
            kind, error, trace = _widgetError
            _widgetError = None
            raise kind, error, trace
        return value
    def _signal(self, name):
        if name not in self._signals:
            self._signals[name] = _BoundSignal(self, name)
        return self._signals[name]
    def blockSignals(self, blocked):
        old = self._blocked
        self._blocked = bool(blocked)
        return old
    def signalsBlocked(self): return self._blocked
    def sender(self): return _widgetSenders[-1] if _widgetSenders else None
    def parent(self): return _widgets.get(self._call('parent'))
    def setObjectName(self, name): self._call('setObjectName', name)
    def objectName(self): return self._call('objectName')
    def findChildren(self, cls, name=''):
        return [w for w in (_widgets.get(i) for i in self._call('descendants'))
                if isinstance(w, cls) and (not name or w.objectName() == name)]
    def findChild(self, cls, name=''):
        found = self.findChildren(cls, name)
        return found[0] if found else None

PySide.QtCore.QObject = QObject
PySide.QtCore.Signal = Signal
PySide.QtCore.Slot = Slot

class QWidget(QObject):
    def __init__(self, parent=None, kind='QWidget'):
        QObject.__init__(self, parent, kind)
    def setLayout(self, layout): self._call('setLayout', layout._id)
    def layout(self): return _widgets.get(self._call('layout'))
    def setEnabled(self, value): self._call('setEnabled', bool(value))
    def setDisabled(self, value): self.setEnabled(not value)
    def isEnabled(self): return self._call('isEnabled')
    def setVisible(self, value): self._call('setVisible', bool(value))
    def isVisible(self): return self._call('isVisible')
    def setHidden(self, value): self.setVisible(not value)
    def isHidden(self): return self._call('isHidden')
    def hide(self): self.setVisible(False)
    def show(self): self.setVisible(True)
    def raise_(self): self._call('raise')
    def activateWindow(self): self._call('activateWindow')
    def setWindowTitle(self, title): self._call('setWindowTitle', title)
    def windowTitle(self): return self._call('windowTitle')
    def setToolTip(self, text): self._call('setToolTip', text)
    def toolTip(self): return self._call('toolTip')
    def resize(self, w, h): self._call('resize', int(w), int(h))
    def width(self): return self._call('width')
    def height(self): return self._call('height')
    def setFixedSize(self, w, h): self._call('setFixedSize', int(w), int(h))
    def setMinimumSize(self, w, h): self._call('setMinimumSize', int(w), int(h))
    def setFixedWidth(self, w): self._call('setFixedWidth', int(w))
    def setFixedHeight(self, h): self._call('setFixedHeight', int(h))
    def setMinimumWidth(self, w): self._call('setMinimumWidth', int(w))
    def setMinimumHeight(self, h): self._call('setMinimumHeight', int(h))
    def setFocus(self): self._call('setFocus')
    def close(self): return self._call('close')

class QDialog(QWidget):
    Accepted, Rejected = 1, 0
    def __init__(self, parent=None):
        QWidget.__init__(self, parent, 'QDialog')
        self.accepted, self.rejected = self._signal('accepted'), self._signal('rejected')
        self.finished = self._signal('finished')
    def exec_(self): return self._call('exec')
    def accept(self): self._call('accept')
    def reject(self): self._call('reject')
    def done(self, result): self._call('done', int(result))
    def result(self): return self._call('result')
    def setModal(self, modal): self._call('setModal', bool(modal))
    def isModal(self): return self._call('isModal')

class QDialogButtonBox(QWidget):
    NoButton = 0
    (Ok, Save, SaveAll, Open, Yes, YesToAll, No, NoToAll, Abort, Retry, Ignore,
     Close, Cancel, Discard, Help, Apply, Reset, RestoreDefaults) = [1 << i for i in range(10,28)]
    def __init__(self, buttons=0, orientation=1, parent=None):
        if isinstance(buttons, QWidget) or buttons is None:
            parent, buttons = buttons, 0
        if isinstance(orientation, QWidget) or orientation is None:
            parent, orientation = orientation, 1
        if buttons in (1,2):
            orientation, buttons = buttons, 0
        QWidget.__init__(self, parent, 'QDialogButtonBox')
        self.accepted, self.rejected = self._signal('accepted'), self._signal('rejected')
        self.helpRequested = self._signal('helpRequested')
        self.setOrientation(orientation)
        self.setStandardButtons(buttons)
    def setStandardButtons(self, buttons): self._call('setStandardButtons', int(buttons))
    def standardButtons(self): return self._call('standardButtons')
    def setOrientation(self, orientation): self._call('setOrientation', int(orientation))

PySide.QtGui.QWidget = QWidget
PySide.QtGui.QDialog = QDialog
PySide.QtGui.QDialogButtonBox = QDialogButtonBox

# The x64 bridge hands out checked object IDs, never raw process addresses.
shiboken = module('shiboken')
def _cppPointer(widget):
    if not isinstance(widget, QObject) or _widgets.get(widget._id) is not widget:
        raise TypeError('Expected a live Qt object')
    return (widget._id,)
shiboken.getCppPointer = _cppPointer
shiboken.isValid = lambda obj: isinstance(obj, QObject) and _widgets.get(obj._id) is obj
def _registerTabWindow(name, title, handle):
    if isinstance(handle, QWidget): handle = _cppPointer(handle)[0]
    if not isinstance(handle, (int, long)) or handle not in _widgets: return False
    return call('widget', 0, 'registerTab', name, title, handle)
sfmApp.RegisterTabWindow = _registerTabWindow
sfmApp.ShowTabWindow = lambda name: call('widget', 0, 'showTab', name)

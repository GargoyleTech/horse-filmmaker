# PySide-compatible static input dialogs. The caller's parent widget handle
# is passed first (_dialogParent in script_messages.py).
class _ScriptLineEdit(object):
    Normal = 0
    NoEcho = 1
    Password = 2
    PasswordEchoOnEdit = 3

class _ScriptInputDialog(object):
    @staticmethod
    def getText(parent, title, label, echo=_ScriptLineEdit.Normal, text='', flags=0, inputMethodHints=0):
        return tuple(call('input:text', _dialogParent(parent), title, label, int(echo), text, int(flags), int(inputMethodHints)))

    @staticmethod
    def getMultiLineText(parent, title, label, text='', flags=0, inputMethodHints=0):
        return tuple(call('input:multi', _dialogParent(parent), title, label, text, int(flags), int(inputMethodHints)))

    @staticmethod
    def getInt(parent, title, label, value=0, min=-2147483647, max=2147483647, step=1, flags=0):
        return tuple(call('input:int', _dialogParent(parent), title, label, int(value), int(min), int(max), int(step), int(flags)))

    @staticmethod
    def getDouble(parent, title, label, value=0, min=-2147483647, max=2147483647, decimals=1, flags=0):
        return tuple(call('input:double', _dialogParent(parent), title, label, float(value), float(min), float(max), int(decimals), int(flags)))

    @staticmethod
    def getItem(parent, title, label, items, current=0, editable=True, flags=0, inputMethodHints=0):
        if isinstance(items, basestring):
            raise TypeError('Expected a sequence of strings for items')
        items = list(items)
        if not all(isinstance(item, basestring) for item in items):
            raise TypeError('Expected a sequence of strings for items')
        return tuple(call('input:item', _dialogParent(parent), title, label, int(current), bool(editable), int(flags), int(inputMethodHints), *items))

# PySide 1 (Qt 4) name for getInt.
_ScriptInputDialog.getInteger = staticmethod(_ScriptInputDialog.getInt)

PySide.QtGui.QLineEdit = _ScriptLineEdit
PySide.QtGui.QInputDialog = _ScriptInputDialog

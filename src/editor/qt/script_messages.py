# PySide-shaped message boxes. Keep only data in Python and build the
# transient Qt widget on the editor thread at exec_ time.
def _dialogParent(parent):
    # Bridge handle of the caller's parent widget, or 0. QWidget comes from
    # script_widgets.py and is resolved at call time.
    return parent._id if isinstance(parent, QWidget) else 0

class _MessageButton(object):
    def __init__(self, code, label, role):
        self.code, self.label, self.role = code, label, role
    def text(self):
        return self.label
    def setText(self, label):
        self.label = label

class QMessageBox(object):
    NoIcon, Information, Warning, Critical, Question = range(5)
    InvalidRole = -1
    (AcceptRole, RejectRole, DestructiveRole, ActionRole, HelpRole, YesRole,
     NoRole, ResetRole, ApplyRole) = range(9)
    NoButton = 0
    (Ok, Save, SaveAll, Open, Yes, YesToAll, No, NoToAll, Abort, Retry, Ignore,
     Close, Cancel, Discard, Help, Apply, Reset, RestoreDefaults) = [1 << i for i in range(10, 28)]
    YesAll, NoAll = YesToAll, NoToAll

    def __init__(self, icon=NoIcon, title='', text='', buttons=NoButton, parent=None, flags=0):
        if isinstance(icon, QWidget):
            parent, icon = icon, 0
        self._icon = int(icon or 0)
        self._title, self._text, self._info, self._detail = title, text, '', ''
        self._default, self._escape, self._format = 0, 0, _Qt.AutoText
        self._custom, self._standard = [], {}
        self._clicked, self._result = None, 0
        self._parent = parent
        self.setStandardButtons(buttons)
    def setIcon(self, value): self._icon = int(value)
    def icon(self): return self._icon
    def setTextFormat(self, value): self._format = int(value)
    def textFormat(self): return self._format
    def setWindowTitle(self, value): self._title = value
    def windowTitle(self): return self._title
    def setText(self, value): self._text = value
    def text(self): return self._text
    def setInformativeText(self, value): self._info = value
    def informativeText(self): return self._info
    def setDetailedText(self, value): self._detail = value
    def detailedText(self): return self._detail
    def setStandardButtons(self, value):
        value = int(value)
        if value & ~0xffffc00:
            raise ValueError("Invalid standard button mask")
        self._mask = value
        self._standard = dict((k, v) for k, v in self._standard.items() if k & value)
    def standardButtons(self): return self._mask
    def button(self, code):
        if not (self._mask & code) or code & (code - 1): return None
        if code not in self._standard:
            label, role = call('message:button', code)
            self._standard[code] = _MessageButton(code, label, role)
        return self._standard[code]
    def addButton(self, button, role=None):
        if role is None:
            self.setStandardButtons(self._mask | int(button))
            return self.button(int(button))
        item = _MessageButton(-1-len(self._custom), button, int(role))
        self._custom.append(item)
        return item
    def buttons(self):
        return [self.button(1 << i) for i in range(10,28) if self._mask & (1 << i)] + self._custom
    def buttonRole(self, button):
        return button.role if button in self.buttons() else self.InvalidRole
    def standardButton(self, button):
        return button.code if button in self._standard.values() else self.NoButton
    def _code(self, button):
        if isinstance(button, _MessageButton):
            if button not in self.buttons(): raise ValueError("Button belongs to another message box")
            return button.code
        return int(button or 0)
    def setDefaultButton(self, button): self._default = self._code(button)
    def setEscapeButton(self, button): self._escape = self._code(button)
    def clickedButton(self): return self._clicked
    def result(self): return self._result
    def exec_(self):
        args = [self._icon, self._title, self._text, self._info, self._detail,
                self._mask, self._default, self._escape, self._format]
        for b in self._standard.values() + self._custom:
            args.extend([b.code, b.label, b.role])
        self._result, code = call('message:exec', _dialogParent(self._parent), *args)
        if not self._custom and not self._mask: self._mask = self.Ok
        self._clicked = self._custom[-code-1] if code < 0 else self.button(code)
        return self._result
    @staticmethod
    def _run(icon, title, text, buttons, defaultButton, parent=None):
        box = QMessageBox(icon, title, text, buttons, parent)
        box.setDefaultButton(defaultButton)
        return box.exec_()
    @staticmethod
    def information(parent, title, text, buttons=Ok, defaultButton=NoButton):
        return QMessageBox._run(QMessageBox.Information, title, text, buttons, defaultButton, parent)
    @staticmethod
    def warning(parent, title, text, buttons=Ok, defaultButton=NoButton):
        return QMessageBox._run(QMessageBox.Warning, title, text, buttons, defaultButton, parent)
    @staticmethod
    def critical(parent, title, text, buttons=Ok, defaultButton=NoButton):
        return QMessageBox._run(QMessageBox.Critical, title, text, buttons, defaultButton, parent)
    @staticmethod
    def question(parent, title, text, buttons=Yes | No, defaultButton=NoButton):
        return QMessageBox._run(QMessageBox.Question, title, text, buttons, defaultButton, parent)
    @staticmethod
    def about(parent, title, text):
        call("message:about", _dialogParent(parent), title, text)
    @staticmethod
    def aboutQt(parent, title=''):
        call("message:aboutQt", _dialogParent(parent), title)

PySide.QtGui.QMessageBox = QMessageBox

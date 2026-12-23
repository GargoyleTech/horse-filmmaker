# PySide 1 form controls. Native widgets own their state; Python only keeps
# callbacks and arbitrary Python item data (the combo carries integer tokens).
def _controlMethod(name, convert=None):
    def method(self, *args):
        if convert is not None:
            args = tuple(convert(x) for x in args)
        return self._call(name, *args)
    method.__name__ = name
    return method

def _controlMethods(cls, names, convert=None):
    for name in names.split():
        setattr(cls, name, _controlMethod(name, convert))

def _controlSignals(control, names):
    for name in names.split():
        setattr(control, name, control._signal(name))

class _OverloadSignal(_BoundSignal):
    # PySide 1 picks the QString overload with signal[str]. Qt 6 has no
    # string overloads, so route to the text signal the native side emits.
    def __getitem__(self, kind):
        if kind in (str, unicode, basestring) or kind in ('str', 'unicode', 'QString'):
            return self._owner._signal(self._textName)
        return self

def _overloadSignals(control, names):
    for pair in names.split():
        name, textName = pair.split(':')
        signal = control._signal(name)
        signal.__class__ = _OverloadSignal
        signal._textName = textName
        setattr(control, name, signal)

def _textControl(control, kind, text, parent, setter='setText'):
    if isinstance(text, QWidget):
        if parent is not None:
            raise TypeError("Parent specified twice")
        parent, text = text, None
    QWidget.__init__(control, parent, kind)
    if text is not None:
        control._call(setter, text)

class QLineEdit(QWidget):
    Normal, NoEcho, Password, PasswordEchoOnEdit = range(4)
    def __init__(self, text=None, parent=None):
        _textControl(self, 'QLineEdit', text, parent)
        _controlSignals(self, 'textChanged textEdited returnPressed editingFinished selectionChanged cursorPositionChanged')

class QLabel(QWidget):
    def __init__(self, text=None, parent=None):
        _textControl(self, 'QLabel', text, parent)
        _controlSignals(self, 'linkActivated linkHovered')

class QPlainTextEdit(QWidget):
    def __init__(self, text=None, parent=None):
        _textControl(self, 'QPlainTextEdit', text, parent, 'setPlainText')
        _controlSignals(self, 'textChanged selectionChanged cursorPositionChanged modificationChanged')

class QAbstractButton(QWidget):
    def _initButton(self, kind, text, parent):
        _textControl(self, kind, text, parent)
        _controlSignals(self, 'clicked toggled pressed released')

class QPushButton(QAbstractButton):
    def __init__(self, text=None, parent=None):
        self._initButton('QPushButton', text, parent)

class QCheckBox(QAbstractButton):
    def __init__(self, text=None, parent=None):
        self._initButton('QCheckBox', text, parent)
        _controlSignals(self, 'stateChanged')
    def setTristate(self, enabled=True):
        self._call('setTristate', bool(enabled))

class QRadioButton(QAbstractButton):
    def __init__(self, text=None, parent=None):
        self._initButton('QRadioButton', text, parent)

class QGroupBox(QWidget):
    def __init__(self, title=None, parent=None):
        _textControl(self, 'QGroupBox', title, parent, 'setTitle')
        _controlSignals(self, 'clicked toggled')

class QComboBox(QWidget):
    def __init__(self, parent=None):
        QWidget.__init__(self, parent, 'QComboBox')
        self._dataMap = {}
        self._token = 0
        _controlSignals(self, 'currentIndexChanged currentTextChanged editTextChanged activated textActivated highlighted textHighlighted')
        _overloadSignals(self, 'currentIndexChanged:currentTextChanged activated:textActivated highlighted:textHighlighted')
    def _storeItem(self, data):
        if data is None:
            return 0
        self._token += 1
        self._dataMap[self._token] = data
        return self._token
    def addItem(self, text, userData=None):
        self._call('addItem', text, self._storeItem(userData))
    def addItems(self, texts):
        self.insertItems(self.count(), texts)
    def insertItems(self, index, texts):
        if isinstance(texts, basestring):
            raise TypeError('Expected a sequence of strings')
        choices = list(texts)
        if not all(isinstance(name, basestring) for name in choices):
            raise TypeError('Expected a sequence of strings')
        self._call('insertItems', int(index), *choices)
    def insertItem(self, index, text, userData=None):
        self._call('insertItem', int(index), text, self._storeItem(userData))
    def _checkRole(self, role):
        if role != 256:
            raise ValueError('Only Qt.UserRole is supported for combo item data')
    def itemData(self, index, role=256):
        self._checkRole(role)
        return self._dataMap.get(self._call('itemData', int(index)))
    def currentData(self, role=256):
        return self.itemData(self.currentIndex(), role)
    def setItemData(self, index, value, role=256):
        self._checkRole(role)
        if 0 <= index < self.count():
            old = self._call('itemData', int(index))
            self._call('setItemData', int(index), self._storeItem(value))
            self._dataMap.pop(old, None)
    def findData(self, data, role=256):
        self._checkRole(role)
        for i in xrange(self.count()):
            if self.itemData(i) == data:
                return i
        return -1
    def removeItem(self, index):
        old = self._call('itemData', int(index))
        self._call('removeItem', int(index))
        self._dataMap.pop(old, None)
    def clear(self):
        old, self._dataMap = self._dataMap, {}
        self._call('clear')

class QAbstractSpinBox(QWidget):
    def _initSpin(self, kind, parent):
        QWidget.__init__(self, parent, kind)
        _controlSignals(self, 'valueChanged textChanged editingFinished')
        _overloadSignals(self, 'valueChanged:textChanged')

class QSpinBox(QAbstractSpinBox):
    def __init__(self, parent=None):
        self._initSpin('QSpinBox', parent)

class QDoubleSpinBox(QAbstractSpinBox):
    def __init__(self, parent=None):
        self._initSpin('QDoubleSpinBox', parent)

class QSlider(QWidget):
    NoTicks, TicksAbove, TicksBelow, TicksBothSides = range(4)
    TicksLeft, TicksRight = TicksAbove, TicksBelow
    def __init__(self, orientation=2, parent=None):
        if isinstance(orientation, QWidget) or orientation is None:
            if parent is not None:
                raise TypeError("Parent specified twice")
            parent, orientation = orientation, 2
        QWidget.__init__(self, parent, 'QSlider')
        _controlSignals(self, 'valueChanged sliderMoved sliderPressed sliderReleased rangeChanged actionTriggered')
        self.setOrientation(orientation)

for _controlClass in (QLineEdit, QLabel, QPushButton, QCheckBox, QRadioButton, QGroupBox,
                      QComboBox, QSpinBox, QDoubleSpinBox, QSlider, QPlainTextEdit,
                      QAbstractButton, QAbstractSpinBox):
    setattr(PySide.QtGui, _controlClass.__name__, _controlClass)
for _controlClass in (QLineEdit, QLabel, QAbstractButton):
    _controlMethods(_controlClass, 'text setText')
for _controlClass in (QLabel, QLineEdit, QAbstractSpinBox, QGroupBox):
    _controlMethods(_controlClass, 'alignment setAlignment')
for _controlClass in (QLineEdit, QPlainTextEdit):
    _controlMethods(_controlClass, 'clear selectAll undo redo cut copy paste placeholderText setPlaceholderText')
for _controlClass in (QLineEdit, QPlainTextEdit, QAbstractSpinBox):
    _controlMethods(_controlClass, 'isReadOnly setReadOnly')
for _controlClass in (QGroupBox, QAbstractButton):
    _controlMethods(_controlClass, 'isChecked setChecked isCheckable setCheckable')
for _controlClass in (QSpinBox, QDoubleSpinBox, QSlider):
    _controlMethods(_controlClass, 'value minimum maximum singleStep')
    _controlMethods(_controlClass, 'setValue setMinimum setMaximum setRange setSingleStep',
                    float if _controlClass is QDoubleSpinBox else int)
_controlMethods(QLineEdit, 'echoMode setEchoMode maxLength setMaxLength insert cursorPosition setCursorPosition '
                'setSelection selectionStart selectedText hasSelectedText deselect displayText')
_controlMethods(QPlainTextEdit, 'toPlainText setPlainText insertPlainText appendPlainText blockCount')
_controlMethods(QLabel, 'wordWrap setWordWrap textFormat setTextFormat clear')
_controlMethods(QAbstractButton, 'click toggle autoExclusive setAutoExclusive')
_controlMethods(QPushButton, 'isDefault setDefault autoDefault setAutoDefault')
_controlMethods(QCheckBox, 'isTristate checkState setCheckState')
_controlMethods(QGroupBox, 'title setTitle isFlat setFlat')
_controlMethods(QComboBox, 'count currentIndex currentText setCurrentIndex setCurrentText setEditText '
                'clearEditText isEditable setEditable itemText setItemText findText')
_controlMethods(QAbstractSpinBox, 'text prefix setPrefix suffix setSuffix cleanText selectAll stepUp stepDown '
                'setWrapping wrapping specialValueText setSpecialValueText')
_controlMethods(QDoubleSpinBox, 'decimals setDecimals')
_controlMethods(QSlider, 'pageStep setPageStep sliderPosition setSliderPosition orientation setOrientation '
                'tickInterval setTickInterval tickPosition setTickPosition hasTracking setTracking')

# PySide 1 QTextEdit, QToolButton, QProgressBar and QProgressDialog.
for _name, _value in (('ToolButtonIconOnly', 0), ('ToolButtonTextOnly', 1), ('ToolButtonTextBesideIcon', 2),
                      ('ToolButtonTextUnderIcon', 3), ('ToolButtonFollowStyle', 4),
                      ('NoArrow', 0), ('UpArrow', 1), ('DownArrow', 2), ('LeftArrow', 3), ('RightArrow', 4),
                      ('NonModal', 0), ('WindowModal', 1), ('ApplicationModal', 2),
                      ('AscendingOrder', 0), ('DescendingOrder', 1),
                      ('MatchExactly', 0), ('MatchContains', 1), ('MatchStartsWith', 2), ('MatchEndsWith', 3),
                      ('MatchRegExp', 4), ('MatchWildcard', 5), ('MatchFixedString', 8),
                      ('MatchCaseSensitive', 16), ('MatchWrap', 32), ('MatchRecursive', 64),
                      ('NoItemFlags', 0), ('ItemIsSelectable', 1), ('ItemIsEditable', 2), ('ItemIsDragEnabled', 4),
                      ('ItemIsDropEnabled', 8), ('ItemIsUserCheckable', 16), ('ItemIsEnabled', 32), ('ItemIsTristate', 64),
                      ('DisplayRole', 0), ('DecorationRole', 1), ('EditRole', 2), ('ToolTipRole', 3),
                      ('StatusTipRole', 4), ('WhatsThisRole', 5), ('TextAlignmentRole', 7), ('CheckStateRole', 10)):
    if not hasattr(PySide.QtCore.Qt, _name):
        setattr(PySide.QtCore.Qt, _name, _value)

QWidget.setWindowModality = lambda self, modality: self._call('setWindowModality', int(modality))
QWidget.windowModality = lambda self: self._call('windowModality')

class QTextEdit(QWidget):
    NoWrap, WidgetWidth = 0, 1
    def __init__(self, text=None, parent=None):
        _textControl(self, 'QTextEdit', text, parent)
        _controlSignals(self, 'textChanged selectionChanged cursorPositionChanged copyAvailable undoAvailable redoAvailable')

class QToolButton(QAbstractButton):
    DelayedPopup, MenuButtonPopup, InstantPopup = 0, 1, 2
    def __init__(self, parent=None):
        self._initButton('QToolButton', parent, None)
    def setMenu(self, menu):
        self._call('setMenu', menu._id if menu is not None else 0)
    def menu(self):
        return _widgets.get(self._call('menu'))
    def setDefaultAction(self, action):
        self._call('setDefaultAction', action._id)

class QProgressBar(QWidget):
    TopToBottom, BottomToTop = 0, 1
    def __init__(self, parent=None):
        QWidget.__init__(self, parent, 'QProgressBar')
        _controlSignals(self, 'valueChanged')

class QProgressDialog(QDialog):
    # (parent=None, f=0) or (labelText, cancelButtonText, minimum, maximum, parent=None, f=0)
    def __init__(self, *args, **kw):
        args = list(args)
        setup = None
        if args and isinstance(args[0], basestring):
            if len(args) < 4:
                raise TypeError('Expected labelText, cancelButtonText, minimum and maximum')
            setup, args = args[:4], args[4:]
        parent = kw.pop('parent', args[0] if args else None)
        if parent is not None and not isinstance(parent, QWidget):
            raise TypeError('Expected a parent widget')
        QWidget.__init__(self, parent, 'QProgressDialog')
        self.accepted, self.rejected = self._signal('accepted'), self._signal('rejected')
        self.finished = self._signal('finished')
        _controlSignals(self, 'canceled')
        if setup:
            self.setLabelText(setup[0])
            self.setCancelButtonText(setup[1])
            self.setRange(setup[2], setup[3])
    def setCancelButtonText(self, text):
        if text is None:
            self._call('removeCancelButton')
        else:
            self._call('setCancelButtonText', text)

_controlMethods(QTextEdit, 'toPlainText setPlainText toHtml setHtml setText append insertPlainText insertHtml '
                'acceptRichText setAcceptRichText lineWrapMode setLineWrapMode clear selectAll undo redo cut copy '
                'paste placeholderText setPlaceholderText isReadOnly setReadOnly')
_controlMethods(QToolButton, 'autoRaise setAutoRaise toolButtonStyle setToolButtonStyle popupMode setPopupMode '
                'arrowType setArrowType showMenu')
for _controlClass in (QProgressBar, QProgressDialog):
    _controlMethods(_controlClass, 'value minimum maximum reset')
    _controlMethods(_controlClass, 'setValue setMinimum setMaximum setRange', int)
_controlMethods(QProgressBar, 'text format setFormat resetFormat isTextVisible setTextVisible orientation '
                'setOrientation invertedAppearance setInvertedAppearance alignment setAlignment')
_controlMethods(QProgressDialog, 'wasCanceled labelText setLabelText minimumDuration setMinimumDuration '
                'autoClose setAutoClose autoReset setAutoReset cancel')

for _controlClass in (QTextEdit, QToolButton, QProgressBar, QProgressDialog):
    setattr(PySide.QtGui, _controlClass.__name__, _controlClass)

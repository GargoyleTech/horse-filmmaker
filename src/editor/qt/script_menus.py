# Borrow host objects by bridge ID. Never construct a second native owner.
def _wrapObject(handle, cls):
    if not handle: return None
    obj = _widgets.get(handle)
    if obj is not None: return obj
    obj = cls.__new__(cls)
    obj._id, obj._signals, obj._blocked = handle, {}, False
    _widgets[handle] = obj
    if isinstance(obj, QAction): obj._initAction()
    if isinstance(obj, QMenu): obj._initMenu()
    return obj

def _wrapInstance(handle, cls):
    obj = _widgets.get(handle)
    if obj is None or not isinstance(obj, cls):
        raise TypeError('Expected a live bridge handle of the requested type')
    return obj

PySide.shiboken = shiboken
sys.modules['PySide.shiboken'] = shiboken
shiboken.wrapInstance = _wrapInstance
QObject.isWidgetType = lambda self: isinstance(self, QWidget)

class QMainWindow(QWidget):
    def __init__(self, parent=None):
        QWidget.__init__(self, parent, 'QMainWindow')

class QAction(QObject):
    def __init__(self, text=None, parent=None):
        if isinstance(text, QObject):
            parent, text = text, None
        QObject.__init__(self, parent, 'QAction')
        self._initAction()
        if text is not None: self.setText(text)
    def _initAction(self):
        self._data = None
        _controlSignals(self, 'triggered toggled hovered changed')
    def menu(self): return _wrapObject(self._call('menu'), QMenu)
    def setData(self, data): self._data = data
    def data(self): return self._data
    def setDisabled(self, disabled): self.setEnabled(not disabled)

_controlMethods(QAction,'text setText toolTip setToolTip statusTip setStatusTip shortcut setShortcut trigger toggle hover')
_controlMethods(QAction,'isEnabled setEnabled isVisible setVisible isCheckable setCheckable isChecked setChecked isSeparator setSeparator',bool)

class _MenuSignal(_BoundSignal):
    def emit(self, action):
        _BoundSignal.emit(self, _wrapObject(action, QAction) if isinstance(action, (int,long)) else action)
    __call__ = emit

class QMenu(QWidget):
    def __init__(self, title=None, parent=None):
        if isinstance(title, QWidget): parent, title = title, None
        QWidget.__init__(self, parent, 'QMenu')
        self._initMenu()
        if title is not None: self.setTitle(title)
    def _initMenu(self):
        _controlSignals(self, 'aboutToShow aboutToHide')
        for name in ('triggered','hovered'):
            self._signals[name] = _MenuSignal(self, name)
            setattr(self, name, self._signals[name])
    def actions(self): return [_wrapObject(i, QAction) for i in self._call('actions')]
    def menuAction(self): return _wrapObject(self._call('menuAction'), QAction)
    def addAction(self, action, slot=None, shortcut=None):
        if not isinstance(action, QAction): action = QAction(action, self)
        if slot is not None: action.triggered.connect(slot)
        if shortcut is not None: action.setShortcut(shortcut)
        self._call('addAction', action._id)
        return action
    def insertAction(self, before, action):
        self._call('addAction', action._id, before._id if before else 0)
    def addMenu(self, menu):
        if isinstance(menu, QMenu):
            self._call('addMenu', menu._id)
            return menu.menuAction()
        child = QMenu(menu, self)
        self._call('addMenu', child._id)
        return child
    def addSeparator(self):
        action = QAction(self)
        action.setSeparator(True)
        return self.addAction(action)
    def removeAction(self, action): self._call('removeAction', action._id)
    def clear(self): self._call('clear')
    def _popup(self, pos, at, modal):
        # Accept a QPoint-like object, an (x, y) pair, or None for the cursor.
        x = y = 0
        if pos is not None:
            if isinstance(pos, (tuple, list)):
                x, y = pos
            else:
                x, y = pos.x, pos.y
                if callable(x): x, y = x(), y()
        if at is not None and not isinstance(at, QAction):
            raise TypeError('Expected a QAction for the initial action')
        return self._call('popup', int(x), int(y), pos is not None, at._id if at else 0, modal)
    def exec_(self, pos=None, at=None):
        return _wrapObject(self._popup(pos, at, True), QAction)
    def popup(self, pos=None, at=None):
        self._popup(pos, at, False)

_controlMethods(QMenu,'title setTitle isEmpty')
PySide.QtGui.QMenu = QMenu
PySide.QtGui.QAction = QAction
PySide.QtGui.QMainWindow = QMainWindow
sfmApp.GetMainWindow = lambda: _wrapObject(call('widget',0,'mainWindow'), QMainWindow)
sfmApp.GetScriptsMenu = lambda: _wrapObject(call('widget',0,'scriptsMenu'), QMenu)
sfmApp.RescanScriptMenus = lambda: call('widget',0,'rescanMenus')

class QListWidgetItem(_SingleColumnItem):
    def __init__(self, *args):
        self._initItem()
        parent = None
        for arg in args:
            if isinstance(arg, QListWidget):
                parent = arg
            elif isinstance(arg, basestring):
                self._local['text', 0] = arg
            elif isinstance(arg, (int, long)):
                self._type = int(arg)
        if parent is not None:
            parent.addItem(self)
    def listWidget(self): return self._live()

class QListWidget(QAbstractItemView):
    def __init__(self, parent=None):
        self._initView('QListWidget', parent)
        _controlSignals(self, 'currentRowChanged currentTextChanged')
        _itemSignals(self, 'itemClicked:1 itemDoubleClicked:1 itemActivated:1 itemPressed:1 itemChanged:1 currentItemChanged:2')
    def insertItem(self, row, item):
        if isinstance(item, basestring):
            item = QListWidgetItem(item)
        self._register(item, QListWidgetItem)
        try:
            self._call('insertItem', int(row), item._token, *item._fields())
        except:
            self._unregister(item)
            raise
        item._local = {}
    def addItem(self, item): self.insertItem(self.count(), item)
    def insertItems(self, row, labels):
        for i, label in enumerate(list(labels)):
            self.insertItem(int(row) + i, label)
    def addItems(self, labels): self.insertItems(self.count(), labels)
    def item(self, row): return self._item(self._call('item', int(row)))
    def row(self, item):
        return self._call('row', item._token) if isinstance(item, QListWidgetItem) and item._view is self else -1
    def currentItem(self): return self._item(self._call('currentItem'))
    def setCurrentItem(self, item): self._call('setCurrentItem', self._token(item))
    def findItems(self, text, flags=16): return self._itemList(self._call('findItems', text, int(flags)))
    def takeItem(self, row): return self._taken(self._call('takeItem', int(row)))
    def sortItems(self, order=0): self._call('sortItems', int(order))
    def clear(self):
        self._forget(list(self._items))
        self._call('clear')
_controlMethods(QListWidget, 'count currentRow')
_controlMethods(QListWidget, 'setCurrentRow', int)

class QTableWidgetItem(_SingleColumnItem):
    _defaultFlags = 63
    def __init__(self, *args):
        self._initItem()
        for arg in args:
            if isinstance(arg, basestring):
                self._local['text', 0] = arg
            elif isinstance(arg, (int, long)):
                self._type = int(arg)
    def tableWidget(self): return self._live()
    def row(self):
        view = self._live()
        return view._call('row', self._token) if view is not None else -1
    def column(self):
        view = self._live()
        return view._call('column', self._token) if view is not None else -1

class QHeaderView(object):
    Interactive, Stretch, Fixed, ResizeToContents = range(4)
    Custom = Fixed
    def __init__(self, table, vertical):
        self._table, self._vertical = table, vertical
    def _header(self, method, value=0):
        return self._table._call('header', self._vertical, method, int(value))
    def setStretchLastSection(self, stretch): self._header('setStretchLastSection', bool(stretch))
    def stretchLastSection(self): return self._header('stretchLastSection')
    def setVisible(self, visible): self._header('setVisible', bool(visible))
    def isVisible(self): return self._header('isVisible')
    def hide(self): self.setVisible(False)
    def show(self): self.setVisible(True)
    def setDefaultSectionSize(self, size): self._header('setDefaultSectionSize', size)
    def setSectionResizeMode(self, *args):
        if len(args) != 1:
            raise TypeError('Only a resize mode for every section is supported')
        self._header('setSectionResizeMode', args[0])
    setResizeMode = setSectionResizeMode

class QTableWidget(QAbstractItemView):
    def __init__(self, *args):
        rows = columns = 0
        parent = None
        if len(args) >= 2 and isinstance(args[0], (int, long)):
            rows, columns, args = args[0], args[1], args[2:]
        if args:
            parent = args[0]
        self._initView('QTableWidget', parent)
        _itemSignals(self, 'itemClicked:1 itemDoubleClicked:1 itemActivated:1 itemPressed:1 itemChanged:1 currentItemChanged:2')
        _controlSignals(self, 'cellClicked cellDoubleClicked cellActivated cellPressed cellChanged currentCellChanged')
        if rows:
            self.setRowCount(rows)
        if columns:
            self.setColumnCount(columns)
    def setRowCount(self, rows): self._forget(self._call('setRowCount', int(rows)))
    def setColumnCount(self, columns): self._forget(self._call('setColumnCount', int(columns)))
    def removeRow(self, row): self._forget(self._call('removeRow', int(row)))
    def removeColumn(self, column): self._forget(self._call('removeColumn', int(column)))
    def clear(self): self._forget(self._call('clear'))
    def clearContents(self): self._forget(self._call('clearContents'))
    def setItem(self, row, column, item):
        self._register(item, QTableWidgetItem)
        try:
            replaced = self._call('setItem', int(row), int(column), item._token, *item._fields())
        except:
            self._unregister(item)
            raise
        item._local = {}
        self._forget([replaced])
    def item(self, row, column): return self._item(self._call('item', int(row), int(column)))
    def takeItem(self, row, column): return self._taken(self._call('takeItem', int(row), int(column)))
    def row(self, item):
        return self._call('row', item._token) if isinstance(item, QTableWidgetItem) and item._view is self else -1
    def column(self, item):
        return self._call('column', item._token) if isinstance(item, QTableWidgetItem) and item._view is self else -1
    def setHorizontalHeaderLabels(self, labels): self._call('setHorizontalHeaderLabels', *list(labels))
    def setVerticalHeaderLabels(self, labels): self._call('setVerticalHeaderLabels', *list(labels))
    def horizontalHeader(self): return QHeaderView(self, 0)
    def verticalHeader(self): return QHeaderView(self, 1)
    def currentItem(self): return self._item(self._call('currentItem'))
    def setCurrentItem(self, item): self._call('setCurrentItem', self._token(item))
    def setCurrentCell(self, row, column): self._call('setCurrentCell', int(row), int(column))
    def findItems(self, text, flags=16): return self._itemList(self._call('findItems', text, int(flags)))
    def sortItems(self, column, order=0): self._call('sortItems', int(column), int(order))
    def setColumnWidth(self, column, width): self._call('setColumnWidth', int(column), int(width))
    def columnWidth(self, column): return self._call('columnWidth', int(column))
    def setRowHeight(self, row, height): self._call('setRowHeight', int(row), int(height))
    def rowHeight(self, row): return self._call('rowHeight', int(row))
_controlMethods(QTableWidget, 'rowCount columnCount currentRow currentColumn resizeColumnsToContents '
                'resizeRowsToContents')
_controlMethods(QTableWidget, 'insertRow insertColumn', int)

for _controlClass in (QListWidget, QListWidgetItem, QTableWidget, QTableWidgetItem, QHeaderView):
    setattr(PySide.QtGui, _controlClass.__name__, _controlClass)

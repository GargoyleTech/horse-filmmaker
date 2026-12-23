# Container controls for the embedded PySide-compatible bridge.
# The host keeps the actual Qt widgets and returns their checked object IDs.
def _containerWidgetId(widget):
    if not isinstance(widget, QWidget) or _widgets.get(widget._id) is not widget:
        raise TypeError('Expected a live QWidget')
    return widget._id

class QTabWidget(QWidget):
    North, South, West, East = range(4)
    Rounded, Triangular = range(2)
    def __init__(self, parent=None):
        QWidget.__init__(self, parent, 'QTabWidget')
        _controlSignals(self, 'currentChanged tabCloseRequested tabBarClicked tabBarDoubleClicked')
    def addTab(self, widget, label):
        return self._call('addTab', _containerWidgetId(widget), label)
    def insertTab(self, index, widget, label):
        return self._call('insertTab', int(index), _containerWidgetId(widget), label)
    def removeTab(self, index): self._call('removeTab', int(index))
    def clear(self): self._call('clear')
    def count(self): return self._call('count')
    def widget(self, index): return _widgets.get(self._call('widget', int(index)))
    def indexOf(self, widget): return self._call('indexOf', _containerWidgetId(widget))
    def currentIndex(self): return self._call('currentIndex')
    def currentWidget(self): return _widgets.get(self._call('currentWidget'))
    def setCurrentIndex(self, index): self._call('setCurrentIndex', int(index))
    def setCurrentWidget(self, widget): self._call('setCurrentWidget', _containerWidgetId(widget))
    def tabText(self, index): return self._call('tabText', int(index))
    def setTabText(self, index, text): self._call('setTabText', int(index), text)
    def tabToolTip(self, index): return self._call('tabToolTip', int(index))
    def setTabToolTip(self, index, text): self._call('setTabToolTip', int(index), text)
    def isTabEnabled(self, index): return self._call('isTabEnabled', int(index))
    def setTabEnabled(self, index, enabled): self._call('setTabEnabled', int(index), bool(enabled))
    def tabPosition(self): return self._call('tabPosition')
    def setTabPosition(self, position): self._call('setTabPosition', int(position))
    def tabsClosable(self): return self._call('tabsClosable')
    def setTabsClosable(self, closable): self._call('setTabsClosable', bool(closable))
    def isMovable(self): return self._call('isMovable')
    def setMovable(self, movable): self._call('setMovable', bool(movable))
    def documentMode(self): return self._call('documentMode')
    def setDocumentMode(self, enabled): self._call('setDocumentMode', bool(enabled))

class QStackedWidget(QWidget):
    def __init__(self, parent=None):
        QWidget.__init__(self, parent, 'QStackedWidget')
        _controlSignals(self, 'currentChanged widgetRemoved')
    def addWidget(self, widget): return self._call('addWidget', _containerWidgetId(widget))
    def insertWidget(self, index, widget):
        return self._call('insertWidget', int(index), _containerWidgetId(widget))
    def removeWidget(self, widget): self._call('removeWidget', _containerWidgetId(widget))
    def count(self): return self._call('count')
    def widget(self, index): return _widgets.get(self._call('widget', int(index)))
    def indexOf(self, widget): return self._call('indexOf', _containerWidgetId(widget))
    def currentIndex(self): return self._call('currentIndex')
    def currentWidget(self): return _widgets.get(self._call('currentWidget'))
    def setCurrentIndex(self, index): self._call('setCurrentIndex', int(index))
    def setCurrentWidget(self, widget): self._call('setCurrentWidget', _containerWidgetId(widget))

class QSplitter(QWidget):
    def __init__(self, orientation=1, parent=None):
        if isinstance(orientation, QWidget) or orientation is None:
            if parent is not None:
                raise TypeError('Parent specified twice')
            parent, orientation = orientation, 1
        QWidget.__init__(self, parent, 'QSplitter')
        _controlSignals(self, 'splitterMoved')
        self.setOrientation(orientation)
    def addWidget(self, widget): self._call('addWidget', _containerWidgetId(widget))
    def insertWidget(self, index, widget): self._call('insertWidget', int(index), _containerWidgetId(widget))
    def count(self): return self._call('count')
    def widget(self, index): return _widgets.get(self._call('widget', int(index)))
    def indexOf(self, widget): return self._call('indexOf', _containerWidgetId(widget))
    def sizes(self): return self._call('sizes')
    def setSizes(self, sizes):
        if isinstance(sizes, basestring):
            raise TypeError('Expected a sequence of sizes')
        self._call('setSizes', *(int(size) for size in sizes))
    def orientation(self): return self._call('orientation')
    def setOrientation(self, orientation): self._call('setOrientation', int(orientation))
    def setStretchFactor(self, index, stretch): self._call('setStretchFactor', int(index), int(stretch))
    def setCollapsible(self, index, collapsible): self._call('setCollapsible', int(index), bool(collapsible))
    def isCollapsible(self, index): return self._call('isCollapsible', int(index))
    def setChildrenCollapsible(self, collapsible): self._call('setChildrenCollapsible', bool(collapsible))
    def childrenCollapsible(self): return self._call('childrenCollapsible')
    def setHandleWidth(self, width): self._call('setHandleWidth', int(width))
    def handleWidth(self): return self._call('handleWidth')

class QScrollArea(QWidget):
    def __init__(self, parent=None):
        QWidget.__init__(self, parent, 'QScrollArea')
    def setWidget(self, widget): self._call('setWidget', _containerWidgetId(widget))
    def widget(self): return _widgets.get(self._call('widget'))
    def takeWidget(self): return _widgets.get(self._call('takeWidget'))
    def setWidgetResizable(self, enabled): self._call('setWidgetResizable', bool(enabled))
    def widgetResizable(self): return self._call('widgetResizable')
    def setAlignment(self, alignment): self._call('setAlignment', int(alignment))
    def alignment(self): return self._call('alignment')

PySide.QtGui.QTabWidget = QTabWidget
PySide.QtGui.QStackedWidget = QStackedWidget
PySide.QtGui.QSplitter = QSplitter
PySide.QtGui.QScrollArea = QScrollArea

# PySide 1 item views. Items are Python objects; a view keeps each one under
# a numeric token stored in the native item. Fields of an attached item live
# in Qt, other roles (UserRole data) stay in Python. Items deleted by Qt
# (clear, removeRow, a replaced table cell) raise like PySide afterwards.
_itemTokens = [0]
_itemRoles = {0: 'text', 2: 'text', 3: 'toolTip', 4: 'statusTip', 5: 'whatsThis', 7: 'textAlignment'}

class _ViewItem(object):
    _defaultFlags = 53
    Type, UserType = 0, 1000
    def _initItem(self):
        _itemTokens[0] += 1
        self._token, self._type = _itemTokens[0], 0
        self._view, self._dead, self._local, self._data = None, False, {}, {}
    def _live(self):
        if self._dead:
            raise RuntimeError('Internal C++ object (%s) already deleted.' % type(self).__name__)
        return self._view
    def _get(self, field, col=0, default=None):
        view = self._live()
        if view is not None:
            return view._call('itemField', self._token, field, int(col))
        return self._local.get((field, int(col)), default)
    def _set(self, field, col, value):
        if field in ('text', 'toolTip', 'statusTip', 'whatsThis') and not isinstance(value, basestring):
            value = unicode(value) if value is not None else u''
        view = self._live()
        if view is not None:
            view._call('itemField', self._token, field, int(col), value)
        else:
            self._local[field, int(col)] = value
    def _fields(self):
        out = []
        for (field, col), value in sorted(self._local.items()):
            if field != 'expanded':
                out += [field, col, value]
        return out
    def _restore(self, snapshot):
        self._view = None
        self._local = dict(((field, col), value) for field, col, value in snapshot[1])
    def _role(self, col, role):
        role = int(role)
        if role in _itemRoles:
            return self._get(_itemRoles[role], col, 0 if role == 7 else u'')
        if role == 10:
            state = self._get('checkState', col, -1)
            return None if state < 0 else state
        return self._data.get((col, role))
    def _setRole(self, col, role, value):
        role = int(role)
        if role in _itemRoles:
            self._set(_itemRoles[role], col, int(value) if role == 7 else value)
        elif role == 10:
            self._set('checkState', col, int(value))
        else:
            self._data[col, role] = value
    def type(self): return self._type
    def flags(self): return self._get('flags', 0, self._defaultFlags)
    def setFlags(self, flags): self._set('flags', 0, int(flags))
    def isSelected(self): return bool(self._get('selected', 0, False))
    def setSelected(self, selected):
        if self._live() is not None:
            self._set('selected', 0, int(bool(selected)))
    def isHidden(self): return bool(self._get('hidden', 0, False))
    def setHidden(self, hidden): self._set('hidden', 0, int(bool(hidden)))

class _SingleColumnItem(_ViewItem):
    def text(self): return self._get('text', 0, u'')
    def setText(self, text): self._set('text', 0, text)
    def toolTip(self): return self._get('toolTip', 0, u'')
    def setToolTip(self, text): self._set('toolTip', 0, text)
    def statusTip(self): return self._get('statusTip', 0, u'')
    def setStatusTip(self, text): self._set('statusTip', 0, text)
    def textAlignment(self): return self._get('textAlignment', 0, 0)
    def setTextAlignment(self, alignment): self._set('textAlignment', 0, int(alignment))
    def checkState(self): return max(0, self._get('checkState', 0, -1))
    def setCheckState(self, state): self._set('checkState', 0, int(state))
    def data(self, role): return self._role(0, role)
    def setData(self, role, value): self._setRole(0, role, value)

class _ItemSignal(_BoundSignal):
    def emit(self, *args):
        owner, count = self._owner, self._itemArgs
        args = tuple(owner._item(a) if i < count and isinstance(a, (int, long)) else a
                     for i, a in enumerate(args))
        _BoundSignal.emit(self, *args)
    __call__ = emit

def _itemSignals(control, names):
    for pair in names.split():
        name, count = pair.split(':')
        signal = control._signal(name)
        signal.__class__ = _ItemSignal
        signal._itemArgs = int(count)
        setattr(control, name, signal)

class QAbstractItemView(QWidget):
    NoSelection, SingleSelection, MultiSelection, ExtendedSelection, ContiguousSelection = range(5)
    SelectItems, SelectRows, SelectColumns = range(3)
    NoEditTriggers, CurrentChanged, DoubleClicked, SelectedClicked = 0, 1, 2, 4
    EditKeyPressed, AnyKeyPressed, AllEditTriggers = 8, 16, 31
    EnsureVisible, PositionAtTop, PositionAtBottom, PositionAtCenter = range(4)
    def _initView(self, kind, parent):
        QWidget.__init__(self, parent, kind)
        self._items = {}
        _controlSignals(self, 'itemSelectionChanged')
    def _item(self, token):
        return self._items.get(token) if token else None
    def _token(self, item):
        if item is None:
            return 0
        if not isinstance(item, _ViewItem) or item._live() is not self:
            raise ValueError('The item does not belong to this view')
        return item._token
    def _register(self, item, kind):
        if not isinstance(item, kind):
            raise TypeError('Expected a %s' % kind.__name__)
        if item._live() is not None or getattr(item, '_parentItem', None) is not None:
            raise RuntimeError('The item already belongs to a view or parent item')
        self._items[item._token] = item
        item._view = self
    def _unregister(self, item):
        self._items.pop(item._token, None)
        item._view = None
    def _forget(self, tokens):
        for token in tokens or ():
            item = self._items.pop(token, None)
            if item is not None:
                item._view, item._dead = None, True
    def _taken(self, snapshot):
        if not snapshot:
            return None
        item = self._items.pop(snapshot[0], None)
        if item is None:
            return None
        item._restore(snapshot)
        for child in snapshot[2]:
            kid = self._taken(child)
            if kid is not None:
                kid._parentItem = item
                item._kids.append(kid)
        return item
    def _itemList(self, tokens):
        return [item for item in (self._item(t) for t in tokens) if item is not None]
    def selectedItems(self): return self._itemList(self._call('selectedItems'))
    def scrollToItem(self, item, hint=0): self._call('scrollToItem', self._token(item))
    def setSelectionMode(self, mode): self._call('setSelectionMode', int(mode))
    def setSelectionBehavior(self, behavior): self._call('setSelectionBehavior', int(behavior))
    def setEditTriggers(self, triggers): self._call('setEditTriggers', int(triggers))
    def setAlternatingRowColors(self, enabled): self._call('setAlternatingRowColors', int(bool(enabled)))
    def setSortingEnabled(self, enabled): self._call('setSortingEnabled', int(bool(enabled)))
_controlMethods(QAbstractItemView, 'selectionMode selectionBehavior alternatingRowColors clearSelection selectAll '
                'isSortingEnabled')

for _controlClass in (QAbstractItemView,):
    setattr(PySide.QtGui, _controlClass.__name__, _controlClass)

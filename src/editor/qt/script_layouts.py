class QLayout(QObject):
    def __init__(self, parent, kind):
        if parent is not None and not isinstance(parent, QWidget):
            raise TypeError('layout parent must be a QWidget or None')
        QObject.__init__(self, parent, kind)

    def setContentsMargins(self, left, top, right, bottom):
        self._call('setContentsMargins', int(left), int(top), int(right), int(bottom))

    def setMargin(self, margin):
        self.setContentsMargins(margin, margin, margin, margin)

    def setSpacing(self, spacing):
        self._call('setSpacing', int(spacing))

    def spacing(self):
        return self._call('spacing')

    def count(self):
        return self._call('count')

    def itemAt(self, index):
        if index < 0 or index >= self.count():
            return None
        return _LayoutItem(self, index)

    def indexOf(self, widget):
        if not isinstance(widget, QWidget):
            return -1
        for index in range(self.count()):
            if self._call('itemWidget', index) == widget._id:
                return index
        return -1

    def addWidget(self, widget):
        if not isinstance(widget, QWidget):
            raise TypeError('expected QWidget')
        self._call('addWidget', widget._id)


class _LayoutItem(object):
    def __init__(self, layout, index):
        self._layout = layout
        self._index = index

    def widget(self):
        return _widgets.get(self._layout._call('itemWidget', self._index))

    def layout(self):
        return _widgets.get(self._layout._call('itemLayout', self._index))


class QBoxLayout(QLayout):
    LeftToRight, RightToLeft, TopToBottom, BottomToTop = range(4)
    Down, Up = TopToBottom, BottomToTop
    Direction = int
    _direction = LeftToRight

    def __init__(self, direction, parent=None):
        # The bridge builds the two forward directions. Reversed boxes
        # would need setDirection on the editor side.
        kind = {0: 'QHBoxLayout', 2: 'QVBoxLayout'}.get(direction)
        if not isinstance(direction, (int, long)) or kind is None:
            raise ValueError('Only LeftToRight and TopToBottom boxes are supported')
        QLayout.__init__(self, parent, kind)
        self._direction = int(direction)

    def direction(self):
        return self._direction

    def addWidget(self, widget, stretch=0, alignment=0):
        if not isinstance(widget, QWidget):
            raise TypeError('expected QWidget')
        self._call('addWidget', widget._id, int(stretch), int(alignment))

    def addLayout(self, layout, stretch=0):
        if not isinstance(layout, QLayout):
            raise TypeError('expected QLayout')
        self._call('addLayout', layout._id, int(stretch))

    def addStretch(self, stretch=0):
        self._call('addStretch', int(stretch))

    def addSpacing(self, size):
        self._call('addSpacing', int(size))

    def setStretch(self, index, stretch):
        self._call('setStretch', int(index), int(stretch))


class QHBoxLayout(QBoxLayout):
    def __init__(self, parent=None):
        QLayout.__init__(self, parent, 'QHBoxLayout')


class QVBoxLayout(QBoxLayout):
    _direction = QBoxLayout.TopToBottom

    def __init__(self, parent=None):
        QLayout.__init__(self, parent, 'QVBoxLayout')


class QGridLayout(QLayout):
    def __init__(self, parent=None):
        QLayout.__init__(self, parent, 'QGridLayout')

    @staticmethod
    def _cell(rest, kw):
        # Qt overloads: (row, column, alignment) and
        # (row, column, rowSpan, columnSpan, alignment).
        names = ('rowSpan', 'columnSpan', 'alignment')
        if len(rest) == 1 and 'rowSpan' not in kw and 'columnSpan' not in kw:
            names = ('alignment',)
        if len(rest) > len(names):
            raise TypeError('too many grid arguments')
        values = dict(zip(names, rest))
        for key in kw:
            if key in values or key not in ('rowSpan', 'columnSpan', 'alignment'):
                raise TypeError('unexpected grid argument: ' + key)
        values.update(kw)
        return (int(values.get('rowSpan', 1)), int(values.get('columnSpan', 1)),
                int(values.get('alignment', 0)))

    def addWidget(self, widget, row, column, *rest, **kw):
        if not isinstance(widget, QWidget):
            raise TypeError('expected QWidget')
        self._call('addWidget', widget._id, int(row), int(column), *self._cell(rest, kw))

    def addLayout(self, layout, row, column, *rest, **kw):
        if not isinstance(layout, QLayout):
            raise TypeError('expected QLayout')
        self._call('addLayout', layout._id, int(row), int(column), *self._cell(rest, kw))

    def setRowStretch(self, row, stretch):
        self._call('setRowStretch', int(row), int(stretch))

    def setColumnStretch(self, column, stretch):
        self._call('setColumnStretch', int(column), int(stretch))

    def setHorizontalSpacing(self, spacing):
        self._call('setHorizontalSpacing', int(spacing))

    def setVerticalSpacing(self, spacing):
        self._call('setVerticalSpacing', int(spacing))


class QFormLayout(QLayout):
    def __init__(self, parent=None):
        QLayout.__init__(self, parent, 'QFormLayout')

    def addRow(self, label, field=None):
        if field is None:
            if not isinstance(label, (QWidget, QLayout)):
                raise TypeError('expected QWidget or QLayout')
            self._call('addRow', 0, '', label._id)
            return
        if not isinstance(field, (QWidget, QLayout)):
            raise TypeError('expected QWidget or QLayout field')
        if isinstance(label, basestring):
            self._call('addRow', 1, label, field._id)
        elif isinstance(label, QWidget):
            self._call('addRow', 2, label._id, field._id)
        else:
            raise TypeError('expected text or QWidget label')


PySide.QtGui.QLayout = QLayout
PySide.QtGui.QBoxLayout = QBoxLayout
PySide.QtGui.QHBoxLayout = QHBoxLayout
PySide.QtGui.QVBoxLayout = QVBoxLayout
PySide.QtGui.QGridLayout = QGridLayout
PySide.QtGui.QFormLayout = QFormLayout

class QTreeWidgetItem(_ViewItem):
    _defaultFlags = 61
    def __init__(self, *args):
        self._initItem()
        self._kids, self._parentItem = [], None
        parent = None
        for arg in args:
            if parent is None and isinstance(arg, (QTreeWidget, QTreeWidgetItem, _InvisibleRoot)):
                parent = arg
            elif isinstance(arg, basestring):
                self._set('text', 0, arg)
            elif isinstance(arg, (list, tuple)):
                for col, text in enumerate(arg):
                    self._set('text', col, text)
            elif isinstance(arg, (int, long)):
                self._type = int(arg)
        if isinstance(parent, QTreeWidget):
            parent.addTopLevelItem(self)
        elif parent is not None:
            parent.addChild(self)
    def text(self, column): return self._get('text', column, u'')
    def setText(self, column, text): self._set('text', column, text)
    def toolTip(self, column): return self._get('toolTip', column, u'')
    def setToolTip(self, column, text): self._set('toolTip', column, text)
    def statusTip(self, column): return self._get('statusTip', column, u'')
    def setStatusTip(self, column, text): self._set('statusTip', column, text)
    def textAlignment(self, column): return self._get('textAlignment', column, 0)
    def setTextAlignment(self, column, alignment): self._set('textAlignment', column, int(alignment))
    def checkState(self, column): return max(0, self._get('checkState', column, -1))
    def setCheckState(self, column, state): self._set('checkState', column, int(state))
    def data(self, column, role): return self._role(column, role)
    def setData(self, column, role, value): self._setRole(column, role, value)
    def isExpanded(self): return bool(self._get('expanded', 0, False))
    def setExpanded(self, expanded): self._set('expanded', 0, int(bool(expanded)))
    def columnCount(self):
        if self._live() is not None:
            return self._get('columnCount')
        return 1 + max([col for field, col in self._local if field == 'text'] or [0])
    def treeWidget(self): return self._live()
    def childCount(self):
        view = self._live()
        return view._call('childCount', self._token) if view is not None else len(self._kids)
    def child(self, index):
        view = self._live()
        if view is not None:
            return view._item(view._call('child', self._token, int(index)))
        return self._kids[index] if 0 <= index < len(self._kids) else None
    def parent(self):
        view = self._live()
        return view._item(view._call('parentItem', self._token)) if view is not None else self._parentItem
    def indexOfChild(self, item):
        view = self._live()
        if view is not None:
            if not isinstance(item, QTreeWidgetItem) or item._view is not view:
                return -1
            return view._call('indexOfChild', self._token, item._token)
        return self._kids.index(item) if item in self._kids else -1
    def insertChild(self, index, item):
        view = self._live()
        if view is not None:
            view._insertTree(self._token, int(index), item)
            return
        if not isinstance(item, QTreeWidgetItem):
            raise TypeError('Expected a QTreeWidgetItem')
        if item._live() is not None or item._parentItem is not None or item is self:
            raise RuntimeError('The item already belongs to a view or parent item')
        self._kids.insert(int(index), item)
        item._parentItem = self
    def addChild(self, item): self.insertChild(self.childCount(), item)
    def insertChildren(self, index, items):
        for i, item in enumerate(list(items)):
            self.insertChild(int(index) + i, item)
    def addChildren(self, items): self.insertChildren(self.childCount(), items)
    def takeChild(self, index):
        view = self._live()
        if view is not None:
            return view._taken(view._call('takeItem', self._token, int(index)))
        if not 0 <= index < len(self._kids):
            return None
        item = self._kids.pop(index)
        item._parentItem = None
        return item
    def takeChildren(self):
        return [self.takeChild(0) for i in xrange(self.childCount())]
    def removeChild(self, item):
        index = self.indexOfChild(item)
        if index >= 0:
            self.takeChild(index)

class _InvisibleRoot(object):
    # QTreeWidget.invisibleRootItem(): top-level items are its children.
    def __init__(self, tree): self._tree = tree
    def treeWidget(self): return self._tree
    def parent(self): return None
    def childCount(self): return self._tree.topLevelItemCount()
    def child(self, index): return self._tree.topLevelItem(index)
    def indexOfChild(self, item): return self._tree.indexOfTopLevelItem(item)
    def insertChild(self, index, item): self._tree.insertTopLevelItem(index, item)
    def addChild(self, item): self._tree.addTopLevelItem(item)
    def addChildren(self, items): self._tree.addTopLevelItems(items)
    def insertChildren(self, index, items): self._tree.insertTopLevelItems(index, items)
    def takeChild(self, index): return self._tree.takeTopLevelItem(index)
    def removeChild(self, item):
        index = self.indexOfChild(item)
        if index >= 0:
            self.takeChild(index)

class QTreeWidget(QAbstractItemView):
    def __init__(self, parent=None):
        self._initView('QTreeWidget', parent)
        _itemSignals(self, 'itemClicked:1 itemDoubleClicked:1 itemActivated:1 itemPressed:1 itemChanged:1 '
                     'itemExpanded:1 itemCollapsed:1 currentItemChanged:2')
    def _insertTree(self, parentToken, index, item):
        added = []
        def register(node):
            self._register(node, QTreeWidgetItem)
            added.append(node)
            for kid in node._kids:
                kid._parentItem = None
                register(kid)
        try:
            register(item)
            self._place(parentToken, index, item)
        except:
            for node in added:
                self._unregister(node)
            raise
    def _place(self, parentToken, index, item):
        kids, expanded = item._kids, item._local.get(('expanded', 0))
        self._call('insertItem', parentToken, index, item._token, *item._fields())
        item._kids, item._local = [], {}
        for i, kid in enumerate(kids):
            self._place(item._token, i, kid)
        if expanded:
            self._call('itemField', item._token, 'expanded', 0, 1)
    def setHeaderLabels(self, labels): self._call('setHeaderLabels', *list(labels))
    def setHeaderLabel(self, label): self.setHeaderLabels([label])
    def setColumnCount(self, count): self._call('setColumnCount', int(count))
    def setHeaderHidden(self, hidden): self._call('setHeaderHidden', int(bool(hidden)))
    def setRootIsDecorated(self, show): self._call('setRootIsDecorated', int(bool(show)))
    def invisibleRootItem(self): return _InvisibleRoot(self)
    def topLevelItem(self, index): return self._item(self._call('topLevelItem', int(index)))
    def indexOfTopLevelItem(self, item):
        if not isinstance(item, QTreeWidgetItem) or item._view is not self:
            return -1
        return self._call('indexOfTopLevelItem', item._token)
    def insertTopLevelItem(self, index, item): self._insertTree(0, int(index), item)
    def addTopLevelItem(self, item): self.insertTopLevelItem(self.topLevelItemCount(), item)
    def insertTopLevelItems(self, index, items):
        for i, item in enumerate(list(items)):
            self.insertTopLevelItem(int(index) + i, item)
    def addTopLevelItems(self, items): self.insertTopLevelItems(self.topLevelItemCount(), items)
    def takeTopLevelItem(self, index): return self._taken(self._call('takeItem', 0, int(index)))
    def currentItem(self): return self._item(self._call('currentItem'))
    def setCurrentItem(self, item, column=0): self._call('setCurrentItem', self._token(item), int(column))
    def findItems(self, text, flags=16, column=0):
        return self._itemList(self._call('findItems', text, int(flags), int(column)))
    def expandItem(self, item): self._call('expandItem', self._token(item))
    def collapseItem(self, item): self._call('collapseItem', self._token(item))
    def sortItems(self, column, order=0): self._call('sortItems', int(column), int(order))
    def setColumnWidth(self, column, width): self._call('setColumnWidth', int(column), int(width))
    def columnWidth(self, column): return self._call('columnWidth', int(column))
    def resizeColumnToContents(self, column): self._call('resizeColumnToContents', int(column))
    def clear(self):
        self._forget(list(self._items))
        self._call('clear')
_controlMethods(QTreeWidget, 'columnCount isHeaderHidden rootIsDecorated topLevelItemCount currentColumn '
                'expandAll collapseAll')

for _controlClass in (QTreeWidget, QTreeWidgetItem):
    setattr(PySide.QtGui, _controlClass.__name__, _controlClass)

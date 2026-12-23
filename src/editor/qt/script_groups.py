# A group may be moved more than once before the rig is committed. Resolve
# lookups against the latest siblings without changing the live session.
_childOrder = {}

def _setChildren(parent, children):
    anim = _groupOwner(parent)
    call('groupOrder', anim._check(), parent._check(),
         *[item._check() if item else '' for item in children])
    _childOrder[parent] = children

def _parentGroup(group):
    anim = _groupOwner(group)
    for node in _tree(anim.rootControlGroup):
        if group in _items(node, 'children'):
            return node

def _addChild(parent, child, before=None):
    if child in _sceneControls:
        return _sceneParent(child, parent, False)
    if child is None or parent == child:
        return
    anim = _groupOwner(parent)
    if anim != _groupOwner(child):
        raise ValueError('Both groups must belong to the same animation set')
    if parent in _tree(child):
        raise ValueError('A group cannot be a child of its descendant')
    previous = _parentGroup(child)
    if previous is None:
        raise ValueError('Cannot move the root control group')
    if previous != parent:
        _setChildren(previous, [g for g in previous.GetChildren() if g != child])
    children = [g for g in parent.GetChildren() if g != child]
    index = children.index(before) if before and before in children else len(children)
    children.insert(index, child)
    _setChildren(parent, children)
    # Handles are stored by group path. Refresh every moved descendant,
    # including handles added before their group was reparented.
    if parent != previous:
        moved = set(_tree(child))
        for owner, dag, control in _newHandles:
            group = _placed.get(control) if control else None
            if owner == anim and group in moved:
                call('handleGroup', dag._check(), _groupPath(group, anim.rootControlGroup))

def _orderChild(parent, child, top):
    siblings = parent.GetChildren()
    if child is None or child not in siblings:
        return
    index = 0 if top else len(siblings)-1
    if siblings[index] != child:
        siblings.remove(child)
        siblings.insert(index, child)
        _setChildren(parent, siblings)

def _hideControlGroup(rig, group):
    if group is not None:
        call('rigHideGroup', _groupOwner(group)._check(), group._check(), rig._check())
        _settings[group, 'visible'] = False

def _moveControlGroup(groupName, oldParent, newParent):
    if oldParent is None or newParent is None:
        return
    group = oldParent.FindChildByName(groupName, False)
    if group:
        newParent.AddChild(group)
        return
    # The stock biped script also sends the reverse-foot scalar here.
    control = oldParent.FindControlByName(groupName, False)
    if control:
        newParent.AddControl(control)

def _sortGroups(group, bAscending):
    children = group.GetChildren()
    ordered = sorted((g for g in children if g is not None),
                     key=lambda g: g.GetName().lower(), reverse=not bAscending)
    if ordered != children:
        _setChildren(group, ordered)

def _groupLineage(group):
    # Include the group itself. Resolve pending moves before checking
    # inherited flags, even when an ancestor changed earlier this script.
    seen = set()
    while group is not None:
        if group in seen:
            raise ValueError('Cyclic control group hierarchy')
        seen.add(group)
        yield group
        group = _parentGroup(group)

def _commonGroup(a, b):
    parents = set(_groupLineage(a))
    return next((g for g in _groupLineage(b) if g in parents), None)

def _groupContaining(group, control):
    # Retail finds any group that refers to the control. Script controls
    # belong to one animation set, so search this group's tree first.
    if control is None:
        return None
    roots = [list(_groupLineage(group))[-1]]
    if _activeSet and _activeSet.rootControlGroup not in roots:
        roots.append(_activeSet.rootControlGroup)
    for root in roots:
        for node in _tree(root):
            if control in _items(node, 'controls'):
                return node

def _groupFlag(group, key):
    return all(getattr(g, key, True) for g in _groupLineage(group))

Element.FindParent = _parentGroup
Element.IsAncestorOfGroup = lambda self, group: group != self and group in _tree(self)
Element.FindRootControlGroup = lambda self: list(_groupLineage(self))[-1]
Element.FindCommonAncestor = _commonGroup
Element.FindGroupContainingControl = _groupContaining
Element.GetAllChildren = lambda self, out: out.extend(g for g in _tree(self) if g != self)
Element.IsEmpty = lambda self: not (self.GetChildren() or self.GetControls())
Element.IsVisible = lambda self: _groupFlag(self, 'visible')
Element.IsSelectable = lambda self: _groupFlag(self, 'selectable')
Element.IsSnappable = lambda self: _groupFlag(self, 'snappable')
Element.SortChildrenByName = _sortGroups
Element.AddChild = _addChild
Element.MoveChildToBottom = lambda self, child: _orderChild(self, child, False)
Element.MoveChildToTop = lambda self, child: _orderChild(self, child, True)
Element.HideControlGroup = _hideControlGroup
sfmUtils.MoveControlGroup = _moveControlGroup

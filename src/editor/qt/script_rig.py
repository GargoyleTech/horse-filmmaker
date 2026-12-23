# New rig elements are native, but are not attached to the live shot until
# the script succeeds. Keep a view of the pending animation set for lookups.
def beginRigContext():
    global _rig, _newRigs, _newHandles, _newGroups, _placed, _settings
    _rig = None
    _childOrder.clear()
    del _rigSliders[:]
    _operatorData.clear()
    beginSceneContext()
    _newRigs, _newHandles, _newGroups, _placed, _settings = {}, [], {}, {}, {}

def _items(node, field):
    if field == 'children' and node in _childOrder:
        for item in _childOrder[node]:
            yield item
        return
    for item in getattr(node, field):
        yield item
    if field == 'children':
        for child in _newGroups.get(node, ()):
            yield child
    if field == 'controls':
        for anim, control in _rigSliders:
            if node in (anim, _placed.get(control)):
                yield control
        for anim, dag, control in _newHandles:
            if control and node in (anim, _placed.get(control)):
                yield control

def _requireAnim(anim):
    if not anim:
        raise ValueError('Select an animation set or call sfm.UsingAnimationSet first')
    return anim

def _beginRig(name, append=False):
    global _rig
    anim = _requireAnim(_activeSet)
    name = _scriptName(name)
    if _rig:
        raise RuntimeError('End the active rig before starting another')
    if name in _newRigs:
        if not append:
            return None
        raise ValueError('Append to this rig in a separate script submission')
    existing = _named(getattr(sfm.GetCurrentShot(), 'rigs', ()), name, True)
    if existing and not append:
        return None
    created = decode(call('rigBegin', anim._check(), name, existing._check() if existing else ''))
    _rig = existing or created
    _newRigs[name] = _rig
    return _rig

def _endRig():
    global _rig
    call('rigEnd')
    _rig = None

def _xyz(value):
    if isinstance(value, vs.Vector):
        return value.x, value.y, value.z
    if len(value) != 3:
        raise ValueError('Expected three coordinates')
    return tuple(map(float, value))

def _createHandle(name, pos=(0,0,0), rot=(0,0,0), group='', posControl=True, rotControl=True):
    prefix, label = _splitPath(name)
    anim = _requireAnim(_setNamed(prefix) if prefix else _activeSet)
    if anim.FindControl(label):
        raise ValueError('A control with this name already exists')
    parts = int(bool(posControl)) + 2*int(bool(rotControl))
    dag, control = map(decode, call('rigHandle', anim._check(), label, _scriptName(group), parts,
                                    *(_xyz(pos) + _xyz(rot))))
    _newHandles.append((anim, dag, control))
    if control and anim.rootControlGroup:
        folder = anim.rootControlGroup
        for part in group.replace('\\', '/').split('/'):
            if part:
                folder = folder.CreateControlGroup(part)
        _placed[control] = folder
    return dag

def _at(handleName, target, bPosControl=True, bRotControl=True):
    target = _dagFromTarget(target)
    return _createHandle(handleName, sfm.GetPosition(target), sfm.GetRotation(target),
                         posControl=bPosControl, rotControl=bRotControl)

def _relative(handleName, targetName, x, y, z, bPosControl=True, bRotControl=True):
    target = _dagFromTarget(targetName)
    position = [a+b for a,b in zip(sfm.GetPosition(target), (x,y,z))]
    return _createHandle(handleName, position, sfm.GetRotation(target),
                         posControl=bPosControl, rotControl=bRotControl)

def _constrained(handleName, target, bPosControl=True, bRotControl=True, bCreateControls=True):
    if target is None:
        return None
    target = _dagFromTarget(target)
    handle = _at(handleName, target, bPosControl, bRotControl)
    sfmUtils.CreatePointOrientConstraint(target, handle, bCreateControls)
    return handle

def _offset(handleName, target, offset, bPosControl=True, bRotControl=True, refSpaceDag=None, bCreateControls=True):
    target = _dagFromTarget(target)
    delta = _xyz(offset)
    if refSpaceDag is not None:
        delta = call('rigVector', _dagFromTarget(refSpaceDag)._check(), *delta)
    handle = _relative(handleName, target, delta[0], delta[1], delta[2], bPosControl, bRotControl)
    sfm.ParentConstraint(target, handle, mo=True, controls=bCreateControls)
    return handle

def _samples(parent=None, pos=True, rot=True, world=False):
    if parent is not None or world:
        raise ValueError('Use ParentMaintainWorld after sampling the constrained handles')
    call('rigSamples', bool(pos), bool(rot), *[dag._check() for dag in selectedDags])

def _parent(child, parent, nLogMode=1, bMaintainWorldPos=True):
    if child is None:
        return
    child = _dagFromTarget(child)
    parent = _dagFromTarget(parent) if parent is not None else None
    if child in _sceneControls or not any(child == h for a, h, c in _newHandles):
        if child not in _sceneControls and (nLogMode not in (0,3) or bool(bMaintainWorldPos) != (nLogMode == 3)):
            raise ValueError('Use maintain-world logs when reparenting animated DAGs')
        return _sceneParent(child, parent, bMaintainWorldPos)
    if nLogMode == 3:
        call('sampleParentDrivers', child._check())
    call('rigParent', child._check(), parent._check() if parent else '', bool(bMaintainWorldPos), int(nLogMode))

def _parentSelection(world=False, maintainWorldPos=True, logMode=0):
    if len(selectedDags) < (1 if world else 2):
        raise ValueError('Select the children, followed by the new parent')
    for child in (selectedDags if world else selectedDags[:-1]):
        _parent(child, None if world else selectedDags[-1], logMode, maintainWorldPos)

vs.REPARENT_LOGS_NONE, vs.REPARENT_LOGS_OVERWRITE = 0, 1
vs.REPARENT_LOGS_OFFSET_LOCAL, vs.REPARENT_LOGS_MAINTAIN_WORLD = 2, 3
sfm.BeginRig = _beginRig
sfm.EndRig = _endRig
sfm.GetCurrentRig = lambda: _rig
sfm.CreateRigHandle = _createHandle
sfm.GenerateSamples = _samples
sfm.Parent = _parentSelection
sfmUtils.Parent = _parent
sfmUtils.ParentMaintainWorld = lambda child, parent: _parent(child, parent, 3)
sfmUtils.CreateHandleAt = _at
sfmUtils.CreateHandleRelativeTo = _relative
sfmUtils.CreateConstrainedHandle = _constrained
sfmUtils.CreateOffsetHandle = _offset

def _absPosition(dag, out):
    out.x, out.y, out.z = sfm.GetPosition(dag)

def _groupOwner(group):
    if group in _sceneSets:
        return _sceneSets[group]
    if _activeSet and group in _tree(_activeSet.rootControlGroup):
        return _activeSet
    return _requireAnim(group.FindAnimationSet(True))

def _groupPath(group, root):
    todo = [(root, '')]
    seen = set()
    while todo:
        node, path = todo.pop()
        if node == group:
            return path
        if node and node not in seen:
            seen.add(node)
            for child in _items(node, 'children'):
                if child:
                    todo.append((child, path + '/' + child.GetName()))
    raise ValueError('Group outside the animation set')

def _createGroup(parent, name):
    name = _scriptName(name)
    if not name or '/' in name or '\\' in name:
        raise ValueError('Expected a single control group name')
    existing = parent.FindChildByName(name, False)
    if existing:
        return existing
    group = decode(call('rigGroup', _groupOwner(parent)._check(), parent._check(), name))
    _newGroups.setdefault(parent, []).append(group)
    if parent in _childOrder:
        _setChildren(parent, _childOrder[parent] + [group])
    return group

def _addControl(group, control):
    for anim, c in _rigSliders:
        if control == c:
            if _groupOwner(group) != anim:
                raise ValueError('Slider belongs to another animation set')
            call('sliderGroup', c._check(), group._check())
            _placed[c] = group
            return
    for anim, dag, c in _newHandles:
        if c and c == control:
            call('handleGroup', dag._check(), _groupPath(group, anim.rootControlGroup))
            _placed[c] = group
            return
    raise ValueError('Only new handle controls can be grouped in this script')

def _addDags(group, *dags):
    if group is None:
        return
    for dag in dags:
        if dag is not None:
            control = _findTransformControl(_dagFromTarget(dag))
            if control is not None:
                _addControl(group, control)

def _groupSetting(group, field, value, recursive=False):
    anim = _groupOwner(group)
    args = (value.r(), value.g(), value.b(), value.a()) if isinstance(value, vs.Color) else (bool(value),)
    for node in _tree(group, recursive):
        call('groupSettings', anim._check(), node._check(), field, *args)
        _settings[node, field] = value

def _setColor(group, color, controlColor=None):
    if group is None:
        return
    # The stock helper dims each child control independently of the
    # supplied group's alpha. Preserve explicit x64 control colors too.
    if controlColor is None:
        controlColor = vs.Color(max(0, color.r()-40), max(0, color.g()-40),
                                max(0, color.b()-40), 255)
    group.SetGroupColor(color, True)
    group.SetControlColor(controlColor, True)

def _setColorByName(groupName, rootGroup, color):
    _setColor(sfmUtils.FindChildControlGroup(rootGroup, groupName, True), color)

Element.GetAbsPosition = _absPosition
Element.CreateControlGroup = _createGroup
Element.AddControl = _addControl
Element.SetVisible = lambda self, value: _groupSetting(self, 'visible', value)
Element.SetSelectable = lambda self, value: _groupSetting(self, 'selectable', value)
Element.SetSnappable = lambda self, value: _groupSetting(self, 'snappable', value)
Element.SetGroupColor = lambda self, color, recursive=False: _groupSetting(self, 'groupColor', color, recursive)
Element.SetControlColor = lambda self, color, recursive=False: _groupSetting(self, 'controlColor', color, recursive)
sfmUtils.AddDagControlsToGroup = _addDags
sfmUtils.SetControlGroupColor = _setColor
sfmUtils.SetControlGroupColorByName = _setColorByName

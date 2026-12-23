# Embedded alongside script_api.py. The script context owns its own selection.
# A script can change its targets without changing the Animation Set Editor.
sfmUtils = module('sfmUtils')
selectedDags = []
_selectionStack = []
_selectionCursor = 0
_activeSet = None

def _scriptName(value):
    if isinstance(value, unicode):
        return value.encode('utf-8')
    if not isinstance(value, str):
        raise TypeError('Expected an animation set, control or group name')
    return value

def _named(elements, name, exact=False):
    key = _scriptName(name)
    if not exact:
        key = key.lower()
    for element in elements:
        if element is not None:
            candidate = element.GetName()
            if (candidate if exact else candidate.lower()) == key:
                return element

def _tree(node, nested=True, childrenFirst=False):
    # Match CDmeControlGroup order. Lookup visits each parent first, but
    # collecting controls visits child groups before their parent's controls.
    seen = set()
    def walk(group):
        if group is None or group in seen:
            return
        seen.add(group)
        if not childrenFirst:
            yield group
        if nested:
            for child in _items(group, 'children'):
                for item in walk(child):
                    yield item
        if childrenFirst:
            yield group
    return walk(node)

def _findGrouped(node, key, name, recursive, exact=False):
    for group in _tree(node, recursive):
        match = _named(_items(group, key), name, exact)
        if match is not None:
            return match

def _findAnimationSet(owner, name):
    if owner.GetTypeString() != 'DmeControlGroup':
        return _named(owner.animationSets, name)
    # ControlGroup.FindAnimationSet takes a search-ancestors flag instead.
    shot = sfm.GetCurrentShot()
    if shot:
        for anim in shot.animationSets:
            if anim and owner in _tree(anim.rootControlGroup, name):
                return anim

def _groupControls(group, recursive=True):
    for item in _tree(group, recursive, True):
        for control in _items(item, 'controls'):
            if control is not None:
                yield control

def _isTransform(control):
    return control is not None and control.GetTypeString() == 'DmeTransformControl'

def _controlDags(controls):
    seen = set()
    for control in controls:
        if _isTransform(control):
            dag = control.GetDag()
            if dag is not None and dag not in seen:
                seen.add(dag)
                yield dag

def _findTransformControl(owner, dag=None):
    if dag is None:
        dag = owner
        shot = sfm.GetCurrentShot()
        sets = shot.animationSets if shot else ()
    else:
        sets = (owner,)
    for anim in sets:
        if anim:
            for control in _items(anim, 'controls'):
                if _isTransform(control) and control.GetDag() == dag:
                    return control

def _findGroupForDag(anim, dag):
    control = anim.FindTransformControl(dag)
    if control:
        for group in _tree(anim.rootControlGroup):
            if control in _items(group, 'controls'):
                return group

Element.GetScene = lambda self: self.scene
Element.GetAnimationSets = lambda self: self.animationSets
Element.FindAnimationSet = _findAnimationSet
Element.GetControls = lambda self: list(_items(self, 'controls'))
Element.GetOperators = lambda self: self.operators
Element.GetPresetGroups = lambda self: self.presetGroups
Element.GetRootControlGroup = lambda self: self.rootControlGroup
def _findControl(self, name):
    # x64-created models also expose labels such as "bone 0 (bip_pelvis)".
    # Preserve exact control names and accept a unique skeleton-name alias.
    key = _scriptName(name).lower()
    fallback = None
    matches = 0
    for control in _items(self, 'controls'):
        if control is None:
            continue
        label = control.GetName().lower()
        if label == key:
            return control
        if _isTransform(control) and re.match(r'^bone [0-9]+ \(', label) and label.split('(',1)[1] == key + ')':
            fallback = control
            matches += 1
    return fallback if matches == 1 else None

Element.FindControl = _findControl
Element.FindTransformControl = _findTransformControl
Element.FindControlGroupForDag = _findGroupForDag
Element.FindControlGroup = lambda self, name: _findGrouped(self.rootControlGroup, 'children', name, True)
Element.FindControlByName = lambda self, name, recursive: _findGrouped(self, 'controls', name, recursive)
Element.FindChildByName = lambda self, name, recursive: _findGrouped(self, 'children', name, recursive)
Element.HasChildGroup = lambda self, name, recursive: self.FindChildByName(name, recursive) is not None
Element.GetControlsInGroup = lambda self, out, recursive: out.extend(_groupControls(self, recursive))
Element.CollectDagNodes = lambda self, out: out.extend(d for d in _controlDags(_items(self, 'controls')) if d not in out)
Element.GetChildCount = lambda self: len(self.GetChildren())
Element.GetChild = lambda self, index: self.GetChildren()[index]
Element.GetChildren = lambda self: list(_items(self, 'children'))
Element.FindChildByName_R = lambda self, name: _findGrouped(self, 'children', name, True, True)
Element.GetTransform = lambda self: self.GetDag().transform if _isTransform(self) else self.transform

# Track and group lookup is exact. FindNamedClip walks from the end of
# the track, case insensitively, so the last duplicate wins.
def _trackGroup(self, pTrackGroupName=None):
    return _named(self.trackGroups, 'default' if pTrackGroupName is None else pTrackGroupName, True)

def _track(self, pTrackName=None):
    return _named(self.tracks, 'default' if pTrackName is None else pTrackName, True)

def _channelsClip(animSet, shot):
    # The stock helper looks in the first matching group. Some sessions
    # saved by the x64 editor use a separate group per set. Keep searching
    # those groups if the first track only contains e.g. the camera.
    name = animSet.GetName()
    for group in shot.trackGroups:
        if group is None or group.GetName() != 'channelTrackGroup':
            continue
        track = group.FindTrack('animSetEditorChannels')
        if track is not None:
            clip = track.FindNamedClip(name)
            if clip is not None:
                return clip
    return None

Element.FindTrackGroup = _trackGroup
Element.FindTrack = _track
Element.FindNamedClip = lambda self, name: _named(reversed(self.children), name)
Element.GetFromElement = lambda self: self.fromElement
Element.GetToElement = lambda self: self.toElement
Element.GetFromArrayIndex = lambda self: self.fromIndex
Element.GetToArrayIndex = lambda self: self.toIndex
Element.GetLog = lambda self: self.log
sfmUtils.GetChannelsClipForAnimSet = _channelsClip

def beginSelection():
    global _activeSet, _selectionCursor
    _activeSet = None
    _selectionCursor = 0
    del _selectionStack[:]
    selectedDags[:] = clips('selection')
    obj = decode(call('activeObject'))
    if obj is None:
        return
    shot = sfm.GetCurrentShot()
    if shot is None:
        return
    for anim in shot.animationSets:
        if anim and any(getattr(anim, key, None) == obj for key in ('gameModel', 'light', 'camera', 'particleSystem', 'dag')):
            _activeSet = anim
            return

def _setNamed(name):
    shot = sfm.GetCurrentShot()
    return shot.FindAnimationSet(name) if shot else None

def _usingSet(name):
    global _activeSet
    anim = _setNamed(name)
    if anim is None:
        raise ValueError("Unable to find animation set '%s'" % name)
    _activeSet = anim

def _splitPath(path):
    prefix, sep, name = _scriptName(path).rpartition(':')
    if sep:
        return prefix.rstrip(': \t'), name.lstrip(' \t')
    return '', name

def _findDag(path):
    prefix, name = _splitPath(path)
    anim = _setNamed(prefix) if prefix else _activeSet
    if anim is not None:
        for owner, handle, control in _newHandles:
            if owner == anim and handle.GetName().lower() == name.lower():
                return handle
        control = anim.FindControl(name)
        return control.GetDag() if _isTransform(control) else None
    shot = sfm.GetCurrentShot()
    scene = shot.GetScene() if shot else None
    return scene.FindChildByName_R(name) if scene else None

def _targets(path):
    prefix, name = _splitPath(path)
    if not prefix:
        anim = _setNamed(name)
        if anim:
            return _controlDags(_groupControls(anim.rootControlGroup))
    anim = _setNamed(prefix) if prefix else _activeSet
    if not anim:
        return ()
    control = anim.FindControl(name)
    if _isTransform(control):
        return _controlDags((control,))
    return _controlDags(_groupControls(anim.FindControlGroup(name)))

def _addDag(dag, remove=False, toggle=False):
    # CSFMScriptContext uses CUtlVector::FastRemove before appending
    # the primary DAG at the tail. This affects multi-target constraints.
    if dag in selectedDags:
        index = selectedDags.index(dag)
        selectedDags[index] = selectedDags[-1]
        selectedDags.pop()
        if toggle:
            return
    if not remove:
        selectedDags.append(dag)

def _selectDag(dag):
    if not isinstance(dag, Element) or not dag._read('$isDag'):
        raise TypeError('SelectDag expects a DAG element')
    _addDag(dag)

def _select(*names, **options):
    remove = options.pop('r', False)
    toggle = options.pop('tgl', False)
    error = options.pop('error', True)
    if options:
        raise TypeError('Unknown Select argument: ' + next(iter(options)))
    if not names:
        raise TypeError('At least one node must be specified for selection')
    for path in names:
        found = False
        for dag in _targets(path):
            found = True
            _addDag(dag, remove, toggle)
        if not found and error:
            raise ValueError("Failed to select '%s'" % path)

def _selectAll(name=None):
    anim = _setNamed(name) if name else _activeSet
    if anim is None:
        raise ValueError('No matching animation set')
    for dag in _controlDags(_items(anim, 'controls')):
        _addDag(dag)

def _clearSelection():
    del selectedDags[:]

def _pushSelection():
    _selectionStack.append(selectedDags[:])
    _clearSelection()

def _popSelection():
    if not _selectionStack:
        raise RuntimeError('No saved DAG selection')
    selectedDags[:] = _selectionStack.pop()

def _firstSelectedDag():
    global _selectionCursor
    _selectionCursor = 0
    return _nextSelectedDag()

def _nextSelectedDag():
    global _selectionCursor
    if _selectionCursor >= len(selectedDags):
        _selectionCursor = 0
        return None
    _selectionCursor += 1
    return selectedDags[_selectionCursor - 1]

sfm.GetCurrentAnimationSet = lambda: _activeSet
sfm.UsingAnimationSet = _usingSet
sfm.FindDag = _findDag
sfm.Select = _select
sfm.SelectAll = _selectAll
sfm.SelectDag = _selectDag
sfm.ClearSelection = _clearSelection
sfm.PushSelection = _pushSelection
sfm.PopSelection = _popSelection
sfm.FirstSelectedDag = _firstSelectedDag
sfm.NextSelectedDag = _nextSelectedDag

def _dagFromTarget(target, bCheckResult=True):
    dag = sfm.FindDag(target) if isinstance(target, basestring) else target
    if bCheckResult and dag is None:
        raise ValueError('Expected a DAG node or a matching DAG name')
    return dag

def _firstMatchingDag(dagNameList, bRequired=False):
    for name in dagNameList:
        dag = sfm.FindDag(name)
        if dag is not None:
            return dag
    if bRequired:
        raise ValueError('Unable to find a DAG named ' + ', '.join(dagNameList))

def _selectList(dagList):
    for dag in dagList:
        if dag is not None:
            sfm.SelectDag(dag)

sfmUtils.GetDagFromNameOrObject = _dagFromTarget
sfmUtils.FindFirstDag = _firstMatchingDag
sfmUtils.FindChildControlGroup = lambda controlGroup, childName, bRecursive=False: controlGroup.FindChildByName(childName, bRecursive)
sfmUtils.SelectDagList = _selectList
sfmUtils.SelectChildren = lambda dagNode: _selectList(dagNode.children)


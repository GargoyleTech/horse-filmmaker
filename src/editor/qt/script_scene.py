# Changes to the scene and authored channels are published by the same
# undoable transaction as the new constraints and animation sets.
_sceneControls = {}
_sceneSets = {}
_sceneChannels = set()
_recording = False

def beginSceneContext():
    global _recording
    _recording = False
    _sceneControls.clear()
    _sceneSets.clear()
    _sceneChannels.clear()

def _createElement(kind, name, fileId):
    if fileId != call('session'):
        raise ReferenceError('Expected the current session')
    node, control = map(decode, call('sceneCreate', kind, _scriptName(name)))
    _sceneControls[node] = control
    return node

def _channel(id, name, target, key):
    ch = _pendingOperator(id, 'DmeChannel', name, toElement=target, toAttribute=key)
    _sceneChannels.add(ch)
    return ch

def _sceneAssign(obj, key, value):
    if obj in _sceneChannels and key in ('toElement', 'toAttribute'):
        if key == 'toAttribute':
            call('channelTarget', obj._check(), obj.toElement._check(), _scriptName(value))
        _operatorData[obj][key] = value
        return True
    if obj not in _sceneControls:
        return False
    if isinstance(value, vs.Color):
        call('sceneField', obj._check(), key, value.r(), value.g(), value.b(), value.a())
    else:
        call('sceneField', obj._check(), key, value)
    _settings[obj, key] = value
    return True

def _registerTransform(anim, dag, name):
    control = _sceneControls[dag]
    _newHandles.append((anim, dag, control))
    _placed[control] = anim.rootControlGroup
    _settings[control, 'name'] = name

def _createAnimationSet(name, target):
    name = _scriptName(name)
    ids = call('sceneSet', target._check(), name, '')
    root = _pendingOperator(ids[1], 'DmeControlGroup', 'rootGroup', children=[], controls=[])
    anim = _pendingOperator(ids[0], 'DmeAnimationSet', name, rootControlGroup=root, controls=[], operators=[])
    _sceneSets[root] = anim
    _registerTransform(anim, target, 'transform')
    if len(ids) > 2:
        _operatorData[anim]['light'] = target
        pack = _pendingOperator(ids[2], 'DmePackColorOperator', name+'_color')
        for i, component in enumerate(('red','green','blue')):
            label = 'color_' + component
            ch = _channel(ids[4+i*2], label, pack, component)
            control = _pendingOperator(ids[3+i*2], 'DmElement', label, channel=ch)
            anim.controls.append(control)
            root.controls.append(control)
    else:
        _operatorData[anim]['dag'] = target
    return anim

def _createDag(name, animSet=None, pos=None, rot=None):
    # CCreateDagCommand: world position, then (pitch, yaw, roll) degrees as a
    # RadianEuler, before the DAG joins the animation set.
    move = _xyz(pos) if pos is not None else (0., 0., 0.)
    turn = _xyz(rot) if rot is not None else (0., 0., 0.)
    node = _createElement('DmeDag', name, call('session'))
    if any(move):
        _motion(0, move[0], move[1], move[2], node)
    if any(turn):
        _motion(1, turn[0], turn[1], turn[2], node)
    if animSet:
        call('sceneSet', node._check(), '', animSet._check())
        _registerTransform(animSet, node, name)
    return node

def _controlChannel(name, type, value, animSet, shot):
    if type != vs.AT_FLOAT or shot != sfm.GetCurrentShot():
        raise ValueError('Expected a float control in the active shot')
    existing = animSet.FindControl(name)
    if existing:
        if (animSet, existing) not in _rigSliders:
            raise ValueError('Control already exists')
        return existing
    return _controlledValue(name, 'value', type, value, animSet, shot)[0]

def _addAttribute(element, key, type, value):
    if type != vs.AT_FLOAT:
        raise TypeError('Expected a float attribute')
    _setValue(element, key, float(value))

def _setPivot(control, offset):
    for dag, c in _sceneControls.iteritems():
        if control == c:
            return call('scenePivot', dag._check(), *_xyz(offset))
    raise ValueError('Expected a new transform control')

def _sceneParent(child, parent, keep):
    call('editMotion', child._check(), 2, parent._check() if parent else '', 0, False, False, bool(keep))

def _appendChild(items, child):
    if items.key != 'children' or child not in _sceneControls:
        raise ValueError('Expected a new child DAG')
    _sceneParent(child, items.owner, False)

def _motion(kind, x, y, z, *targets, **options):
    space = options.pop('space', 'world').lower()
    mode = {'world':0,'parent':1,'local':1,'object':2,'refobject':3}.get(space)
    ref = options.pop('refObject', None)
    reference = _dagFromTarget(ref)._check() if mode == 3 else ''
    relative = bool(options.pop('relative', False))
    offset = bool(options.pop('offsetMode', False))
    if mode is None or options:
        raise TypeError('Invalid transform space or option')
    for item in targets or selectedDags:
        dag = _dagFromTarget(item)
        if not _recording and dag not in _sceneControls and not any(dag == h for a, h, c in _newHandles):
            raise ValueError('Use Record mode to edit existing animation')
        call('editMotion', dag._check(), kind, reference, mode, relative, offset, True, float(x), float(y), float(z))

def _match(nodeName, targetDag):
    # Both operations address the same DAG without touching the selection stack.
    node = _dagFromTarget(nodeName)
    target = _dagFromTarget(targetDag)
    sfm.Move(0, 0, 0, node, space='RefObject', refObject=target)
    sfm.Rotate(0, 0, 0, node, space='RefObject', refObject=target)

Element.GetFileId = lambda self: self._session
Element.SetAbsPosition = lambda self, v: _motion(0, v.x, v.y, v.z, self)
Element.SetPivotOffset = _setPivot
Values.AddToTail = _appendChild
vs.CreateElement = _createElement
sfm.CreateDag = _createDag
sfm.CreateAnimationSet = _createAnimationSet
sfm.Move = lambda *args, **kw: _motion(0, *args, **kw)
sfm.Rotate = lambda *args, **kw: _motion(1, *args, **kw)
sfmUtils.Match = _match
sfmUtils.CreateControlAndChannel = _controlChannel
sfmUtils.AddAttributeToElement = _addAttribute

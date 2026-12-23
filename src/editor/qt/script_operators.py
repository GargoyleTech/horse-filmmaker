# Provisional operators live until the enclosing script succeeds. IDs are
# retained in the session so a connection can reference a new target.
_rigSliders = []
_operatorData = {}
vs.AT_FLOAT = 3

def _vectorSubtract(a, b, out):
    out.x, out.y, out.z = a.x-b.x, a.y-b.y, a.z-b.z

def _vectorScale(v, scale, out):
    out.x, out.y, out.z = v.x*scale, v.y*scale, v.z*scale

vs.mathlib.VectorSubtract = _vectorSubtract
vs.mathlib.VectorScale = _vectorScale

def _normalize(v):
    length = (v.x*v.x + v.y*v.y + v.z*v.z)**.5
    if length:
        _vectorScale(v, 1.0/length, v)
    return length

if not hasattr(vs.Vector, 'NormalizeInPlace'):
    vs.Vector.NormalizeInPlace = _normalize
if not hasattr(vs.Vector, '__neg__'):
    vs.Vector.__neg__ = lambda v: vs.Vector(-v.x,-v.y,-v.z)

def _operation(mode):
    global _recording
    mode = mode.lower()
    if mode not in ('off', 'pass', 'record', 'play'):
        raise ValueError('Expected Off, Pass, Record or Play')
    call('scriptMode', mode)
    _recording = mode == 'record'

def _setCurrentFrame(*args):
    if len(args) != 1 or not isinstance(args[0], (int, long)):
        raise TypeError('Expected one integer frame')
    if not -2147483648 <= args[0] <= 2147483647:
        raise OverflowError('Frame exceeds a signed 32-bit integer')
    return call('setScriptFrame', int(args[0]))

sfm.GetCurrentFrame = lambda: call('scriptFrame')
sfm.SetCurrentFrame = _setCurrentFrame

sfm.SetOperationMode = _operation
sfm.SetReferencePose = lambda: call('referencePose', *[item._check() for item in selectedDags])
sfm.SetDefault = lambda: call('defaultPose', *[item._check() for item in selectedDags])

def _pendingOperator(id, kind, name, **fields):
    obj = Element(id, kind)
    fields['name'] = _scriptName(name)
    _operatorData[obj] = fields
    return obj

def _controlledValue(controlName, attrName, type, value, animSet, shot):
    if type != vs.AT_FLOAT or shot != sfm.GetCurrentShot() or animSet.FindControl(controlName):
        raise ValueError('Expected a new float control in the active shot')
    name, field = _scriptName(controlName), _scriptName(attrName)
    controlId, valueId, channelId = call('rigOperator', 'slider', animSet._check(), name, field, float(value))
    control = _pendingOperator(controlId, 'DmElement', name, value=value, defaultValue=value)
    element = _pendingOperator(valueId, 'DmElement', name+'_value')
    _operatorData[element][field] = float(value)
    _operatorData[control]['channel'] = _channel(channelId, name+'_channel', element, field)
    _rigSliders.append((animSet, control))
    _placed[control] = animSet.rootControlGroup
    return control, element

def _expression(name, expression, animSet):
    id = call('rigOperator', 'expression', animSet._check(), _scriptName(name), _scriptName(expression))
    return _pendingOperator(id, 'DmeExpressionOperator', name, expr=expression, result=0.)

def _setValue(element, key, value):
    if element in _operatorData and element.GetTypeString() == 'DmeExpressionOperator':
        key = _scriptName(key)
        call('expressionInput', element._check(), key, float(value))
        _operatorData[element][key] = float(value)
    else:
        setattr(element, key, value)

def _rotationConstraint(name, axis, slaveDag, animSet):
    id = call('rigOperator', 'rotation', animSet._check(), _scriptName(name),
              _dagFromTarget(slaveDag)._check(), *_xyz(axis))
    return _pendingOperator(id, 'DmeRigRotationConstraintOperator', name, axies=[axis], rotations=[0.])

def _connection(name, srcElement, srcAttrName, animSet):
    id = call('rigOperator', 'connection', animSet._check(), _scriptName(name),
              srcElement._check(), _scriptName(srcAttrName))
    return _pendingOperator(id, 'DmeConnectionOperator', name)

def _output(connection, element, attribute, index=0):
    call('operatorOutput', connection._check(), element._check(), _scriptName(attribute), int(index))

Element.SetValue = _setValue
Element.AddOutput = _output
sfmUtils.CreateControlledValue = _controlledValue
sfmUtils.CreateExpression = _expression
sfmUtils.CreateRotationConstraint = _rotationConstraint
sfmUtils.CreateConnection = _connection

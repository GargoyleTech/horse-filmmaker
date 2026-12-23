# Embedded Python 2.7. This module is compiled into the Qt tool.
import sys, os, types, re, __main__
from _sfm_native import call
__main__.gLoadDataModel = False
import vs

def module(name):
    result = types.ModuleType(name)
    sys.modules[name] = result
    return result

sfm, sfmApp = module('sfm'), module('sfmApp')
sfmClipEditor, sfmConsole = module('sfmClipEditor'), module('sfmConsole')
PySide = module('PySide')
PySide.QtGui = module('PySide.QtGui')

# Native dialogs are defined in the embedded script_* fragments.
PySide.QtCore = module('PySide.QtCore')
class _Qt(object):
    PlainText, RichText, AutoText = 0, 1, 2
    UserRole = 256
    Horizontal, Vertical = 1, 2
    Unchecked, PartiallyChecked, Checked = 0, 1, 2
    AlignLeft, AlignRight, AlignHCenter, AlignJustify = 1, 2, 4, 8
    AlignTop, AlignBottom, AlignVCenter, AlignCenter = 32, 64, 128, 132
    AlignLeading, AlignTrailing = AlignLeft, AlignRight
    # GlobalColor values in the QColor constructor differ from SVG names.
    black, white, darkGray, gray, lightGray = '#000000', '#ffffff', '#808080', '#a0a0a4', '#c0c0c0'
    red, green, blue, cyan, magenta, yellow = '#ff0000', '#00ff00', '#0000ff', '#00ffff', '#ff00ff', '#ffff00'
    darkRed, darkGreen, darkBlue = '#800000', '#008000', '#000080'
    darkCyan, darkMagenta, darkYellow, transparent = '#008080', '#800080', '#808000', 'transparent'
PySide.QtCore.Qt = _Qt


class Stream(object):
    encoding = 'utf-8'
    def __init__(self, channel):
        self.channel = channel
    def write(self, text):
        if text:
            call(self.channel, text)
    def flush(self):
        pass
    def isatty(self):
        return False
    def writelines(self, lines):
        for line in lines:
            self.write(line)

sfmConsole.StdoutMsg = Stream('stdout').write
sfmConsole.StderrMsg = Stream('stderr').write
sfmConsole.SetEchoScriptOutput = lambda enabled: call('echo', bool(enabled))
sfmConsole.ClearScriptOutput = lambda: call('clear')

class DmeFramerate_t(float):
    def GetFramesPerSecond(self):
        return float(self)
    def GetSecondsPerFrame(self):
        return 1.0 / self

vs.ROUND_NEAREST, vs.ROUND_DOWN, vs.ROUND_UP, vs.ROUND_ZERO = range(4)
vs.DmeFramerate_t = DmeFramerate_t
vs.DmeTime_t.CurrentFrame = lambda self, rate, style=1: call(
    'frameAt', self.GetTenthsOfMS(), float(rate), int(style))
vs.DmeTime_t.GetValue = lambda self: self

class Values(object):
    def __init__(self, owner, key, count):
        self.owner, self.key, self.count = owner, key, count
    def __len__(self):
        return self.count
    def __getitem__(self, i):
        if isinstance(i, slice):
            return [self[j] for j in xrange(*i.indices(self.count))]
        if i < 0:
            i += self.count
        if i < 0 or i >= self.count:
            raise IndexError(i)
        return self.owner._read(self.key, i)
    def Count(self):
        return len(self)

def decode(data, owner=None, key=None):
    if not data:
        return None
    tag, value = data[:2]
    if tag == 0:
        return None
    if tag == 'element':
        return Element(value, data[2])
    if tag == 'array':
        return Values(owner, key, value)
    if tag == 2:
        return int(value)
    if tag == 3:
        return float(value)
    if tag == 4:
        return value == 'true'
    if tag == 5:
        return value
    if tag == 7:
        return vs.DmeTime_t(int(value))
    if tag == 8:
        return vs.Color(*map(int, value.split()))
    floats = map(float, value.split())
    return vs.Vector(*floats) if tag == 10 else tuple(floats)

class Element(object):
    # Retain only an ID and session serial across user submissions.
    __slots__ = ('_id', '_type', '_session')
    def __init__(self, id, type):
        object.__setattr__(self, '_id', id)
        object.__setattr__(self, '_type', type)
        object.__setattr__(self, '_session', call('session'))
    def _check(self):
        if self._session != call('session'):
            raise ReferenceError('This element belongs to a previous session')
        return self._id
    def _read(self, key, index=-1):
        result = call('read', self._check(), key, index)
        if result is None:
            raise AttributeError('%s.%s' % (self._type, key))
        return decode(result, self, key)
    def __getattr__(self, key):
        if self in _operatorData and key in _operatorData[self]:
            return _operatorData[self][key]
        if (self, key) in _settings:
            return _settings[self, key]
        return self._read(key)
    def __setattr__(self, key, value):
        if _sceneAssign(self, key, value):
            return
        if isinstance(value, vs.Color):
            value = '%d %d %d %d' % (value.r(), value.g(), value.b(), value.a())
        elif isinstance(value, vs.DmeTime_t):
            value = '%.4f' % (value.GetTenthsOfMS() / 10000.)
        elif isinstance(value, vs.Vector):
            value = (value.x, value.y, value.z)
        if isinstance(value, (tuple, list)):
            value = ' '.join(map(str, value))
        if isinstance(value, (float, int, long)):
            value = repr(value)
        if not isinstance(value, basestring):
            raise TypeError('Expected a scalar field value')
        call('write', self._check(), key, value)
    def __repr__(self):
        return '<%s %s>' % (self._type, self._id)
    def __eq__(self, other):
        return isinstance(other, Element) and (self._id, self._session) == (other._id, other._session)
    def __ne__(self, other):
        return not self == other
    def __hash__(self):
        return hash((self._session, self._id))
    def GetName(self):
        return self.name
    def SetName(self, name):
        self.name = name
    def GetTypeString(self):
        return self._type
    def GetStartTime(self):
        return self.timeFrame.start
    def GetDuration(self):
        return self.timeFrame.duration
    def GetEndTime(self):
        return vs.DmeTime_t(self.GetStartTime().GetTenthsOfMS() + self.GetDuration().GetTenthsOfMS())
    def GetTimeFrame(self):
        return self.timeFrame
    def GetFilmTrack(self):
        return self._read('$filmTrack')
    def RemoveClip(self, clip):
        return call('remove', self._check(), clip._check())
    # CDmElement.GetValue returns None for a missing attribute.
    def GetValue(self, name):
        if not isinstance(name, basestring) or not name or name.startswith('$'):
            return None
        if self in _operatorData and name in _operatorData[self]:
            return _operatorData[self][name]
        if (self, name) in _settings:
            return _settings[self, name]
        result = call('read', self._check(), name, -1)
        return None if result is None else decode(result, self, name)
    def HasAttribute(self, name, type=0):
        if not isinstance(name, basestring) or not name or name.startswith('$'):
            return False
        if self in _operatorData and name in _operatorData[self] or (self, name) in _settings:
            return True
        found = call('read', self._check(), '$type:' + name, -1)
        return found is not None and (not type or decode(found) == int(type))
    def IsA(self, typeName):
        if not isinstance(typeName, basestring):
            return False
        result = call('read', self._check(), '$isA:' + typeName, -1)
        # Script-pending operators have no native element yet.
        return typeName == self._type if result is None else bool(decode(result))

# DmAttributeType_t values for HasAttribute and AddAttributeToElement.
for _index, _name in enumerate(('UNKNOWN','ELEMENT','INT','FLOAT','BOOL','STRING','VOID','TIME','COLOR',
                                'VECTOR2','VECTOR3','VECTOR4','QANGLE','QUATERNION','VMATRIX')):
    setattr(vs, 'AT_' + _name, _index)
    if _index:
        setattr(vs, 'AT_%s_ARRAY' % _name, _index + 14)
vs.AT_FIRST_VALUE_TYPE, vs.AT_FIRST_ARRAY_TYPE, vs.AT_TYPE_COUNT = 1, 15, 29

def clips(which):
    return [decode(row) for row in call(which)]

sfmApp.HasDocument = lambda: call('has')
sfmApp.GetDocumentRoot = lambda: decode(call('root'))
sfmApp.GetMovie = lambda: decode(call('movie'))
sfmApp.GetShots = lambda: clips('shots')
sfmApp.GetShotAtCurrentTime = lambda: next(iter(clips('current')), None)
sfm.GetCurrentShot = sfmApp.GetShotAtCurrentTime
sfmApp.GetParentTrack = lambda clip: clip._read('$parentTrack')
sfmApp.GetParentTrackGroup = lambda track: track._read('$parentGroup')
sfmApp.GetParentClip = lambda group: group._read('$parentClip')
sfmApp.GetTracksOfTrackGroup = lambda group: list(group.tracks)
sfmApp.GetTrackGroupsOfClip = lambda clip: list(clip.trackGroups)
sfmApp.GetClipsOfTrack = lambda track: list(track.children)
sfmApp.GetFramesPerSecond = lambda: call('fps')
sfmApp.GetHeadTimeInFrames = lambda: call('frame')
sfmApp.GetHeadTimeInSeconds = lambda: call('frame') / float(call('fps'))
sfmApp.SetHeadTimeInFrames = lambda frame: call('seek', int(frame))
sfmApp.SetHeadTimeInSeconds = lambda seconds: call('seek', int(round(seconds * call('fps'))))
sfmApp.GetTimelineMode = lambda: call('mode')
sfmApp.SetTimelineMode = lambda mode: call('setMode', int(mode))
def _timelineModeName(mode):
    names = ('Off','Preview','Motion Editor','Clip Editor','Graph Editor')
    return names[mode] if isinstance(mode, (int, long)) and 0 <= mode < len(names) else 'Unknown'

sfmApp.GetNameForTimelineMode = _timelineModeName

# The rest of script_methods_r17.cpp. Document and map requests run after
# this submission commits its edits (script_document_host.inl), so they
# return 1 when accepted rather than when the new document is ready.
def _text(value, keyword):
    if not isinstance(value, basestring):
        raise TypeError('%s must be a string' % keyword)
    return value

def _newDocument(filename='', name='', framerate=24.0, defaultContent=True, forceSilent=True):
    return call('newDocument', _text(filename, 'filename'), _text(name, 'name'),
                float(framerate), 1 if defaultContent else 0, 1 if forceSilent else 0)

def _openDocument(filename='', forceSilent=True):
    return call('openDocument', _text(filename, 'filename'), 1 if forceSilent else 0)

def _saveDocument(filename='', forceSilent=True):
    return call('saveDocument', _text(filename, 'filename'), 1 if forceSilent else 0)

def _closeDocument(forceSilent=True):
    call('closeDocument', 1 if forceSilent else 0)

def _loadMap(name='', forceSilent=True):
    return call('loadMap', _text(name, 'name'), 1 if forceSilent else 0)

def _gameCommand(command):
    call('gameCommand', _text(command, 'command'))

# Retail 0x15b330 parses an int handle and always returns None. x64: an
# Element.GetId() string returns that element of the open document.
def _elementForHandle(handle):
    if isinstance(handle, basestring):
        return decode(call('element', handle))
    int(handle)
    return None

sfmApp.Version = lambda: call('version')
sfmApp.NewDocument = _newDocument
sfmApp.OpenDocument = _openDocument
sfmApp.SaveDocument = _saveDocument
sfmApp.CloseDocument = _closeDocument
sfmApp.LoadMap = _loadMap
sfmApp.ExecuteGameCommand = _gameCommand
sfmApp.ProcessEvents = lambda: call('processEvents')
sfmApp.GetElementForHandle = _elementForHandle
sfmApp.GetScriptController = lambda: _wrapObject(call('widget', 0, 'scriptController'), QObject)
Element.GetId = lambda self: self._check()
Element.GetHandle = Element.GetId
# python_a69.cpp:86-112. sfm.Msg/ErrMsg are defined after the constraints.
sfm.console = _gameCommand
# Script menu bindings live in script_menus.py.
sfmClipEditor.GetSelectedShots = lambda: clips('selectedShots')
def _selectedClips(type=None):
    selected = clips('selected')
    if type is None or type == '':
        return selected
    if not isinstance(type, basestring):
        return []
    requested = type.lower()
    for name in ('DmeFilmClip', 'DmeSoundClip', 'DmeFXClip', 'DmeChannelsClip'):
        canonical = name.lower()
        if requested.startswith('c' + canonical) or requested.startswith(canonical):
            return [clip for clip in selected if clip.GetTypeString().lower() == canonical]
    return []

sfmClipEditor.GetSelectedClips = _selectedClips

# Selection API

Element.GetParent = lambda self: self._read('$dagParent')
Element.GetDag = lambda self: self._read('$dag')
Element.FindWeightControl = lambda self: self._read('$weightControl')
Element.FindWeightChannel = lambda self: self._read('$weightChannel')
Element.GetConstraint = lambda self: self._read('$constraint')
Element.GetWeight = lambda self: self.targetWeight

def _pose(target, space, index, refObject):
    dags = selectedDags if target is None else [_dagFromTarget(target)]
    mode = {'world':0,'parent':1,'local':1,'object':2,'refobject':3}.get(space.lower())
    if mode is None:
        raise ValueError('Expected World, Local, Parent, Object or RefObject space')
    reference = _dagFromTarget(refObject)._check() if mode == 3 else ''
    return call('dagPose', mode, reference, *[dag._check() for dag in dags])[index:index+3]

sfm.GetPosition = lambda target=None, space='World', refObject=None: _pose(target, space, 0, refObject)
sfm.GetRotation = lambda target=None, space='World', refObject=None: _pose(target, space, 3, refObject)

def _constraintCommand(kind, title):
    def command(*nodes, **kwargs):
        maintain = kwargs.pop('mo', kwargs.pop('maintainOffset', False))
        name = kwargs.pop('name', '')
        weight = float(kwargs.pop('w', 1.0))
        controls = bool(kwargs.pop('controls', True))
        group = kwargs.pop('group', '')
        groupId = ''
        if isinstance(group, Element) and group.GetTypeString() == 'DmeControlGroup':
            groupId, group = group._check(), ''
        if not isinstance(group, basestring) or not isinstance(name, basestring):
            raise TypeError('Expected a constraint name and group path')
        up, upSpace, reference = (0., 0., 1.), 'world', ''
        if kind == 3:
            up = kwargs.pop('wu', up)
            if isinstance(up, vs.Vector):
                up = (up.x, up.y, up.z)
            if len(up) != 3:
                raise ValueError('Expected a three-component up vector')
            upSpace = kwargs.pop('wuSpace', 'World').lower()
            ref = kwargs.pop('refObject', None)
            if upSpace == 'refobject':
                reference = _dagFromTarget(ref)._check()
            elif upSpace not in ('world', 'parent', 'object'):
                raise ValueError('Expected World, Parent, Object or RefObject for wuSpace')
        if kwargs:
            raise TypeError('Unknown constraint option: ' + ', '.join(kwargs))
        dags = [_dagFromTarget(item) for item in nodes] if nodes else selectedDags
        if upSpace == 'object' and dags:
            parent = dags[-1].GetParent()
            reference = parent._check() if parent else ''
        active = sfm.GetCurrentAnimationSet()
        return decode(call('constraint', kind, bool(maintain), name, weight, controls,
                           group, active._check() if active else '', groupId, reference,
                           float(up[0]), float(up[1]), float(up[2]), *[d._check() for d in dags]))
    command.__name__ = title
    return command

for _kind, _title in enumerate(('PointConstraint','OrientConstraint','ParentConstraint','AimConstraint')):
    setattr(sfm, _title, _constraintCommand(_kind, _title))

sfm.RemoveConstraints = lambda: call('removeConstraints', *[d._check() for d in selectedDags])

def _pointOrient(target, slave, bCreateControls=True, group=None):
    if target is None:
        return
    sfm.PushSelection()
    try:
        _selectList([_dagFromTarget(target), _dagFromTarget(slave)])
        sfm.PointConstraint(controls=bCreateControls, group=group or '')
        sfm.OrientConstraint(controls=bCreateControls, group=group or '')
    finally:
        sfm.PopSelection()

def _weighted(targetA, targetB, slave, weight):
    for target, value in ((targetA, 1.0-weight), (targetB, weight)):
        sfm.PointConstraint(target, slave, w=value, mo=False)
        sfm.OrientConstraint(target, slave, w=value, mo=True)

sfmUtils.CreatePointOrientConstraint = _pointOrient
sfmUtils.CreateWeightedConstraint = _weighted

# sfm.Msg / sfm.ErrMsg (python_a72.cpp:738/743, sfmscriptcommands.cpp:2389):
# one string, written to the script output like sys.stdout / sys.stderr.
def _message(channel):
    def command(text):
        if not isinstance(text, basestring):
            raise TypeError('Expected a string')
        Stream(channel).write(text)
    command.__name__ = 'Msg' if channel == 'stdout' else 'ErrMsg'
    return command

sfm.Msg, sfm.ErrMsg = _message('stdout'), _message('stderr')

# sfm.PrintDagOperators (python_a72.cpp:726, sfmscriptcommands.cpp:2321):
# names select through a temporary selection, else the first selected DAG.
def _printDagOperators(*names, **options):
    local = bool(options.pop('local', False))
    if options:
        raise TypeError('Unknown PrintDagOperators argument: ' + next(iter(options)))
    if names:
        sfm.PushSelection()
        try:
            sfm.Select(*names, error=False)
            dag = selectedDags[0] if selectedDags else None
        finally:
            sfm.PopSelection()
    else:
        dag = selectedDags[0] if selectedDags else None
    if dag is None:
        return
    found = dag._read('$localOperators' if local else '$operators')
    sys.stdout.write("Operators for dag node '%s': \n" % dag.GetName())
    for i in xrange(len(found)):
        if found[i] is not None:
            sys.stdout.write(' %s\n' % found[i].GetName())

sfm.PrintDagOperators = _printDagOperators

# sfm.CreateModel (python_a72.cpp:340) needs a native game-model path in
# the script transaction. Until then fail with a readable error.
def _createModel(*args):
    raise NotImplementedError('sfm.CreateModel is not available in the x64 editor yet. '
                              'Use Animation Set Editor > Create Animation Set for New Model.')
sfm.CreateModel = _createModel

# vs datamodel surface (datamodel_wrap_python27.cpp). A script run is
# already one undoable editor transaction, so StartUndo/FinishUndo only
# track nesting and SetUndoEnabled(False) cannot exclude edits from it.
class _DataModel(object):
    def __init__(self):
        self._depth, self._enabled = 0, True
    def StartUndo(self, undodesc, redodesc, nChainingID=0):
        if not isinstance(undodesc, basestring) or not isinstance(redodesc, basestring):
            raise TypeError('Expected undo and redo descriptions')
        self._depth += 1
    def FinishUndo(self):
        self._depth = max(0, self._depth - 1)
    AbortUndoableOperation = FinishUndo
    def SetUndoEnabled(self, enable):
        self._enabled = bool(enable)
    def IsUndoEnabled(self):
        return self._enabled
    def UndoEnabledForElement(self, element):
        return self._enabled
    def IsDirty(self):
        return False

def _elementValid(obj):
    if not isinstance(obj, Element) or obj._session != call('session'):
        return False
    if obj in _operatorData:
        return True
    return call('read', obj._id, '$isA:DmElement', -1) is not None

def _findReferringElements(element, pszAttrName=None, bMustBeInSameFile=True):
    if not isinstance(element, Element):
        raise TypeError('Expected a CDmElement')
    key = '$referrers'
    if pszAttrName:
        key += ':' + _scriptName(pszAttrName)
    result = call('read', element._check(), key, -1)
    found = decode(result, element, key) if result is not None else []
    return [found[i] for i in xrange(len(found)) if found[i] is not None]

def _destroyElement(element, depth=None):
    if element is None:
        return
    raise NotImplementedError('vs.DestroyElement is not available in the x64 editor. Remove shots with '
                              'RemoveClip and other elements with the editor delete commands.')

vs.g_pDataModel = vs.dm = _DataModel()
vs.IsDmElementValid = _elementValid
vs.FindReferringElements = _findReferringElements
vs.DestroyElement = _destroyElement
for _name, _function in (('IsValueType', lambda t: vs.AT_FIRST_VALUE_TYPE <= t < vs.AT_FIRST_ARRAY_TYPE),
                         ('IsArrayType', lambda t: vs.AT_FIRST_ARRAY_TYPE <= t < vs.AT_TYPE_COUNT),
                         ('ValueTypeToArrayType', lambda t: t - vs.AT_FIRST_VALUE_TYPE + vs.AT_FIRST_ARRAY_TYPE),
                         ('ArrayTypeToValueType', lambda t: t - vs.AT_FIRST_ARRAY_TYPE + vs.AT_FIRST_VALUE_TYPE)):
    if not hasattr(vs, _name):
        setattr(vs, _name, _function)

def _execute(source, filename, firstLine, space):
    old = sys.stdout, sys.stderr, sys.path
    oldfile = space.get('__file__')
    success = False
    try:
        sys.stdout, sys.stderr = Stream('stdout'), Stream('stderr')
        if filename:
            space['__file__'] = filename
            sys.path = sys.path + [os.path.dirname(filename)]
        beginRigContext()
        beginSelection()
        for name in ('vs','sfm','sfmApp','sfmConsole','sfmClipEditor','sfmUtils'):
            space.setdefault(name, globals()[name])
        # Qt already decoded the file. Remove any PEP 263 cookie from the
        # Unicode input without shifting traceback line numbers.
        if firstLine == 0:
            _deliverWidgetEvent()
            success = True
            return
        # runscript.cpp:46 runs warnings.simplefilter('always', RuntimeWarning)
        # before each script. Python 2.7 does not merge repeated filters.
        import warnings
        if not warnings.filters or warnings.filters[0] != ('always', None, RuntimeWarning, None, 0):
            warnings.simplefilter('always', RuntimeWarning)
        lines = source.decode('utf-8').split('\n')
        for i in range(min(2, len(lines))):
            lines[i] = re.sub(r'^(\s*#.*)coding[:=]', r'\1encoding-declaration ', lines[i])
        code = u'\n' * (firstLine-1) + u'\n'.join(lines) + u'\n'
        exec compile(code, filename or '<Script Editor>', 'exec', 0, True) in space
        success = True
    finally:
        try:
            _releaseWidgets(success)
        finally:
            sys.stdout, sys.stderr, sys.path = old
        if oldfile is None:
            space.pop('__file__', None)
        else:
            space['__file__'] = oldfile

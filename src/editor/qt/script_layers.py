# Retail movieobjects.py exports the threshold at module scope and the
# flags on CDmeLog. Keep the original spelling of THRESHHOLD.
vs.DMELOG_DEFAULT_THRESHHOLD = 0.0001

class CDmeLog(Element):
    FLATTEN_NODISCONTINUITY_FIXUP = 1 << 0
    FLATTEN_SPEW = 1 << 1

vs.CDmeLog = CDmeLog
Element.FLATTEN_NODISCONTINUITY_FIXUP = CDmeLog.FLATTEN_NODISCONTINUITY_FIXUP
Element.FLATTEN_SPEW = CDmeLog.FLATTEN_SPEW

def _layerInt(value):
    if not isinstance(value, (int, long)):
        raise TypeError('Expected an integer layer index or flags')
    if not -2147483648 <= value <= 2147483647:
        raise OverflowError('Layer argument exceeds a signed 32-bit integer')
    return int(value)

def _getNumLayers(self):
    return self._read('layers').Count()

def _getTopmostLayer(self):
    return self.GetNumLayers() - 1

def _getLayer(self, index):
    index = _layerInt(index)
    layers = self._read('layers')
    # CDmeLog::GetLayer returns NULL for negative indices. Values would
    # otherwise treat -1 as the last layer.
    return layers[index] if 0 <= index < len(layers) else None

def _flattenLayers(self, threshold, flags, baseLayer=0):
    if not isinstance(threshold, (float, int, long)):
        raise TypeError('Expected a numeric flatten threshold')
    call('flattenLayers', self._check(), float(threshold),
         _layerInt(flags), _layerInt(baseLayer))

Element.FlattenLayers = _flattenLayers
Element.GetNumLayers = _getNumLayers
Element.GetTopmostLayer = _getTopmostLayer
Element.GetLayer = _getLayer

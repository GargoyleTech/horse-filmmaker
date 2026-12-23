# Value copies only. No native pointer or QWidget escapes a script submission.
# Keep QRgb arithmetic here because the native bridge takes signed 32-bit ints.
def qRgba(r, g, b, a):
    return ((int(a) & 255) << 24) | ((int(r) & 255) << 16) | ((int(g) & 255) << 8) | (int(b) & 255)

def qRgb(r, g, b):
    return qRgba(r, g, b, 255)

def qRed(value): return (value >> 16) & 255
def qGreen(value): return (value >> 8) & 255
def qBlue(value): return value & 255
def qAlpha(value): return (value >> 24) & 255

def qGray(r, g=None, b=None):
    if g is None and b is None:
        r, g, b = qRed(r), qGreen(r), qBlue(r)
    return (int(r) * 11 + int(g) * 16 + int(b) * 5) // 32

# QColor keeps CMYK in 16-bit channels. These values are converted from the
# stored RGB, so spec() reports Rgb after setCmyk.
def _cmyk16(rgbF):
    c, m, y = [1.0 - v for v in rgbF[:3]]
    k = min(c, m, y)
    # Like Qt, black keeps full CMY instead of dividing by zero.
    if abs(k - 1.0) > 1e-12:
        c, m, y = [(v - k) / (1.0 - k) for v in (c, m, y)]
    return [int(round(v * 65535)) for v in (c, m, y, k, rgbF[3])]

def _div257(x): return (x - (x >> 8) + 0x80) >> 8

class QColor(object):
    Invalid, Rgb, Hsv, Cmyk, Hsl = range(5)
    HexRgb, HexArgb = range(2)
    __hash__ = None

    def __init__(self, *args):
        if not args:
            self._set('invalid')
        elif len(args) == 1:
            value = args[0]
            if isinstance(value, QColor):
                self._data = value._data
            elif isinstance(value, basestring):
                self.setNamedColor(value)
            elif isinstance(value, (int, long)):
                self.setRgb(value)
            else:
                raise TypeError('Expected a QColor, a color name or a QRgb')
        else:
            self.setRgb(*args)

    def _set(self, mode, *args):
        self._data = tuple(call('color:' + mode, *args))

    @classmethod
    def _from(cls, mode, *args):
        c = cls.__new__(cls)
        c._set(mode, *args)
        return c

    def __eq__(self, other):
        return isinstance(other, QColor) and self._data == other._data

    def __ne__(self, other):
        return not self == other

    def __repr__(self):
        return 'PySide.QtGui.QColor' + (str(self.getRgb()) if self.isValid() else '()')

    def isValid(self): return self.spec() != self.Invalid
    def spec(self): return self._data[0]
    def getRgb(self): return self._data[1:5]
    def getRgbF(self): return self._data[5:9]
    def getHsv(self): return self._data[9:12] + (self.alpha(),)
    def getHsvF(self): return self._data[12:15] + (self.alphaF(),)
    def getHsl(self): return self._data[15:18] + (self.alpha(),)
    def getHslF(self): return self._data[18:21] + (self.alphaF(),)
    def red(self): return self._data[1]
    def green(self): return self._data[2]
    def blue(self): return self._data[3]
    def alpha(self): return self._data[4]
    def redF(self): return self._data[5]
    def greenF(self): return self._data[6]
    def blueF(self): return self._data[7]
    def alphaF(self): return self._data[8]
    def hue(self): return self._data[9]
    def saturation(self): return self._data[10]
    def value(self): return self._data[11]
    def hueF(self): return self._data[12]
    def saturationF(self): return self._data[13]
    def valueF(self): return self._data[14]
    hsvHue, hsvSaturation, hsvHueF, hsvSaturationF = hue, saturation, hueF, saturationF
    def hslHue(self): return self._data[15]
    def hslSaturation(self): return self._data[16]
    def lightness(self): return self._data[17]
    def hslHueF(self): return self._data[18]
    def hslSaturationF(self): return self._data[19]
    def lightnessF(self): return self._data[20]
    def _cmyk(self):
        # An invalid QColor reads as zero CMYK with opaque alpha.
        return _cmyk16(self.getRgbF()) if self.isValid() else [0, 0, 0, 0, 65535]
    def getCmyk(self): return tuple(_div257(v) for v in self._cmyk())
    def getCmykF(self): return tuple(v / 65535.0 for v in self._cmyk())
    def cyan(self): return self.getCmyk()[0]
    def magenta(self): return self.getCmyk()[1]
    def yellow(self): return self.getCmyk()[2]
    def black(self): return self.getCmyk()[3]
    def cyanF(self): return self.getCmykF()[0]
    def magentaF(self): return self.getCmykF()[1]
    def yellowF(self): return self.getCmykF()[2]
    def blackF(self): return self.getCmykF()[3]
    def setCmykF(self, c, m, y, k, a=1.0):
        values = [float(v) for v in (c, m, y, k, a)]
        if not all(0.0 <= v <= 1.0 for v in values):
            return
        c, m, y, k, a = values
        self.setRgbF(*([1.0 - min(1.0, v * (1.0 - k) + k) for v in (c, m, y)] + [a]))
    def setCmyk(self, c, m, y, k, a=255):
        values = [int(v) for v in (c, m, y, k, a)]
        if all(0 <= v <= 255 for v in values):
            self.setCmykF(*[v / 255.0 for v in values])
    def rgb(self): return qRgb(*self.getRgb()[:3])
    def rgba(self): return qRgba(*self.getRgb())
    def name(self, format=HexRgb):
        if format == self.HexArgb:
            return '#%08x' % self.rgba()
        return '#%06x' % (self.rgb() & 0xffffff)

    @staticmethod
    def colorNames(): return call('color:names')
    @staticmethod
    def isValidColor(name): return QColor(name).isValid()
    def setNamedColor(self, name): self._set('name', name)
    def setRgb(self, r, g=None, b=None, a=255):
        if g is None and b is None:
            r, g, b = qRed(r), qGreen(r), qBlue(r)
        self._set('rgb', int(r), int(g), int(b), int(a))
    def setRgba(self, rgba): self.setRgb(qRed(rgba), qGreen(rgba), qBlue(rgba), qAlpha(rgba))
    def setRgbF(self, r, g, b, a=1.0): self._set('rgbF', float(r), float(g), float(b), float(a))
    def setHsv(self, h, s, v, a=255): self._set('hsv', int(h), int(s), int(v), int(a))
    def setHsvF(self, h, s, v, a=1.0): self._set('hsvF', float(h), float(s), float(v), float(a))
    def setHsl(self, h, s, l, a=255): self._set('hsl', int(h), int(s), int(l), int(a))
    def setHslF(self, h, s, l, a=1.0): self._set('hslF', float(h), float(s), float(l), float(a))
    def _channel(self, index, value):
        if index == 3 and self.spec() == self.Hsv:
            self.setHsvF(*(self.getHsvF()[:3] + (value,)))
        elif index == 3 and self.spec() == self.Hsl:
            self.setHslF(*(self.getHslF()[:3] + (value,)))
        else:
            channels = list(self.getRgbF())
            channels[index] = value
            self.setRgbF(*channels)
    def setAlphaF(self, value): self._channel(3, value)
    def setRedF(self, value): self._channel(0, value)
    def setGreenF(self, value): self._channel(1, value)
    def setBlueF(self, value): self._channel(2, value)
    def setAlpha(self, value): self.setAlphaF(max(0, min(255, int(value))) / 255.0)
    def setRed(self, value): self.setRedF(max(0, min(255, int(value))) / 255.0)
    def setGreen(self, value): self.setGreenF(max(0, min(255, int(value))) / 255.0)
    def setBlue(self, value): self.setBlueF(max(0, min(255, int(value))) / 255.0)

    @classmethod
    def fromRgb(cls, r, g=None, b=None, a=255): return cls(r, g, b, a)
    @classmethod
    def fromRgba(cls, rgba): return cls(qRed(rgba), qGreen(rgba), qBlue(rgba), qAlpha(rgba))
    @classmethod
    def fromRgbF(cls, r, g, b, a=1.0): return cls._from('rgbF', r, g, b, a)
    @classmethod
    def fromHsv(cls, h, s, v, a=255): return cls._from('hsv', h, s, v, a)
    @classmethod
    def fromHsvF(cls, h, s, v, a=1.0): return cls._from('hsvF', h, s, v, a)
    @classmethod
    def fromHsl(cls, h, s, l, a=255): return cls._from('hsl', h, s, l, a)
    @classmethod
    def fromHslF(cls, h, s, l, a=1.0): return cls._from('hslF', h, s, l, a)
    def toRgb(self): return self.fromRgbF(*self.getRgbF()) if self.isValid() else QColor()
    def toHsv(self): return self.fromHsvF(*self.getHsvF()) if self.isValid() else QColor()
    def toHsl(self): return self.fromHslF(*self.getHslF()) if self.isValid() else QColor()
    @classmethod
    def fromCmyk(cls, c, m, y, k, a=255):
        color = cls()
        color.setCmyk(c, m, y, k, a)
        return color
    @classmethod
    def fromCmykF(cls, c, m, y, k, a=1.0):
        color = cls()
        color.setCmykF(c, m, y, k, a)
        return color
    def toCmyk(self): return QColor(self)
    def convertTo(self, spec):
        convert = {self.Rgb: self.toRgb, self.Hsv: self.toHsv,
                   self.Hsl: self.toHsl, self.Cmyk: self.toCmyk}.get(spec)
        return convert() if convert else QColor()
    def lighter(self, factor=150): return self._from('lighter', int(factor), *self.getRgbF()) if self.isValid() else QColor()
    def darker(self, factor=200): return self._from('darker', int(factor), *self.getRgbF()) if self.isValid() else QColor()
    light, dark = lighter, darker

class QColorDialog(object):
    ShowAlphaChannel, NoButtons, DontUseNativeDialog = 1, 2, 4
    ColorDialogOptions = int
    @staticmethod
    def getColor(initial='white', parent=None, title='', options=0):
        c = QColor(initial)
        if not c.isValid():
            c = QColor('white')
        return QColor._from('choose', title, int(options), *c.getRgbF())

PySide.QtGui.QColor = QColor
PySide.QtGui.QColorDialog = QColorDialog
PySide.QtGui.qRgb, PySide.QtGui.qRgba = qRgb, qRgba
PySide.QtGui.qRed, PySide.QtGui.qGreen = qRed, qGreen
PySide.QtGui.qBlue, PySide.QtGui.qAlpha = qBlue, qAlpha
PySide.QtGui.qGray = qGray

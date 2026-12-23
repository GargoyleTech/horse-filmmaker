# Qt timers use the editor thread and the same signal dispatch as widgets.
class QTimer(QObject):
    def __init__(self, parent=None):
        QObject.__init__(self, parent, 'QTimer')
        self.timeout = self._signal('timeout')
    def start(self, msec=None):
        if msec is None:
            self._call('timerStart')
        else:
            self._call('timerStart', int(msec))
    def stop(self): self._call('timerStop')
    def isActive(self): return self._call('timerIsActive')
    def setInterval(self, msec): self._call('timerSetInterval', int(msec))
    def interval(self): return self._call('timerInterval')
    def remainingTime(self): return self._call('timerRemainingTime')
    def setSingleShot(self, single): self._call('timerSetSingleShot', bool(single))
    def isSingleShot(self): return self._call('timerIsSingleShot')
    @staticmethod
    def singleShot(msec, callback):
        if not callable(callback):
            raise TypeError('Expected a callable slot')
        timer = QTimer()
        timer.setSingleShot(True)
        timer.timeout.connect(callback)
        timer.start(msec)

PySide.QtCore.QTimer = QTimer

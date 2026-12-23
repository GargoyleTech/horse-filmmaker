# QFileDialog's static helpers use the editor window as their parent.
class QFileDialog(object):
    ShowDirsOnly = 0x00000001
    DontResolveSymlinks = 0x00000002
    DontConfirmOverwrite = 0x00000004
    DontUseSheet = 0x00000008
    DontUseNativeDialog = 0x00000010
    ReadOnly = 0x00000020
    HideNameFilterDetails = 0x00000040
    DontUseCustomDirectoryIcons = 0x00000080
    Option = int
    Options = int

    @staticmethod
    def getOpenFileName(parent=None, caption='', dir='', filter='', selectedFilter='', options=0):
        return tuple(call('file:open', caption, dir, filter, selectedFilter or '', int(options)))

    @staticmethod
    def getOpenFileNames(parent=None, caption='', dir='', filter='', selectedFilter='', options=0):
        return tuple(call('file:opens', caption, dir, filter, selectedFilter or '', int(options)))

    @staticmethod
    def getSaveFileName(parent=None, caption='', dir='', filter='', selectedFilter='', options=0):
        return tuple(call('file:save', caption, dir, filter, selectedFilter or '', int(options)))

    @staticmethod
    def getExistingDirectory(parent=None, caption='', dir='', options=ShowDirsOnly):
        return call('file:directory', caption, dir, int(options))

PySide.QtGui.QFileDialog = QFileDialog

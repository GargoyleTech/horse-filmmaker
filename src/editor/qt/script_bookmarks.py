# Retail returns a reference to the array. Keep a previously obtained view
# in sync when a set is appended or the user undoes the script.
class _BookmarkSets(Values):
    def __init__(self, clip):
        self.owner, self.key = clip, 'bookmarkSets'

    @property
    def count(self):
        return self.owner._read(self.key).Count()

def _getBookmarkSets(self):
    self._check()
    return _BookmarkSets(self)

def _getActiveBookmarkSetIndex(self):
    return self._read('activeBookmarkSet')

def _getActiveBookmarkSet(self):
    index = self.GetActiveBookmarkSetIndex()
    sets = self.GetBookmarkSets()
    if 0 <= index < len(sets):
        return sets[index]
    return None

def _setActiveBookmarkSetIndex(self, nActiveBookmarkSet):
    if not isinstance(nActiveBookmarkSet, (int, long)):
        raise TypeError('Expected an integer bookmark set index')
    if not -2147483648 <= nActiveBookmarkSet <= 2147483647:
        raise OverflowError('Bookmark set index exceeds a signed 32-bit integer')
    call('bookmarkActivate', self._check(), int(nActiveBookmarkSet))

def _createBookmarkSet(self, pName='Default Set'):
    if not isinstance(pName, basestring):
        raise TypeError('Expected a bookmark set name')
    if '\0' in pName:
        raise ValueError('Embedded null character in bookmark set name')
    return decode(call('bookmarkCreate', self._check(), _scriptName(pName)))

Element.GetBookmarkSets = _getBookmarkSets
Element.GetActiveBookmarkSetIndex = _getActiveBookmarkSetIndex
Element.GetActiveBookmarkSet = _getActiveBookmarkSet
Element.SetActiveBookmarkSetIndex = _setActiveBookmarkSetIndex
Element.CreateBookmarkSet = _createBookmarkSet

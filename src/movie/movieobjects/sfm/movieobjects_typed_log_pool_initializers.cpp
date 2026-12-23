#include "movieobjects/dmelog.h"
#define LOG_POOL(T, S) static_assert(sizeof(T) == S, "log ABI"); static CUtlMemoryPool pool_##T(sizeof(T), 1024, CUtlMemoryPool::GROW_SLOW, #T " pool")
LOG_POOL(CDmeIntLog, 0xf4);
LOG_POOL(CDmeFloatLog, 0xf4);
LOG_POOL(CDmeBoolLog, 0xf4);
LOG_POOL(CDmeColorLog, 0xf4);
LOG_POOL(CDmeVector2Log, 0xf8);
LOG_POOL(CDmeVector3Log, 0xfc);
LOG_POOL(CDmeVector4Log, 0x100);
LOG_POOL(CDmeQAngleLog, 0xfc);
LOG_POOL(CDmeQuaternionLog, 0x100);
LOG_POOL(CDmeVMatrixLog, 0x130);
LOG_POOL(CDmeStringLog, 0xf4);
LOG_POOL(CDmeTimeLog, 0xf4);

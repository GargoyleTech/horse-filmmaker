#pragma once
#include <QtCore/QDataStream>

// Adjustment files use signed 32-bit counts. Early Qt 6 x64 builds wrote
// qsizetype instead in four sections. In these sections the outer count
// ends the record when zero (particle pose counts must be at least two).
// A zero with remaining bytes is therefore the high word of a wide count.
// All streams here use QDataStream's default big-endian byte order.
struct AdjustmentCounts {
    bool wide=false;

    bool outer(QDataStream &stream,qint32 &count,qint32 limit){
        wide=count==0 && !stream.atEnd();
        return read(stream,count,limit);
    }
    // Nested counts in the same record must have the same width. Check the
    // high word before consuming the low word, never narrow an unchecked i64.
    bool read(QDataStream &stream,qint32 &count,qint32 limit)const{
        if(wide){
            if(count!=0)return false;
            stream>>count;
        }
        return stream.status()==QDataStream::Ok && count>=0 && count<=limit;
    }
};

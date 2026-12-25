#pragma once
#include <QtCore/QDataStream>

// Signed 32-bit big-endian counts (QDataStream default). Early Qt 6 x64 builds
// wrote qsizetype in four sections; a leading zero with bytes remaining is the high word.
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

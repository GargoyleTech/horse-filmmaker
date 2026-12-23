// VFE version 0 uses fixed x86 widths even when emitted by the x64 editor.
// Header offsets and key-name offsets are file-relative; the two setting
// offsets are relative to their own flexsetting_t record.
static QByteArray vfe(const Table &table,const QString &path){
    constexpr int headerSize=108,settingSize=24,weightSize=12;
    const qint64 rows=table.rows.size(),columns=table.columns.size();
    if(rows<=0 || columns<=0 || rows>INT_MAX || columns>INT_MAX || path.contains(QChar(0)))return {};

    const qint64 rowBytes=settingSize+weightSize*columns+4;
    if(rows>(INT_MAX-headerSize)/rowBytes)return {};
    const qint64 indexTable=headerSize+rows*(settingSize+weightSize*columns);
    const qint64 rowStrings=indexTable+rows*4;
    qint64 length=rowStrings;
    auto addBytes=[&](qint64 bytes){
        if(bytes>INT_MAX-length)return false;
        length+=bytes;
        return true;
    };
    auto align=[&]{return addBytes((4-length%4)%4);};

    QVector<QByteArray> rowNames,columnNames;
    rowNames.reserve(rows);
    columnNames.reserve(columns);
    for(const auto &row:table.rows){
        if(row.name.isEmpty() || row.name.contains(QChar(0)) ||
           row.weights.size()!=columns || row.present.size()!=columns)return {};
        for(qsizetype key=0;key<columns;++key)
            if(row.present[key] && !qIsFinite(row.weights[key]))return {};
        auto name=row.name.toUtf8();
        if(!addBytes(qint64(name.size())+1))return {};
        rowNames.append(name);
    }
    if(!align())return {};
    const qint64 keyNames=length;
    if(!addBytes(columns*4))return {};
    const qint64 keyStrings=length;
    for(const auto &column:table.columns){
        if(column.name.isEmpty() || column.name.contains(QChar(0)) || !qIsFinite(column.neutral))return {};
        auto name=column.name.toUtf8();
        if(!addBytes(qint64(name.size())+1))return {};
        columnNames.append(name);
    }
    if(!align())return {};
    const qint64 keyMapping=length;
    if(!addBytes(columns*4))return {};

    QByteArray out(length,'\0');
    char *data=out.data();
    auto write32=[&](qint64 offset,quint32 word){
        for(int byte=0;byte<4;++byte)data[offset+byte]=char((word>>(byte*8))&0xff);
    };
    auto writeFloat=[&](qint64 offset,float value){
        quint32 bits;
        memcpy(&bits,&value,sizeof(bits));
        write32(offset,bits);
    };
    auto headerPath=QDir::fromNativeSeparators(path).toUtf8();
    qsizetype pathBytes=qMin(qsizetype(63),headerPath.size());
    if(pathBytes<headerPath.size())
        while(pathBytes>0 && (uchar(headerPath.at(pathBytes))&0xc0)==0x80)--pathBytes;
    memcpy(data+8,headerPath.constData(),size_t(pathBytes));
    write32(0,('V'<<16)|('F'<<8)|'E');
    write32(72,length);
    write32(76,rows);
    write32(80,headerSize);
    write32(88,rows);
    write32(92,indexTable);
    write32(96,columns);
    write32(100,keyNames);
    write32(104,keyMapping);

    qint64 weightOffset=headerSize+settingSize*rows;
    qint64 nameOffset=rowStrings;
    for(qsizetype i=0;i<rows;++i){
        const qint64 setting=headerSize+settingSize*i;
        write32(setting,nameOffset-setting);
        write32(setting+8,columns);
        write32(setting+12,i);
        write32(setting+20,weightOffset-setting);
        write32(indexTable+4*i,i);
        const auto &name=rowNames[i];
        memcpy(data+nameOffset,name.constData(),size_t(name.size()));
        nameOffset+=name.size()+1;
        const auto &row=table.rows[i];
        for(qsizetype key=0;key<columns;++key){
            const bool present=row.present[key];
            write32(weightOffset,key);
            writeFloat(weightOffset+4,present?row.weights[key]:table.columns[key].neutral);
            writeFloat(weightOffset+8,present?1.f:0.f);
            weightOffset+=weightSize;
        }
    }
    nameOffset=keyStrings;
    for(qsizetype i=0;i<columns;++i){
        const auto &name=columnNames[i];
        write32(keyNames+4*i,nameOffset);
        memcpy(data+nameOffset,name.constData(),size_t(name.size()));
        nameOffset+=name.size()+1;
        write32(keyMapping+4*i,quint32(-1));
    }
    return out;
}

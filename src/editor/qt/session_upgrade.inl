// Included in SessionFile. Delegates noncanonical/older session upgrade to sfm_editor_core.
static Loaded prepared;
static QString upgrade(Loaded &input){
    std::vector<uint8_t> bytes(reinterpret_cast<const uint8_t*>(input.data.constData()),
                               reinterpret_cast<const uint8_t*>(input.data.constData())+input.data.size());
    bool converted=false;
    const std::string err=sfm_core::upgradeSessionBytes(bytes,converted);
    if(!err.empty())return QString::fromUtf8(err.data(),int(err.size()));
    if(converted){
        input.data=QByteArray(reinterpret_cast<const char*>(bytes.data()),int(bytes.size()));
        input.converted=true;
    }
    return {};
}
static QString prepareSource(const QString &path,Loaded &loaded,QString &map){
    if(!readSource(path,loaded))return QObject::tr("Cannot read the source session.");
    if(qApp)QApplication::setOverrideCursor(Qt::WaitCursor);
    auto error=upgrade(loaded);
    if(error.isEmpty())error=validate(loaded.data,map);
    if(qApp)QApplication::restoreOverrideCursor();
    return error;
}

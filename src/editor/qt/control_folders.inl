// Retail groupFile rules apply to new controls and ungrouped recordings.
// Existing animation set memberships have priority, including custom rigs.
struct ControlFolder {QString path;unsigned color=0xc8c8c8;int order=1000000;};
static QMap<QString,ControlFolder> defaultFolders,boneFolders;
static QMap<QString,unsigned> folderColors;
struct GroupStyle {unsigned group=0xff0080ff,control=0xffc8c8c8;int flags=7;};
static QMap<QString,GroupStyle> groupStyles;
static QStringList groupOrder;
static QSet<QString> ignoredControls;
void QtAnimationGroupStyle(const char *path,unsigned group,unsigned control,int flags){
    QString key=utf(path);
    if(!key.isEmpty() && !groupStyles.contains(key))groupOrder<<key;
    groupStyles[key]={group,control,flags};
}
void QtAnimationGroup(const char *name,const char *path,unsigned color){
    if(!path){groupStyles.clear();groupOrder.clear();ignoredControls.clear();defaultFolders.clear();folderColors.clear();boneFolders.clear();return;}
    if(!name){folderColors[utf(path)]=color;return;}
    auto key=utf(name).toLower();
    if(utf(path).section(QChar(31),-1).compare("IGNORE",Qt::CaseInsensitive)==0){
        ignoredControls.insert(key);return;
    }
    if(!defaultFolders.contains(key))defaultFolders[key]={utf(path),color,int(defaultFolders.size())};
}
void QtBoneGroup(const void *id,const char *path,unsigned color){
    boneFolders[QString::fromLatin1(QByteArray(static_cast<const char*>(id),16).toHex())]={utf(path),color};
}
static ControlFolder resolveFolder(QString label,bool /*bone*/=false){
    auto key=label.toLower();
    if(key.startsWith("bone ") && key.contains('(') && key.endsWith(')'))key=key.mid(key.indexOf('(')+1,key.size()-key.indexOf('(')-2);
    // BuildGroupMappings files "<name>_scale" with <name> (V_stristr cut).
    if(int suffix=key.indexOf("_scale");suffix>=0)key.truncate(suffix);
    int order=0;
    if(!defaultFolders.contains(key)){
        if(key.startsWith("right_"))order=1;
        else if(key.startsWith("left_"))order=2;
        else if(key.startsWith("multi_"))order=3;
        if(order)key=key.mid(key.indexOf('_')+1);
    }
    auto it=defaultFolders.constFind(key);
    if(it==defaultFolders.constEnd() && (key=="viewtarget" || key=="localviewtargetfactor" || key.startsWith("eyes_")))return {"Eyes",0x68bdc9};
    // Retail sends every unmapped control to an untranslated "Unknown"
    // group colored with the default group color (0,128,255).
    if(it==defaultFolders.constEnd())return {QStringLiteral("Unknown"),0x0080ff};
    auto result=it.value();result.order=result.order*4+order;
    return result;
}
static ControlFolder flexFolder(const Curve &c){
    if(!c.path.isEmpty())return {c.path,c.rgb,c.order};
    if(c.model!=-1 || c.eyeOwner!=-1)return resolveFolder(c.name);
    return {c.path,c.rgb,c.order};
}

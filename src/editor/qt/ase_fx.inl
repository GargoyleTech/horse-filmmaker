// CQAnimationSetControlTree 0x87a60, CMovieDoc 0x2af7a0. Only the
// attachment pose at the playhead is sampled. The burst stays in the scene.
#include "ase_fx_media.inl"
namespace AseFx {
struct Entry {const char *model,*sound,*shell,*flash;};
// Reads weapon scripts once (KeyValues subset: quoted/bare strings, braces,
// // comments, [$PLATFORM] conditionals), including game_sounds_weapons.txt.
struct Kv {QByteArray name,value;std::vector<Kv> children;bool block=false;};
struct KvToken {QByteArray text;char brace;};
static QVector<KvToken> kvTokens(const QByteArray &d){
    QVector<KvToken> out;
    // One test for skipping and ending a token, or a byte could do neither.
    auto space=[](char c){return c==' ' || c=='\t' || c=='\r' || c=='\n' || c=='\f' || c=='\v';};
    for(qsizetype i=0,n=d.size();i<n;){
        const char c=d[i];
        if(space(c)){++i;continue;}
        if(c=='/' && i+1<n && d[i+1]=='/'){while(i<n && d[i]!='\n')++i;continue;}
        if(c=='{' || c=='}'){out.append(KvToken{QByteArray(),c});++i;continue;}
        QByteArray text;
        if(c=='"'){
            for(++i;i<n && d[i]!='"';++i){
                char ch=d[i];
                if(ch=='\\' && i+1<n){
                    // CUtlCStringConversion: an unknown escape yields NUL and
                    // leaves the next character unread, so the C string ends.
                    static const char from[]="ntvbrfa\\?'\"",to[]="\n\t\v\b\r\f\a\\?'\"";
                    const char *hit=d[i+1]?strchr(from,d[i+1]):nullptr;
                    ch=hit?to[hit-from]:'\0';
                    if(hit)++i;
                }
                text+=ch;
            }
            ++i;
            if(const qsizetype end=text.indexOf('\0');end>=0)text.truncate(end);
        }else{
            const qsizetype start=i;
            while(i<n && !space(d[i]) && d[i]!='{' && d[i]!='}' && d[i]!='"')++i;
            text=d.mid(start,i-start);
            if(text.startsWith('[') && text.endsWith(']'))continue;
        }
        out.append(KvToken{text,0});
    }
    return out;
}
// Skip a block whose opening brace was consumed, without recursion.
static void kvSkip(const QVector<KvToken> &t,qsizetype &i){
    for(int level=1;i<t.size() && level;++i)level+=t[i].brace=='{'?1:t[i].brace=='}'?-1:0;
}
static void kvBlock(const QVector<KvToken> &t,qsizetype &i,std::vector<Kv> *out,int depth){
    while(i<t.size()){
        if(t[i].brace=='}'){++i;return;}
        if(t[i].brace=='{'){++i;kvSkip(t,i);continue;}
        Kv kv;kv.name=t[i++].text;
        if(i<t.size() && t[i].brace=='{'){
            ++i;kv.block=true;
            if(depth<32)kvBlock(t,i,out?&kv.children:nullptr,depth+1);
            else kvSkip(t,i);
        }else if(i<t.size() && !t[i].brace)kv.value=t[i++].text;
        if(out)out->push_back(std::move(kv));
    }
}
static std::vector<Kv> parseKv(const QByteArray &text){
    std::vector<Kv> top;
    const auto tokens=kvTokens(text);
    for(qsizetype i=0;i<tokens.size();)kvBlock(tokens,i,&top,0);
    return top;
}
static const Kv *kvFind(const std::vector<Kv> &list,const char *name){
    for(auto &kv:list)if(!qstricmp(kv.name.constData(),name))return &kv;
    return nullptr;
}
static QByteArray kvString(const std::vector<Kv> &list,const char *name){
    auto kv=kvFind(list,name);
    return kv && !kv->block?kv->value:QByteArray();
}
// The Qt side has no mounted file reader. Read loose files in GAME search
// order. Scripts packed in a VPK are not found, which leaves the picker.
static QByteArray readGameText(const QStringList &roots,const QString &relative){
    for(auto &root:roots){
        QFile file(root+"/"+relative);
        if(!file.exists())continue;
        if(file.size()>8*1024*1024 || !file.open(QIODevice::ReadOnly))return {};
        return file.readAll();
    }
    return {};
}
static std::vector<Entry> scripted;
static QList<QByteArray> scriptedText;
static void loadWeaponScripts(){
    static bool loaded=false;
    if(loaded)return;
    loaded=true;
    QStringList roots;
    QtSoundCatalog(&roots,[](void *ctx,const char *name,const char *paths,const char *mount,float,int,int){
        if(name || !paths || !mount || qstricmp(mount,"GAME"))return;
        auto list=static_cast<QStringList*>(ctx);
        for(auto &path:QString::fromLocal8Bit(paths).split(';',Qt::SkipEmptyParts)){
            const QFileInfo dir(path);
            if(dir.isDir() && !list->contains(dir.absoluteFilePath(),Qt::CaseInsensitive))list->append(dir.absoluteFilePath());
        }
    });
    const auto manifest=parseKv(readGameText(roots,"scripts/weapon_manifest.txt"));
    if(manifest.empty())return;
    const auto sounds=parseKv(readGameText(roots,"scripts/game_sounds_weapons.txt"));
    auto keep=[](const QByteArray &text){scriptedText.append(text);return scriptedText.constLast().constData();};
    for(auto &file:manifest.front().children){
        // Retail compares the "file" key name case-sensitively.
        if(file.block || file.name!="file")continue;
        const QString base=QFileInfo(QString::fromUtf8(file.value).replace('\\','/')).completeBaseName();
        if(base.isEmpty() || base.contains("..") || base.contains(':'))continue;
        const auto script=parseKv(readGameText(roots,"scripts/"+base+".txt"));
        if(script.empty())continue;
        const auto &data=script.front().children;
        const QByteArray model=kvString(data,"playermodel");
        // Retail keeps an empty playermodel, which matches every model.
        if(model.isEmpty())continue;
        QByteArray sound;
        if(auto table=kvFind(data,"SoundData");table && table->block){
            const auto alias=kvString(table->children,"single_shot");
            if(auto entry=alias.isEmpty()?nullptr:kvFind(sounds,alias.constData());entry && entry->block)
                sound=kvString(entry->children,"wave");
        }
        scripted.push_back(Entry{keep(model),keep(sound),keep(kvString(data,"EjectBrassEffect")),
                                 keep(kvString(data,"MuzzleFlashEffect_3rdPerson"))});
    }
}
static const Entry *lookup(QString file){
    static const Entry entries[]={
        {"w_autoshot_m4super.mdl",")weapons/auto_shotgun/gunfire/auto_shotgun_fire_1.wav","weapon_shell_casing_shotgun","weapon_muzzle_flash_autoshotgun"},
        {"w_grenade_launcher.mdl",")weapons/grenade_launcher/grenadefire/grenade_launcher_fire_1.wav","weapon_shell_casing_rifle",""},
        {"w_sniper_mini14.mdl",")weapons/hunting_rifle/gunfire/hunting_rifle_fire_1.wav","weapon_shell_casing_rifle","weapon_muzzle_flash_huntingrifle"},
        {"w_pistol_A.mdl",")weapons/pistol/gunfire/pistol_fire.wav","weapon_shell_casing_9mm","weapon_muzzle_flash_pistol"},
        {"w_desert_eagle.mdl",")weapons/magnum/gunfire/magnum_shoot.wav","weapon_shell_casing_9mm","weapon_muzzle_flash_autoshotgun"},
        {"w_shotgun.mdl",")weapons/shotgun/gunfire/shotgun_fire_1.wav","weapon_shell_casing_shotgun","weapon_muzzle_flash_autoshotgun"},
        {"w_rifle_m16a2.mdl",")weapons/hunting_rifle/gunfire/hunting_rifle_fire_1.wav","weapon_shell_casing_rifle","weapon_muzzle_flash_assaultrifle"},
        {"w_rifle_ak47.mdl",")weapons/rifle_ak47/gunfire/rifle_fire_1.wav","weapon_shell_casing_rifle","weapon_muzzle_flash_smg"},
        {"w_desert_rifle.mdl",")weapons/rifle_desert/gunfire/rifle_fire_1.wav","weapon_shell_casing_rifle","weapon_muzzle_flash_assaultrifle"},
        {"w_rifle_sg552.mdl",")weapons/sg552/gunfire/sg552-1.wav","weapon_shell_casing_rifle","weapon_muzzle_flash_assaultrifle"},
        {"w_pumpshotgun_A.mdl",")weapons/shotgun_chrome/gunfire/shotgun_fire_1.wav","weapon_shell_casing_shotgun","weapon_muzzle_flash_autoshotgun"},
        {"w_shotgun_spas.mdl",")weapons/auto_shotgun_spas/gunfire/shotgun_fire_1.wav","weapon_shell_casing_shotgun","weapon_muzzle_flash_autoshotgun"},
        {"w_smg_uzi.mdl",")weapons/SMG/gunfire/smg_fire_1.wav","weapon_shell_casing_9mm","weapon_muzzle_flash_smg"},
        {"w_smg_mp5.mdl",")weapons/mp5Navy/gunfire/mp5-1.wav","weapon_shell_casing_9mm","weapon_muzzle_flash_smg"},
        {"w_smg_a.mdl",")weapons/SMG_silenced/gunfire/smg_fire_1.wav","weapon_shell_casing_9mm","weapon_muzzle_flash_smg"},
        {"w_sniper_awp.mdl",")weapons/awp/gunfire/awp1.wav","weapon_shell_casing_rifle","weapon_muzzle_flash_huntingrifle"},
        {"w_sniper_military.mdl",")weapons/sniper_military/gunfire/sniper_military_fire_1.wav","weapon_shell_casing_rifle","weapon_muzzle_flash_huntingrifle"},
        {"w_sniper_scout.mdl",")weapons/scout/gunfire/scout_fire-1.wav","weapon_shell_casing_rifle","weapon_muzzle_flash_huntingrifle"},
        {"w_pistol_A_dual.mdl",")weapons/pistol/gunfire/pistol_dual_fire.wav","weapon_shell_casing_9mm","weapon_muzzle_flash_pistol"},
    };
    // V_stristr against the full model name, then the weapon scripts.
    file=QDir::fromNativeSeparators(file);
    auto match=[&](const char *model){
        const auto name=QDir::fromNativeSeparators(QString::fromUtf8(model));
        return !name.isEmpty() && file.contains(name,Qt::CaseInsensitive);
    };
    for(auto &e:entries)if(match(e.model))return &e;
    loadWeaponScripts();
    for(auto &e:scripted)if(match(e.model))return &e;
    return nullptr;
}
using namespace SessionFile;
static int node(DmxWriter &doc,const char *type,const QByteArray &name,const ModelPose &pose,int *transform=nullptr){
    int dag=doc.add(type,name),t=doc.add("DmeTransform",name);
    if(transform)*transform=t;
    doc.set(t,"position",10,real(pose.x)+real(pose.y)+real(pose.z));
    doc.set(t,"orientation",13,orientation({pose.x,pose.y,pose.z,pose.pitch,pose.yaw,pose.roll,0,0}));
    doc.set(dag,"transform",1,word(t));doc.set(dag,"shape",1,word(-1));
    if(strcmp(type,"DmeGameParticleSystem"))doc.set(dag,"visible",4,flag(true));
    return dag;
}
struct Burst {
    ModelPose pose;
    QString type;
    int duration;
    bool tracer;
};
static QByteArray write(const QByteArray &input,const QString &shotId,int tick,const QVector<Burst> &bursts,
                        const ModelPose *light,const ModelPose &origin,const QString &sound,int duration){
    dmx::Document src(dmx::Bytes(input.begin(),input.end()));
    int shot=Transfer::find(src,shotId);
    if(shot<0 || src[shot].type!="DmeFilmClip" || src[shot].ref("scene")<0)
        throw std::runtime_error("Missing active shot scene.");
    DmxWriter doc;doc.import(src,input);
    int scene=src[shot].ref("scene");
    QByteArray label="fire_weapon_effects";
    int group=-1;
    for(int id:src[shot].refs("trackGroups"))
        if(id>=0 && src[id].type=="DmeTrackGroup" && src[id].name=="fire_weapon_effects"){group=id;break;}
    bool fresh=group<0;
    if(fresh){
        group=doc.add("DmeTrackGroup",label);
        doc.set(group,"visible",4,flag(true));doc.set(group,"mute",4,flag(false));
        doc.set(group,"volume",3,real(1));doc.set(group,"displayScale",3,real(1));
        doc.appendRefs(src,shot,"trackGroups",{group});
    }
    int parent=node(doc,"DmeDag",label,{});
    QVector<int> children,tracks,clips;
    for(auto &burst:bursts){
        QByteArray name=burst.type.toUtf8();
        int pivot=node(doc,"DmeDag",name,burst.pose);
        int system=node(doc,"DmeGameParticleSystem",name,{});
        children<<pivot;
        doc.set(pivot,"children",15,refs({system}));
        doc.set(system,"particleSystemType",5,doc.text(name));
        doc.set(system,"particleSystemDefinition",1,word(-1));
        doc.set(system,"randomSeed",2,word(1));doc.set(system,"simulationTimeScale",3,real(1));
        QVector<int> points,dags;
        for(int i=0;i<(burst.tracer?2:1);++i){
            ModelPose cp={};if(i)cp.x=600;
            int transform,dag=node(doc,"DmeDag",pointName(i),cp,&transform);
            doc.set(dag,"children",15,word(0));
            dags<<dag;points<<transform;
        }
        doc.set(system,"children",15,indexList(dags));doc.set(system,"controlPoints",15,indexList(points));
        doc.set(system,"controlModels",15,word(0));
        int end=tick+burst.duration;
        clips<<writeParticleTiming(doc,system,{tick,end,tick,tick,tick,end});
    }
    if(!clips.isEmpty()){
        int track=doc.add("DmeTrack","particles");
        doc.set(track,"children",15,indexList(clips));doc.set(track,"clipType",2,word(0));
        doc.set(track,"synched",4,flag(true));doc.set(track,"displayScale",3,real(1));
        doc.set(track,"volume",3,real(1));tracks<<track;
    }
    writeAseFxMedia(doc,parent,group,tick,light,origin,sound,duration,children,tracks);
    doc.set(parent,"children",15,indexList(children));doc.appendRefs(src,scene,"children",{parent});
    if(fresh)doc.set(group,"tracks",15,indexList(tracks));
    else doc.appendRefs(src,group,"tracks",tracks);
    return doc.encode();
}
}

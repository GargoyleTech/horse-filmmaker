// Retail dialogs_qt/tf2items.cpp and tf2items_build.cpp. Resolve each
// field independently, searching inherited prefabs depth first, in order.
namespace TFSchema {
static KeyValues *find(KeyValues *item,const char *key,KeyValues *prefabs,
                       std::set<KeyValues*> &seen,int depth){
    if(!item || depth>32 || !seen.insert(item).second)return nullptr;
    if(auto field=item->FindKey(key,false))return field;
    if(!prefabs)return nullptr;
    std::string names=item->GetString("prefab","");
    for(size_t i=0;i<names.size();){
        auto end=names.find_first_of(" \t",i);
        if(i!=end){
            auto parent=prefabs->FindKey(names.substr(i,end-i).c_str(),false);
            if(auto inherited=find(parent,key,prefabs,seen,depth+1))return inherited;
        }
        if(end==std::string::npos)break;
        i=end+1;
    }
    return nullptr;
}
static int slot(const char *name,const char *region){
    if(!*name || !stricmp(name,"action") || !stricmp(name,"taunt"))return -1;
    if(!stricmp(name,"melee"))return 0;
    if(!stricmp(name,"primary"))return 1;
    if(!stricmp(name,"secondary"))return 2;
    if(!stricmp(name,"building") || !stricmp(name,"pda") || !stricmp(name,"pda2"))return 3;
    if(!stricmp(name,"head"))return 4;
    return !stricmp(region,"medal")?5:6;
}
}
bool QtReadTFItems(void *context,TFItemFn send,void(*language)(void*,const char*,int)){
    if(!g_pFullFileSystem)return false;
    auto catalogKV=new KeyValues("items_game");
    auto ok=catalogKV->LoadFromFile(g_pFullFileSystem,"scripts/items/items_game.txt","GAME");
    auto items=ok?catalogKV->FindKey("items",false):nullptr;
    if(!items){catalogKV->deleteThis();return false;}
    if(auto file=g_pFullFileSystem->Open("resource/tf_items_english.txt","rb","GAME")){
        unsigned bytes=g_pFullFileSystem->Size(file);
        if(bytes && bytes<=32*1024*1024){
            std::vector<char> text(bytes);
            if(g_pFullFileSystem->Read(text.data(),int(bytes),file)==int(bytes))language(context,text.data(),int(bytes));
        }
        g_pFullFileSystem->Close(file);
    }
    auto prefabs=catalogKV->FindKey("prefabs",false);
    for(auto item=items->GetFirstTrueSubKey();item;item=item->GetNextTrueSubKey()){
        auto field=[&](const char *key){
            std::set<KeyValues*> seen;
            return TFSchema::find(item,key,prefabs,seen,0);
        };
        auto value=[&](const char *key){
            auto f=field(key);return f?f->GetString(nullptr,""):"";
        };
        auto kind=value("item_class");
        if(stricmp(kind,"tf_wearable") && stricmp(kind,"saxxy") && stricmp(kind,"tf_powerup_bottle") &&
           strncmp(kind,"tf_weapon_",10))continue;
        int category=TFSchema::slot(value("item_slot"),value("equip_region"));
        if(category<0)continue;
        auto classes=field("used_by_classes");if(!classes)continue;
        auto shared=value("model_player");
        auto paths=*shared?nullptr:field("model_player_per_class");
        if(!*shared && !paths)continue;
        auto name=item->GetString("name","");
        auto token=item->GetString("item_name","");
        for(auto c=classes->GetFirstValue();c;c=c->GetNextValue()){
            if(!c->GetInt())continue;
            auto path=paths?paths->GetString(c->GetName(),""):shared;
            if(*path)send(context,c->GetName(),token,name,path,category);
        }
    }
    catalogKV->deleteThis();return true;
}

// Last-chance Source asset lookup. Never registers archives with the SFM v1 reader.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include "tf2_assets.h"
#include "filesystem/sfm_tf2_model.h"
#include "tier0/icommandline.h"
void TF2ArchiveWarning(const char *message);

namespace {
using Bytes = std::vector<unsigned char>;
struct File {
    HANDLE h;
    DWORD openError;
    mutable DWORD error=0;
    mutable uint64_t size=0;
    explicit File(const std::wstring &name) : h(CreateFileW(name.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT, nullptr)),openError(h==INVALID_HANDLE_VALUE?GetLastError():0) {}
    ~File() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
    File(const File &) = delete;
    File &operator=(const File &) = delete;

    bool covers(uint64_t end) const {
        BY_HANDLE_FILE_INFORMATION info;
        if(h==INVALID_HANDLE_VALUE){error=openError;return false;}
        if(!GetFileInformationByHandle(h,&info)){error=GetLastError();return false;}
        if(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)){
            error=ERROR_INVALID_DATA;return false;
        }
        size=(uint64_t(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
        error=size<end?ERROR_HANDLE_EOF:0;
        return !error;
    }
    bool read(uint64_t offset, void *dest, DWORD bytes) const {
        LARGE_INTEGER position;
        position.QuadPart = offset;
        DWORD got = 0;
        if(!SetFilePointerEx(h,position,nullptr,FILE_BEGIN) || !ReadFile(h,dest,bytes,&got,nullptr)){
            error=GetLastError();return false;
        }
        error=got==bytes?0:ERROR_HANDLE_EOF;
        return !error;
    }
};

void WarnArchive(const std::wstring &archive,const char *phase,const char *member,const File &file,uint64_t end){
    static std::mutex lock;
    static std::set<std::pair<std::wstring,std::string>> warnings;
    {
        std::lock_guard<std::mutex> guard(lock);
        if(warnings.size()>=128 || !warnings.emplace(archive,phase).second)return;
    }
    char path[MAX_PATH*4]={},message[1600];
    WideCharToMultiByte(CP_ACP,0,archive.c_str(),-1,path,sizeof path,nullptr,nullptr);
    _snprintf_s(message,sizeof message,_TRUNCATE,
        "[SFM VPK] '%s', member '%s': %s (Windows code %lu, required end %llu, archive size %llu)",
        path,member?member:"",phase,file.error,(unsigned long long)end,(unsigned long long)file.size);
    TF2ArchiveWarning(message);
}

// Only fixed stems and numeric archive IDs can ever reach CreateFileW.
// Member names are keys, never concatenated with a disk path.
std::wstring ContentRoot(const wchar_t *variable) {
    wchar_t raw[32768];
    const DWORD n = GetEnvironmentVariableW(variable, raw, _countof(raw));
    if (n < 3 || n >= _countof(raw)) return {};
    std::wstring dir(raw, n);
    std::replace(dir.begin(), dir.end(), L'/', L'\\');
    if (!((dir[0] >= 'A' && dir[0] <= 'Z') || (dir[0] >= 'a' && dir[0] <= 'z')) ||
        dir[1] != ':' || dir[2] != L'\\' || dir.find_first_of(L":*?\"<>|", 2) != dir.npos) return {};
    if (dir.back() != L'\\') dir += L'\\';
    for (size_t i = 3; i < dir.size();) {
        size_t end = dir.find(L'\\', i);
        if (end == i || dir[end-1] == L'.' || dir[end-1] == L' ') return {};
        i = end + 1;
    }
    return dir;
}

enum class Origin { Request, TF2Archive, OtherArchive };

bool Normalize(std::string &s, Origin origin) {
    if (s.empty() || s.size() >= MAX_PATH) return false;
    for (char &c : s) {
        if (c == '\\') c = '/';
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if ((unsigned char)c < 32 || strchr(":*?\"<>|", c)) return false;
    }
    for (size_t i = 0; i < s.size();) {
        size_t end = s.find('/', i);
        if (end == s.npos) end = s.size();
        if (end == i || s[end-1] == '.' || s[end-1] == ' ') return false;
        i = end + 1;
    }
    // Weapon taunts use a separate string pool. Ordinary scene lookups must
    // keep resolving to SFM's movie cache, including on the modern profile.
    if (s.compare(0,7,"scenes/")==0) {
        if (origin==Origin::Request) return s==SFM_TF2_WEAPON_SCENES;
        if (origin!=Origin::TF2Archive || s!="scenes/scenes.image" ||
            _stricmp(CommandLine()->ParmValue("-sfm_tf_profile",""),"tf")) return false;
        s=SFM_TF2_WEAPON_SCENES;
        return true;
    }
    // Keep the installed backpack layout separate from SFM's older UI.
    if (s.compare(0,9,"resource/")==0) {
        if (origin==Origin::Request) return s==SFM_TF2_BACKPACK_RES;
        if (origin!=Origin::TF2Archive || s!="resource/ui/econ/backpackpanel.res" ||
            _stricmp(CommandLine()->ParmValue("-sfm_tf_profile",""),"tf")) return false;
        s=SFM_TF2_BACKPACK_RES;
        return true;
    }
    // Index only the weapon and taunt scripts under private keys. Ordinary
    // manifest reads keep their SFM definitions.
    if (s.compare(0,8,"scripts/")==0) {
        static constexpr const char *aliases[] = {
            SFM_TF2_WEAPON_SOUNDS, SFM_TF2_WEAPON_ICONS,
            SFM_TF2_TAUNT_VO, SFM_TF2_TAUNT_VO_HANDMADE,
            SFM_TF2_TAUNT_PLAYER, SFM_TF2_TAUNT_WORKSHOP
        };
        if (origin==Origin::OtherArchive ||
            _stricmp(CommandLine()->ParmValue("-sfm_tf_profile",""),"tf")) return false;
        for (const char *alias : aliases) {
            if (origin==Origin::Request) {
                if (s==alias) return true;
            } else if (s.compare(8, s.npos, alias+sizeof("scripts/__sfm_tf2/")-1)==0) {
                s=alias;
                return true;
            }
        }
        return false;
    }
    size_t dot = s.rfind('.');
    if (dot == s.npos || dot <= s.rfind('/') + 1) return false;
    const std::string ext = s.substr(dot+1);
    if (s.compare(0,7,"models/") == 0)
        return ext == "mdl" || ext == "vvd" || ext == "vtx" || ext == "phy" || ext == "ani";
    if (s.compare(0,10,"particles/")==0) return ext=="pcf";
    if (s.compare(0,6,"sound/")==0) return ext=="wav" || ext=="mp3";
    return s.compare(0,10,"materials/") == 0 && (ext == "vmt" || ext == "vtf");
}

struct Entry {
    unsigned segment;
    uint64_t offset;
    unsigned length;
    Bytes preload;
    bool fromTF2;
    int size() const { return int(length + preload.size()); }
};
struct Index {
    std::vector<std::wstring> segments;
    std::unordered_map<std::string, Entry> assets;
    Index() {
        auto mount = [this](const wchar_t *var, std::initializer_list<const wchar_t *> stems, bool fromTF2 = false) {
            auto root = ContentRoot(var);
            if(root.empty()){
                if(GetEnvironmentVariableW(var,nullptr,0)){
                    char name[64]={};WideCharToMultiByte(CP_ACP,0,var,-1,name,sizeof name,nullptr,nullptr);
                    char message[180];sprintf_s(message,"[SFM VPK] %s does not name an absolute content directory",name);
                    TF2ArchiveWarning(message);
                }
                return;
            }
            bool loaded=false;
            for(auto stem:stems)loaded=load(root+stem, fromTF2) || loaded;
            if(!loaded){
                File first(root+*stems.begin()+L"_dir.vpk");first.covers(12);
                WarnArchive(root+*stems.begin()+L"_dir.vpk","no configured archive directories could be indexed",nullptr,first,12);
            }
        };
        // First key wins. Prefer the CS:GO version of shared asset names in the
        // CSM mod, even when Steam has auto-detected other installed games.
        const bool csm = !_stricmp(CommandLine()->ParmValue("-game", ""), "csm");
        if (csm) mount(L"SFM_CSGO_CONTENT", {L"pak01"});
        mount(L"SFM_TF2_CONTENT", {L"tf2_misc",L"tf2_textures",L"tf2_sound_misc",L"tf2_sound_vo_english"}, true);
        mount(L"SFM_PORTAL2_CONTENT", {L"..\\portal2_dlc2\\pak01",L"..\\portal2_dlc1\\pak01",L"pak01"});
        mount(L"SFM_HL2_CONTENT", {L"hl2_pak",L"hl2_misc",L"hl2_textures",L"hl2_sound_misc",L"hl2_sound_vo_english"});
        if (!csm) mount(L"SFM_CSGO_CONTENT", {L"pak01"});
    }
    bool load(const std::wstring &stem, bool fromTF2);
};

#pragma pack(push,1)
struct Header {
    uint32_t signature, version, tree, data, chunkHashes, checksums, signatureBytes;
};
struct Member {
    uint32_t crc;
    uint16_t preload, archive;
    uint32_t offset, length;
    uint16_t terminator;
};
#pragma pack(pop)
static_assert(sizeof(Header)==28 && sizeof(Member)==18, "VPK2 record layout");

bool Index::load(const std::wstring &stem, bool fromTF2) {
    const std::wstring directory = stem + L"_dir.vpk";
    File file(directory);
    Header h{};
    constexpr DWORD prefix = 12;
    if(file.openError==ERROR_FILE_NOT_FOUND || file.openError==ERROR_PATH_NOT_FOUND)return false;
    if (!file.covers(prefix) || !file.read(0,&h,prefix) || h.signature != 0x55AA1234 ||
        (h.version != 1 && h.version != 2) || !h.tree || h.tree > 64u*1024*1024){
        WarnArchive(directory,"cannot read a supported VPK directory header",nullptr,file,prefix);return false;
    }
    DWORD header = h.version == 1 ? prefix : sizeof(h);
    if (h.version == 2 && !file.read(0,&h,header)){
        WarnArchive(directory,"truncated VPK2 directory header",nullptr,file,header);return false;
    }
    uint64_t dataStart = uint64_t(header)+h.tree;
    const uint64_t end=dataStart+h.data+h.chunkHashes+h.checksums+h.signatureBytes;
    if (!file.covers(end)){WarnArchive(directory,"truncated VPK directory",nullptr,file,end);return false;}
    Bytes tree(h.tree);
    if (!file.read(header,tree.data(),h.tree)){
        WarnArchive(directory,"cannot read the VPK directory tree",nullptr,file,dataStart);return false;
    }
    size_t pos=0;
    auto malformed=[&]{WarnArchive(directory,"malformed VPK directory entry",nullptr,file,header+pos);return false;};
    auto stringField = [&](std::string &dst) {
        if (pos >= tree.size()) return false;
        const unsigned char *start=tree.data()+pos;
        const auto *end=static_cast<const unsigned char *>(memchr(start,0,tree.size()-pos));
        if (!end || end-start >= MAX_PATH) return false;
        dst.assign(reinterpret_cast<const char *>(start),end-start);
        pos += dst.size()+1;
        return true;
    };
    const Origin origin = fromTF2 ? Origin::TF2Archive : Origin::OtherArchive;
    std::unordered_map<unsigned,unsigned> parts;
    std::unordered_map<std::string,Entry> pending;
    std::string ext, path, name;
    for (;;) {
        if (!stringField(ext)) return malformed();
        if (ext.empty()) break;
        for (;;) {
            if (!stringField(path)) return malformed();
            if (path.empty()) break;
            for (;;) {
                if (!stringField(name)) return malformed();
                if (name.empty()) break;
                Member m;
                if (tree.size()-pos < sizeof(m)) return malformed();
                memcpy(&m,tree.data()+pos,sizeof(m));
                pos+=sizeof(m);
                if (m.terminator!=0xffff || tree.size()-pos < m.preload) return malformed();
                auto preload = tree.begin()+pos;
                pos+=m.preload;
                std::string key = path + "/" + name + "." + ext;
                if (!Normalize(key, origin) || m.length > unsigned(INT_MAX)-m.preload) continue;
                uint64_t offset=m.offset;
                if (m.archive==0x7fff) {
                    if (h.version==2 && offset+m.length > h.data) continue;
                    offset+=dataStart;
                    if (h.version==1 && m.length && !file.covers(offset+m.length)) continue;
                }
                auto added=parts.emplace(m.archive, unsigned(segments.size()));
                if (added.second) {
                    wchar_t tail[20];
                    swprintf_s(tail, L"_%03u.vpk", unsigned(m.archive));
                    segments.push_back(m.archive==0x7fff ? directory : stem+tail);
                }
                pending.emplace(std::move(key),Entry{added.first->second,offset,m.length,
                                                      Bytes(preload,preload+m.preload),fromTF2});
            }
        }
    }
    // Publish only after the whole directory parses. Existing keys win.
    for (auto &pair : pending) assets.emplace(pair.first,std::move(pair.second));
    return true;
}

const Index &Directory() {
    static const Index index;
    return index;
}

const Entry *Find(const char *name,const char *pathID) {
    if (!name || (pathID && *pathID && _stricmp(pathID, "GAME"))) return nullptr;
    std::string key(name);
    if (!Normalize(key, Origin::Request)) return nullptr;
    const bool tf2Model = key.compare(0, sizeof(SFM_TF2_MODEL_PREFIX)-1, SFM_TF2_MODEL_PREFIX) == 0;
    const bool tf2Material = key.compare(0, sizeof(SFM_TF2_MATERIAL_PREFIX)-1, SFM_TF2_MATERIAL_PREFIX) == 0;
    if (tf2Model) key.erase(sizeof("models/")-1, sizeof(SFM_TF2_MODEL_PREFIX)-sizeof("models/"));
    // Like the model prefix, the material prefix resolves in every profile: a recorded War Paint
    // finish (and its override VMT) must replay whichever game DLL is loaded.
    if (tf2Material) {
        key.erase(sizeof("materials/")-1, sizeof(SFM_TF2_MATERIAL_PREFIX)-sizeof("materials/"));
    }
    const auto &assets=Directory().assets;
    auto it=assets.find(key);
    return it==assets.end() || ((tf2Model || tf2Material) && !it->second.fromTF2) ? nullptr : &it->second;
}
}

// Optional Qt browser bridge. Keep STL ownership inside the filesystem DLL.
extern "C" __declspec(dllexport) void SFMListFallbackAssets(const char *suffix, void *ctx,
                                                           void (*add)(void *,const char *)) {
    if (!suffix || !add) return;
    const size_t n=strlen(suffix);
    for (const auto &item : Directory().assets) {
        const auto &key=item.first;
        if (key.size()>n && !key.compare(key.size()-n,n,suffix)) add(ctx,key.c_str());
    }
}

struct TF2Asset {
    const Entry &entry;
    File file;
    std::string name;
    int pos=0;
    bool okay=true;
    TF2Asset(const Entry &e,const char *path) : entry(e), file(Directory().segments[e.segment]),name(path) {}
};

TF2Asset *TF2OpenAsset(const char *name,const char *pathID) {
    const Entry *entry=Find(name,pathID);
    if (!entry) return nullptr;
    auto *asset=new TF2Asset(*entry,name);
    if (entry->length && !asset->file.covers(entry->offset+entry->length)) {
        WarnArchive(Directory().segments[entry->segment],"indexed member data unavailable",name,
            asset->file,entry->offset+entry->length);
        delete asset;
        return nullptr;
    }
    return asset;
}

int TF2AssetSize(const char *name,const char *pathID) {
    const Entry *e=Find(name,pathID);
    if (!e) return -1;
    if(e->length){
        const auto &segment=Directory().segments[e->segment];
        File file(segment);
        if(!file.covers(e->offset+e->length)){
            WarnArchive(segment,"indexed member data unavailable",name,file,e->offset+e->length);
            return -1;
        }
    }
    return e->size();
}
int TF2Length(const TF2Asset *a) { return a->entry.size(); }
bool TF2Okay(const TF2Asset *a) { return a->okay; }
int TF2Tell(const TF2Asset *a) { return a->pos; }
void TF2Close(TF2Asset *a) { delete a; }

int TF2Seek(TF2Asset *a,long long offset,int whence) {
    const int end=TF2Length(a);
    int base;
    switch (whence) {
    case SEEK_SET: base=0; break;
    case SEEK_CUR: base=a->pos; break;
    case SEEK_END: base=end; break;
    default: return -1;
    }
    return a->pos=offset < -base ? 0 : offset > end-base ? end : base+int(offset);
}
int TF2Read(TF2Asset *a,void *out,int capacity,int bytes) {
    if (!out || bytes<=0 || !a->okay) return 0;
    if (capacity>=0) bytes=std::min(bytes,capacity);
    const Entry &e=a->entry;
    bytes=std::min(bytes,e.size()-a->pos);
    const int pre=int(e.preload.size());
    const int first=std::min(bytes,std::max(0,pre-a->pos));
    if (first) memcpy(out,e.preload.data()+a->pos,first);
    a->pos+=first;
    if (first<bytes && !a->file.read(e.offset+(a->pos-pre),
                                    static_cast<unsigned char *>(out)+first,bytes-first)) {
        WarnArchive(Directory().segments[e.segment],"indexed member read failed",a->name.c_str(),
            a->file,e.offset+(a->pos-pre)+(bytes-first));
        a->okay=false;
        return first;
    }
    a->pos+=bytes-first;
    return bytes;
}

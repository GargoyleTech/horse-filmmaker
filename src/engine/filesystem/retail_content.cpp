// Content-only fallback for portable x64 builds. Steam need not be running.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <string>

// One Steam library / app manifest detector for the engine and the launcher (launcher_ui.cpp).
#include "sfm_steam_library.h"
#include "tier0/icommandline.h"

namespace {
namespace fs = std::filesystem;
using Path = fs::path;

std::wstring environment(const wchar_t *key){
    return sfm_steam::envVar(key);
}

bool directory(const Path &path){
    return sfm_steam::isDir(path);
}

// <install>/<sub> of a fully installed app, picked by the shared rule (sfm_steam::findApp): a
// fully installed manifest whose <sub> folder exists, in any Steam library. Empty when none is.
Path installedGame(unsigned app,const wchar_t *sub){
    const sfm_steam::Install steam=sfm_steam::detectInstall();
    const sfm_steam::App found=sfm_steam::findApp(steam,app,sub);
    if(!found.fullyInstalled)return {};
    Path game=found.installDir/sub;
    return directory(game)?game:Path();
}

// Retail Source Filmmaker (app 1840) game folder; SFM_RETAIL_GAME names one explicitly.
Path installedSfm(){
    const Path overridePath=environment(L"SFM_RETAIL_GAME");
    if(!overridePath.empty())return fs::absolute(overridePath);
    return installedGame(sfm_steam::kAppSfm,L"game");
}

bool needsContent(const Path &folder){
    if(!fs::exists(folder))return true;
    for(const auto &item:fs::directory_iterator(folder)){
        if(_wcsicmp(item.path().filename().c_str(),L"bin") || !item.is_directory())return false;
    }
    return true;
}
}

// Publishes SFM_<GAME>_CONTENT for an installed game unless the user already set it.
namespace {
// CS:GO Legacy may have no Steam manifest after a CS2 update. The dedicated
// mod records its content-only mount beside gameinfo, never in the registry.
void publishCsmContent() noexcept {
    try {
        if (_stricmp(CommandLine()->ParmValue("-game", ""), "csm") ||
            !environment(L"SFM_CSGO_CONTENT").empty()) return;
        wchar_t exe[MAX_PATH];
        DWORD n = GetModuleFileNameW(nullptr, exe, _countof(exe));
        if (!n || n >= _countof(exe)) return;
        std::string text;
        if (!sfm_steam::readSmallFile(Path(exe).parent_path()/L"csm/csgo_content.txt", text)) return;
        if (text.find('\0') != text.npos) return;
        text.erase(text.find_last_not_of("\r\n") + 1);
        const Path dir = fs::u8path(text);
        if (dir.is_absolute() && dir.root_name().native().size() == 2 &&
            sfm_steam::isFile(dir/L"pak01_dir.vpk"))
            SetEnvironmentVariableW(L"SFM_CSGO_CONTENT", dir.c_str());
    } catch (...) {
        // Missing or malformed configuration leaves the normal SFM mounts intact.
    }
}

void publishContent(const wchar_t *variable, unsigned app, const wchar_t *sub,
                    std::initializer_list<const wchar_t *> required) noexcept {
    try {
        if (!environment(variable).empty()) return;
        const Path content = installedGame(app, sub);
        if (content.empty()) return;
        for (const wchar_t *file : required)
            if (!fs::is_regular_file(content / file)) return;
        SetEnvironmentVariableW(variable, content.c_str());
    } catch (...) {
        return;
    }
}
}

// Publishes SFM_*_CONTENT for tf2_assets.cpp (last-chance fallback lookup only).
extern "C" void SfmMountTfInventoryContent() noexcept {
    publishCsmContent();
    // Required archives must match launcher_ui.cpp kGameSpecs.
    publishContent(L"SFM_TF2_CONTENT", sfm_steam::kAppTf2, L"tf", {L"tf2_misc_dir.vpk", L"tf2_textures_dir.vpk"});
    // Portals recorded in Portal 2 mode replay under any client only with Portal 2's content.
    publishContent(L"SFM_PORTAL2_CONTENT", sfm_steam::kAppPortal2, L"portal2", {L"pak01_dir.vpk"});
}

namespace {
// A gameinfo.txt scripts/stage.py put there (title "Source Filmmaker [...]"), not a retail game's.
bool sfmMod(const Path &folder){
    std::string text;
    return sfm_steam::readSmallFile(folder/L"gameinfo.txt",text) && text.find("Source Filmmaker")!=text.npos;
}

// The retail SFM folder behind the bundled row <path>. force skips the "local folder is empty" test.
bool retailFolder(const char *path,const char *id,char *out,unsigned capacity,bool force) noexcept {
    if(!path || !id || (_stricmp(id,"GAME") && _stricmp(id,"PLATFORM")))return false;
    try{
        wchar_t exe[MAX_PATH];
        DWORD length=GetModuleFileNameW(nullptr,exe,_countof(exe));
        if(!length || length>=_countof(exe))return false;
        const Path root=Path(exe).parent_path();
        Path folder=fs::absolute(path).lexically_normal();
        if(!folder.has_filename())folder=folder.parent_path();
        if(_wcsicmp(folder.parent_path().c_str(),root.c_str()))return false;
        for(auto name:{L"tf",L"tf_movies",L"hl2",L"left4dead2_movies",L"platform"}){
            if(_wcsicmp(folder.filename().c_str(),name))continue;
            if(!_stricmp(id,"PLATFORM") && wcscmp(name,L"platform"))return false;
            if(!force && !needsContent(folder))return false;
            static const Path game=installedSfm();
            if(game.empty() || !_wcsicmp(root.c_str(),game.c_str()))return false;
            Path retail=game/name;
            if(!directory(retail) || needsContent(retail))return false;
            // The engine's search path API uses ANSI paths and MAX_PATH buffers.
            const auto bytes=retail.string();
            if(bytes.size()>=capacity || Path(bytes)!=retail)return false;
            return strcpy_s(out,capacity,bytes.c_str())==0;
        }
    }catch(...){
        // Inaccessible libraries or malformed paths leave the local mounts intact.
    }
    return false;
}
}

// Tail mounts only; never expose retail directories under GAMEBIN, MOD, or DEFAULT_WRITE_PATH.
extern "C" __declspec(dllexport) bool SfmRetailContent(const char *path,const char *id,char *out,unsigned capacity) noexcept {
    return retailFolder(path,id,out,capacity,false);
}

// Return for AddSearchPath tail rows: 0=local only, 1=local + retail out, 2=retail only.
// Keeps the active mod's |gameinfo_path| local, maps bundled tf/hl2 rows to retail SFM,
// and skips other mods' folders.
extern "C" int SfmRetailMount(const char *path,const char *id,bool isMod,bool mounted,char *out,unsigned capacity) noexcept {
    if(!path || !id)return 0;
    bool staged=false,ours=false;
    try{
        const Path folder(path);
        staged=!_stricmp(id,"GAME") && sfm_steam::isFile(folder/L"gameinfo.txt");
        ours=staged && sfmMod(folder);
    }catch(...){
        return 0;
    }
    if(!staged)return retailFolder(path,id,out,capacity,false)?1:0;
    if(isMod && !mounted)return 0;
    if(!retailFolder(path,id,out,capacity,true))return 0;
    return isMod || !ours ? 1 : 2;
}

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "../public/sfm_steam_library.h"

namespace {

// Steam library / app manifest detection, shared with the engine (retail_content.cpp).
namespace steamlib = ::sfm_steam;

QString nativePath(const std::filesystem::path &p) {
    return p.empty() ? QString() : QDir::toNativeSeparators(QString::fromStdWString(p.wstring()));
}

// ---------------------------------------------------------------------------------------------
// Base-game availability. A game is offered only when its binaries are staged and its retail
// content is installed through Steam (or named by its SFM_*_CONTENT override) with the files the
// profile mounts: the engine's SFM_TF2_CONTENT archives (retail_content.cpp requires the same
// tf2_misc and tf2_textures directories as this table), Portal 2's portal2/pak01 and the HL2 VPKs the gameinfo rows name.
// ---------------------------------------------------------------------------------------------
struct GameSpec {
    const char *key;          // combo data / settings value / plan key
    const char *label;        // combo label
    const char *steamName;    // name as shown in Steam
    unsigned appId;           // 0: bundled with SFM, always available
    const char *contentSub;   // folder the override variable names, inside the install folder
    const char *overrideVar;
    const char *binDir;       // client.dll + server.dll, relative to the portable root
    const char *required[4];  // relative to the install folder
};

constexpr GameSpec kGameSpecs[] = {
    {"tf2", "Team Fortress 2 (x64 SDK)", "Team Fortress 2", 440, "tf", "SFM_TF2_CONTENT", "tf/bin",
     {"tf/tf2_misc_dir.vpk", "tf/tf2_textures_dir.vpk", nullptr, nullptr}},
    {"tf_movies", "TF Movies (legacy SFM)", "TF Movies", 0, nullptr, nullptr, "tf_movies/bin",
     {nullptr, nullptr, nullptr, nullptr}},
    {"portal2", "Portal 2 (x64 SDK)", "Portal 2", 620, "portal2", "SFM_PORTAL2_CONTENT", "bin/sdk-games/portal2",
     {"portal2/pak01_dir.vpk", nullptr, nullptr, nullptr}},
    {"hl2", "Half-Life 2: Episodes (x64 SDK)", "Half-Life 2", 220, "hl2", "SFM_HL2_CONTENT", "bin/sdk-games/hl2",
     {"hl2/hl2_misc_dir.vpk", "hl2/hl2_pak_dir.vpk", "hl2/hl2_textures_dir.vpk", nullptr}},
};

// The named game mods. Each exists to run one game, so its base game cannot be changed; usermod and
// any mod a user made run whichever base game is chosen, TF Movies by default.
struct GameMod {
    const char *mod;
    const char *base;
    const char *legacyName;  // folder and --game name before the sfm_ prefix was dropped
};
constexpr GameMod kGameMods[] = {
    {"tf", "tf2", nullptr},
    {"portal2", "portal2", "sfm_portal2"},
    {"hl2", "hl2", "sfm_hl2"},
};
constexpr const char *kDefaultMod = "usermod";
constexpr const char *kDefaultBase = "tf_movies";

// Today's name of a mod: saved settings and shortcuts may still use an sfm_ name.
QString canonicalModName(const QString &mod) {
    for (const GameMod &m : kGameMods) {
        if (!mod.compare(QLatin1String(m.mod), Qt::CaseInsensitive) ||
            (m.legacyName && !mod.compare(QLatin1String(m.legacyName), Qt::CaseInsensitive))) {
            return QString::fromLatin1(m.mod);
        }
    }
    return mod;
}

bool isLegacyModName(const QString &mod) {
    for (const GameMod &m : kGameMods) {
        if (m.legacyName && !mod.compare(QLatin1String(m.legacyName), Qt::CaseInsensitive)) return true;
    }
    return false;
}

// The base game a named mod always runs; empty for usermod and user-made mods.
QString lockedBaseFor(const QString &mod) {
    for (const GameMod &m : kGameMods) {
        if (!mod.compare(QLatin1String(m.mod), Qt::CaseInsensitive)) return QString::fromLatin1(m.base);
    }
    return {};
}

QString dedicatedModFor(const QString &base) {
    for (const GameMod &m : kGameMods) {
        if (base == QLatin1String(m.base)) return QString::fromLatin1(m.mod);
    }
    return QString::fromLatin1(kDefaultMod);
}

// Optional Half-Life 2 extras. Since 2023 app 220 ships both Episodes in its own folder; the
// separate Episode apps (380, 420) install into a "Half-Life 2" folder of whichever Steam library
// they were installed to, which need not be app 220's. Each Episode is taken from the HL2 install
// when its archive is there, else from its own app's install. Mounted when present, never required.
struct Hl2Extra {
    const char *folder;  // content folder inside the install; first component of its rows
    const char *pak;     // archive that proves the Episode is installed
    const char *label;
    unsigned appId;
};
constexpr Hl2Extra kHl2Extras[] = {
    {"episodic", "episodic/ep1_pak_dir.vpk", "Episode One", steamlib::kAppHl2Ep1},
    {"ep2", "ep2/ep2_pak_dir.vpk", "Episode Two", steamlib::kAppHl2Ep2},
};

// Retail rows the launcher writes into SearchPaths, in each game's own search order. They go right
// after the mod's own |gameinfo_path| row, ahead of the bundled tf_movies/tf/left4dead2_movies/hl2
// rows (contentRowsInsertPos).
constexpr const char *kPortal2Rows[] = {"update", "portal2_dlc2", "portal2_dlc1", "portal2"};
constexpr const char *kHl2VpkRows[] = {"ep2/ep2_sound_vo_english_dir.vpk", "ep2/ep2_pak_dir.vpk",
                                       "episodic/ep1_sound_vo_english_dir.vpk", "episodic/ep1_pak_dir.vpk",
                                       "hl2/hl2_sound_vo_english_dir.vpk", "hl2/hl2_pak_dir.vpk",
                                       "hl2/hl2_textures_dir.vpk", "hl2/hl2_sound_misc_dir.vpk",
                                       "hl2/hl2_misc_dir.vpk"};
constexpr const char *kHl2DirRows[] = {"ep2", "episodic", "hl2"};

struct GameStatus {
    const GameSpec *spec = nullptr;
    bool built = false;
    bool available = false;
    QString source;      // "steam", "manual", "override", "bundled" or empty when unavailable
    QString reason;      // why it is unavailable, or a warning when it is available
    QString installDir;  // the game's install folder (parent of contentDir)
    QString contentDir;
    bool manifestFound = false;
    unsigned stateFlags = 0;
    QStringList missing;
    QStringList extras;
    // Content folder (an extra's folder, e.g. "episodic") -> the install folder that provides it,
    // when that is not installDir. Rows under any other folder resolve against installDir.
    QList<QPair<QString, QString>> partInstalls;
    // Steam install folder names (lower case) of this game and its extras, as manifests name them.
    QStringList steamFolders;
};

QString canonicalBaseGame(const QString &baseGame) {
    const QString b = baseGame.trimmed().toLower();
    if (b == QLatin1String("tf") || b == QLatin1String("tf2")) {
        return QStringLiteral("tf2");
    }
    if (b == QLatin1String("tf_movies") || b == QLatin1String("portal2") || b == QLatin1String("hl2")) {
        return b;
    }
    return {};
}

// Install folders the user set (sfm_launcher.ini [InstallDirs]), by game key or kSfmKey. They win
// over Steam detection and lose to the SFM_*_CONTENT / SFM_RETAIL_GAME environment variables.
using InstallDirs = QMap<QString, QString>;
constexpr const char *kSfmKey = "sfm";
constexpr const char *kInstallDirKeys[] = {"sfm", "tf2", "portal2", "hl2"};

InstallDirs loadInstallDirs(const QSettings &settings) {
    InstallDirs dirs;
    for (const char *key : kInstallDirKeys) {
        const QString dir = settings.value(QStringLiteral("InstallDirs/") + QLatin1String(key)).toString().trimmed();
        if (!dir.isEmpty()) dirs[QString::fromLatin1(key)] = dir;
    }
    return dirs;
}

void saveInstallDirs(QSettings &settings, const InstallDirs &dirs) {
    for (const char *key : kInstallDirKeys) {
        const QString name = QStringLiteral("InstallDirs/") + QLatin1String(key);
        const QString dir = dirs.value(QString::fromLatin1(key));
        dir.isEmpty() ? settings.remove(name) : settings.setValue(name, dir);
    }
}

// Retail Source Filmmaker (app 1840): TF Movies' content and every mod's bundled rows. The engine
// mounts it by itself (retail_content.cpp installedSfm) by the same rule.
struct SfmStatus {
    bool found = false;
    QString source;   // "steam", "manual" or "override"
    QString gameDir;  // its game folder, SFM_RETAIL_GAME
    QString reason;
};

struct GameAvailability {
    steamlib::Install steam;
    InstallDirs dirs;
    SfmStatus sfm;
    std::vector<GameStatus> games;

    const GameStatus *find(const QString &baseGame) const {
        const QString key = canonicalBaseGame(baseGame);
        for (const GameStatus &g : games) {
            if (key == QLatin1String(g.spec->key)) {
                return &g;
            }
        }
        return nullptr;
    }
};

std::filesystem::path relPath(const char *rel) {
    std::filesystem::path p(QString::fromLatin1(rel).toStdWString());
    p.make_preferred();
    return p;
}

std::wstring wideLatin1(const char *s) {
    return QString::fromLatin1(s).toStdWString();
}

QString folderKey(const std::filesystem::path &install) {
    return QString::fromStdWString(install.filename().wstring()).toLower();
}

void checkGameFiles(GameStatus &g, const std::filesystem::path &install, const steamlib::Install &steam) {
    for (const char *rel : g.spec->required) {
        if (rel && !steamlib::isFile(install / relPath(rel))) {
            g.missing << QDir::toNativeSeparators(QString::fromLatin1(rel));
        }
    }
    if (qstrcmp(g.spec->key, "hl2")) {
        return;
    }
    for (const Hl2Extra &extra : kHl2Extras) {
        if (steamlib::isFile(install / relPath(extra.pak))) {
            g.extras << QString::fromLatin1(extra.label);
            continue;
        }
        if (steam.roots.empty()) {
            continue;
        }
        // The Episode's own app, in any library: only a fully installed copy with its archive.
        const steamlib::App app = steamlib::findApp(steam, extra.appId, wideLatin1(extra.folder).c_str());
        if (!app.fullyInstalled || !steamlib::isFile(app.installDir / relPath(extra.pak))) {
            continue;
        }
        g.extras << QString::fromLatin1(extra.label);
        g.partInstalls.append({QString::fromLatin1(extra.folder), nativePath(app.installDir)});
        const QString key = folderKey(app.installDir);
        if (!g.steamFolders.contains(key)) {
            g.steamFolders << key;
        }
    }
}

// The install folder a user picked: the folder itself, or its parent when they picked the content
// folder inside it (Portal 2/portal2, SourceFilmmaker/game). Empty when it is neither.
std::filesystem::path manualInstall(const QString &dir, const char *contentSub) {
    std::filesystem::path p = std::filesystem::path(dir.toStdWString()).lexically_normal();
    if (!p.has_filename()) {
        p = p.parent_path();
    }
    if (!p.is_absolute()) {
        return {};
    }
    if (steamlib::isDir(p / relPath(contentSub))) {
        return p;
    }
    const bool isContent = !QString::fromStdWString(p.filename().wstring()).compare(QLatin1String(contentSub), Qt::CaseInsensitive);
    return isContent && steamlib::isDir(p) ? p.parent_path() : std::filesystem::path();
}

const GameSpec *gameSpec(const QString &key) {
    for (const GameSpec &s : kGameSpecs) {
        if (key == QLatin1String(s.key)) return &s;
    }
    return nullptr;
}

QString installDirName(const QString &key) {
    const GameSpec *s = gameSpec(key);
    return s ? QString::fromLatin1(s->steamName) : QStringLiteral("Source Filmmaker");
}

// Why a user-set folder cannot be used; empty when it can.
QString manualDirProblem(const QString &key, const QString &dir) {
    const GameSpec *s = gameSpec(key);
    const QString name = installDirName(key);
    const QString shown = QDir::toNativeSeparators(dir);
    const char *sub = s ? s->contentSub : "game";
    const std::filesystem::path install = manualInstall(dir, sub);
    if (install.empty()) {
        return QStringLiteral("The folder set for %1 has no %2 folder (%3)").arg(name, QLatin1String(sub), shown);
    }
    QStringList missing;
    if (!s) {
        if (!steamlib::isDir(install / "game" / "tf_movies")) missing << QStringLiteral("game\\tf_movies");
    } else {
        for (const char *rel : s->required) {
            if (rel && !steamlib::isFile(install / relPath(rel))) {
                missing << QDir::toNativeSeparators(QString::fromLatin1(rel));
            }
        }
    }
    return missing.isEmpty() ? QString()
                             : QStringLiteral("The folder set for %1 is missing %2 (%3)")
                                   .arg(name, missing.join(QStringLiteral(", ")), shown);
}

SfmStatus detectSfm(const steamlib::Install &steam, const InstallDirs &dirs) {
    SfmStatus s;
    const std::wstring overridden = steamlib::envVar(L"SFM_RETAIL_GAME");
    const QString manual = dirs.value(QString::fromLatin1(kSfmKey));
    if (!overridden.empty()) {
        s.source = QStringLiteral("override");
        s.found = steamlib::isDir(overridden);
        s.gameDir = nativePath(overridden);
        if (!s.found) s.reason = QStringLiteral("SFM_RETAIL_GAME does not name an existing folder (%1)").arg(s.gameDir);
    } else if (!manual.isEmpty()) {
        s.source = QStringLiteral("manual");
        s.reason = manualDirProblem(QString::fromLatin1(kSfmKey), manual);
        s.found = s.reason.isEmpty();
        if (s.found) s.gameDir = nativePath(manualInstall(manual, "game") / "game");
    } else {
        const steamlib::App app = steamlib::findApp(steam, steamlib::kAppSfm, L"game");
        s.found = app.manifestFound && app.fullyInstalled && steamlib::isDir(app.installDir / "game");
        if (s.found) {
            s.source = QStringLiteral("steam");
            s.gameDir = nativePath(app.installDir / "game");
        } else {
            s.reason = QStringLiteral("Install Source Filmmaker in Steam");
        }
    }
    return s;
}

void evaluateSteamGame(GameStatus &g, const steamlib::Install &steam, const InstallDirs &dirs) {
    namespace fs = std::filesystem;
    const GameSpec &s = *g.spec;
    const QString name = QString::fromLatin1(s.steamName);
    const QString var = QString::fromLatin1(s.overrideVar);
    const std::wstring overridden = steamlib::envVar(var.toStdWString().c_str());
    if (!overridden.empty()) {
        // An explicit content folder counts as installed: it is the documented way to use a copy
        // Steam does not manage. Missing archives are reported, not enforced.
        fs::path content = fs::path(overridden).lexically_normal();
        if (!content.has_filename()) {
            content = content.parent_path();
        }
        if (!content.is_absolute() || !steamlib::isDir(content)) {
            g.reason = QStringLiteral("%1 does not name an existing folder (%2)")
                           .arg(var, QString::fromStdWString(overridden));
            return;
        }
        g.available = true;
        g.source = QStringLiteral("override");
        g.contentDir = nativePath(content);
        g.installDir = nativePath(content.parent_path());
        checkGameFiles(g, content.parent_path(), steam);
        if (!g.missing.isEmpty()) {
            g.reason = QStringLiteral("%1 folder is missing %2").arg(var, g.missing.join(QStringLiteral(", ")));
        }
        return;
    }
    const QString manual = dirs.value(QString::fromLatin1(s.key));
    if (!manual.isEmpty()) {
        // A folder set in the launcher must hold the real game: a wrong one is reported, never
        // silently replaced by the Steam copy.
        g.reason = manualDirProblem(QString::fromLatin1(s.key), manual);
        if (!g.reason.isEmpty()) {
            return;
        }
        const fs::path install = manualInstall(manual, s.contentSub);
        g.installDir = nativePath(install);
        g.contentDir = nativePath(install / relPath(s.contentSub));
        checkGameFiles(g, install, steam);
        g.available = true;
        g.source = QStringLiteral("manual");
        return;
    }
    if (steam.roots.empty()) {
        g.reason = QStringLiteral("Install %1 in Steam (Steam was not found)").arg(name);
        return;
    }
    // Same pick as the engine: a fully installed copy whose content folder exists wins over stale manifests.
    const std::wstring contentSub = s.contentSub ? wideLatin1(s.contentSub) : std::wstring();
    const steamlib::App app = steamlib::findApp(steam, s.appId, contentSub.empty() ? nullptr : contentSub.c_str());
    g.manifestFound = app.manifestFound;
    g.stateFlags = app.stateFlags;
    if (!app.manifestFound) {
        g.reason = QStringLiteral("Install %1 in Steam").arg(name);
        return;
    }
    g.installDir = nativePath(app.installDir);
    g.contentDir = nativePath(app.installDir / relPath(s.contentSub));
    if (!app.fullyInstalled) {
        g.reason = QStringLiteral("Finish installing or updating %1 in Steam (StateFlags %2)").arg(name).arg(app.stateFlags);
        return;
    }
    g.steamFolders << folderKey(app.installDir);
    checkGameFiles(g, app.installDir, steam);
    if (!g.missing.isEmpty()) {
        g.reason = QStringLiteral("%1 is missing %2; verify its files in Steam").arg(name, g.missing.join(QStringLiteral(", ")));
        return;
    }
    g.available = true;
    g.source = QStringLiteral("steam");
}

bool binariesStaged(const QString &rootDir, const char *binDir) {
    const QString dir = rootDir + QLatin1Char('/') + QLatin1String(binDir);
    return QFileInfo::exists(dir + QStringLiteral("/client.dll")) && QFileInfo::exists(dir + QStringLiteral("/server.dll"));
}

GameAvailability detectGames(const QString &rootDir, const InstallDirs &dirs) {
    GameAvailability av;
    av.dirs = dirs;
    try {
        av.steam = steamlib::detectInstall();
    } catch (...) {
        av.steam = steamlib::Install();
    }
    try {
        av.sfm = detectSfm(av.steam, dirs);
    } catch (...) {
        av.sfm = SfmStatus();
        av.sfm.reason = QStringLiteral("Could not read the Steam library");
    }
    for (const GameSpec &spec : kGameSpecs) {
        GameStatus g;
        g.spec = &spec;
        g.built = binariesStaged(rootDir, spec.binDir);
        if (!spec.appId) {
            // TF Movies is SFM's own content: always offered, so there is always something to run.
            g.available = true;
            g.source = QStringLiteral("bundled");
            if (!g.built) {
                g.reason = QStringLiteral("%1/client.dll or server.dll is missing").arg(QLatin1String(spec.binDir));
            } else if (!av.sfm.found) {
                g.reason = QStringLiteral("retail Source Filmmaker's content was not found (%1)").arg(av.sfm.reason);
            }
            av.games.push_back(std::move(g));
            continue;
        }
        try {
            evaluateSteamGame(g, av.steam, dirs);
        } catch (...) {
            g.available = false;
            g.source.clear();
            g.reason = QStringLiteral("Could not read the Steam library");
        }
        if (g.available && !g.built) {
            g.available = false;
            g.source.clear();
            g.reason = QStringLiteral("Not built in this copy (%1/client.dll or server.dll is missing)").arg(QLatin1String(spec.binDir));
        }
        av.games.push_back(std::move(g));
    }
    return av;
}

QString unavailableMessage(const GameStatus &g) {
    QString msg = QStringLiteral("%1 is not available: %2.").arg(QLatin1String(g.spec->steamName), g.reason);
    if (g.spec->overrideVar && g.built) {
        msg += QStringLiteral(" To use a copy Steam does not manage, set its folder under Install Folders.");
    }
    return msg;
}

QString availabilityDescription(const GameStatus &g) {
    if (!g.available) {
        return unavailableMessage(g);
    }
    QString text;
    if (g.source == QLatin1String("bundled")) {
        text = QStringLiteral("Bundled with Source Filmmaker.");
    } else if (g.source == QLatin1String("override")) {
        text = QStringLiteral("Content from %1: %2").arg(QLatin1String(g.spec->overrideVar), g.contentDir);
    } else if (g.source == QLatin1String("manual")) {
        text = QStringLiteral("Install folder set by you: %1").arg(g.installDir);
    } else {
        text = QStringLiteral("Installed through Steam: %1").arg(g.installDir);
    }
    if (!g.extras.isEmpty()) {
        text += QStringLiteral("\nIncludes ") + g.extras.join(QStringLiteral(", "));
    }
    if (!g.reason.isEmpty()) {
        text += QStringLiteral("\nWarning: ") + g.reason;
    }
    return text;
}

struct BaseGameChoice {
    bool ok = true;
    QString error;    // explicit choice that cannot launch
    QString notice;   // a saved choice was replaced
    QString requested;
};

// Explicit choices (--base-game, or --game tf/portal2/hl2 without one) fail when the game is
// unavailable. A saved preference falls back to TF Movies with a notice; the built-in default
// (no saved preference) falls back silently.
BaseGameChoice resolveBaseGame(QString &baseGame, QString &modName, const GameAvailability &av,
                               bool explicitChoice, bool savedChoice) {
    BaseGameChoice r;
    r.requested = baseGame;
    const GameStatus *g = av.find(baseGame);
    if (g && g->available) {
        return r;
    }
    const QString why = g ? unavailableMessage(*g)
                          : QStringLiteral("Unknown base game '%1' (expected tf2, tf, tf_movies, portal2 or hl2).").arg(baseGame);
    if (explicitChoice) {
        r.ok = false;
        r.error = why;
        return r;
    }
    baseGame = QString::fromLatin1(kDefaultBase);
    QString droppedMod;
    if (!lockedBaseFor(modName).isEmpty()) {
        // Those mods exist only to host their game; TF Movies runs in usermod.
        droppedMod = modName;
        modName = QString::fromLatin1(kDefaultMod);
    }
    if (savedChoice) {
        r.notice = why + QStringLiteral(" Using TF Movies instead.");
        if (!droppedMod.isEmpty()) {
            r.notice += QStringLiteral(" The %1 mod needs that game, so usermod is selected.").arg(droppedMod);
        }
    }
    return r;
}

bool isSteamProcessRunning(const QString &binDir) {
    // 1. Prefer SteamAPI_IsSteamRunning() if steam_api64.dll is available
    HMODULE steamMod = GetModuleHandleW(L"steam_api64.dll");
    bool loadedHere = false;
    if (!steamMod && !binDir.isEmpty()) {
        std::wstring dllPath = QDir::toNativeSeparators(binDir + "/steam_api64.dll").toStdWString();
        steamMod = LoadLibraryW(dllPath.c_str());
        loadedHere = (steamMod != nullptr);
    }
    if (steamMod) {
        using IsRunningFn = bool(__cdecl *)();
        auto fn = reinterpret_cast<IsRunningFn>(GetProcAddress(steamMod, "SteamAPI_IsSteamRunning"));
        if (fn) {
            bool running = fn();
            if (loadedHere) {
                FreeLibrary(steamMod);
            }
            if (running) {
                return true;
            }
        } else if (loadedHere) {
            FreeLibrary(steamMod);
        }
    }

    // 2. Fallback registry ActiveProcess check (pid alive and non-zero)
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", 0, KEY_READ, &key) == ERROR_SUCCESS) {
        DWORD pid = 0;
        DWORD size = sizeof(pid);
        DWORD type = 0;
        LSTATUS st = RegQueryValueExW(key, L"pid", nullptr, &type, reinterpret_cast<LPBYTE>(&pid), &size);
        RegCloseKey(key);
        if (st == ERROR_SUCCESS && type == REG_DWORD && pid != 0) {
            HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            if (proc) {
                DWORD exitCode = 0;
                BOOL ok = GetExitCodeProcess(proc, &exitCode);
                CloseHandle(proc);
                if (ok && exitCode == STILL_ACTIVE) {
                    return true;
                }
            }
        }
    }
    return false;
}

QStringList splitCustomArgs(const QString &text) {
    QStringList out;
    QString cur;
    bool inQuotes = false;
    for (QChar ch : text) {
        if (ch == '"') {
            inQuotes = !inQuotes;
        } else if (ch.isSpace() && !inQuotes) {
            if (!cur.isEmpty()) {
                out.append(cur);
                cur.clear();
            }
        } else {
            cur.append(ch);
        }
    }
    if (!cur.isEmpty()) {
        out.append(cur);
    }
    return out;
}

QString findSdkGamesGameBin(const QString &baseGame) {
    const QString key = canonicalBaseGame(baseGame);
    if (key == QLatin1String("portal2")) {
        return QStringLiteral("bin/sdk-games/portal2");
    }
    if (key == QLatin1String("hl2")) {
        return QStringLiteral("bin/sdk-games/hl2");
    }
    return QStringLiteral("bin/sdk-games/tf2");
}

// Retail content rows for a base game, from the folder the availability check validated.
QStringList contentRowsFor(const GameStatus *g) {
    QStringList rows;
    if (!g || !g->available || g->installDir.isEmpty()) {
        return rows;
    }
    const QDir install(g->installDir);
    if (!qstrcmp(g->spec->key, "portal2")) {
        // Portal 2's own search order (portal2/gameinfo.txt): update, DLC2, DLC1, portal2. Each folder
        // holds loose files (e.g. scripts/vscripts/transitions/*.txt the client needs) and its pak01 VPK.
        for (const char *sub : kPortal2Rows) {
            const QString dir = QDir::toNativeSeparators(install.filePath(QLatin1String(sub)));
            if (QFileInfo(dir).isDir()) rows << dir;
        }
    } else if (!qstrcmp(g->spec->key, "hl2")) {
        // Half-Life 2 + Episodes, as ep2/gameinfo.txt mounts them: the named VPKs first (scripts and
        // other game data live only in hl2_misc / ep*_pak), then the loose ep2, episodic and hl2 folders.
        // An Episode installed as its own app in another library resolves against that install.
        auto installFor = [&](const char *rel) {
            const QString folder = QString::fromLatin1(rel).section(QLatin1Char('/'), 0, 0);
            for (const auto &part : g->partInstalls) {
                if (!part.first.compare(folder, Qt::CaseInsensitive)) {
                    return QDir(part.second);
                }
            }
            return install;
        };
        for (const char *vpk : kHl2VpkRows) {
            const QString file = QDir::toNativeSeparators(installFor(vpk).filePath(QLatin1String(vpk)));
            if (QFileInfo(file).isFile()) rows << file;
        }
        for (const char *sub : kHl2DirRows) {
            const QString dir = QDir::toNativeSeparators(installFor(sub).filePath(QLatin1String(sub)));
            if (QFileInfo(dir).isDir()) rows << dir;
        }
    }
    return rows;
}

// Steam install folder names (lower case) whose rows count as launcher-managed for a game: the
// default name plus every folder its Steam manifests (and its Episodes' manifests) named today.
// Override folders are deliberately not added; their rows are recognised only as today's rows.
QStringList managedFolders(const GameStatus *g, const char *defaultFolder) {
    QStringList folders{QString::fromLatin1(defaultFolder)};
    if (g) {
        for (const QString &f : g->steamFolders) {
            if (!f.isEmpty() && !folders.contains(f)) folders << f;
        }
    }
    return folders;
}

// A Game row this launcher (or an older one, or tests/sfm_game.py) appended for Portal 2 or HL2:
// an absolute path that is one of today's rows, or ends in a Steam install folder name plus one
// of the row tails. Relative rows and anything else a user wrote stay untouched.
bool isManagedContentRow(QString path, const QStringList &knownRows, const QStringList &portal2Folders,
                         const QStringList &hl2Folders) {
    path = QDir::toNativeSeparators(path.trimmed());
    while (path.size() > 3 && path.endsWith(QLatin1Char('\\'))) {
        path.chop(1);
    }
    for (const QString &row : knownRows) {
        if (!path.compare(row, Qt::CaseInsensitive)) {
            return true;
        }
    }
    const QString lower = path.toLower();
    const bool absolute = (lower.size() > 3 && lower.at(0).isLetter() && lower.at(1) == QLatin1Char(':') &&
                           lower.at(2) == QLatin1Char('\\')) || lower.startsWith(QLatin1String("\\\\"));
    if (!absolute) {
        return false;
    }
    auto tailIs = [&](const QStringList &folders, const char *tail) {
        const QString t = QDir::toNativeSeparators(QString::fromLatin1(tail));
        for (const QString &folder : folders) {
            if (lower.endsWith(QStringLiteral("\\%1\\%2").arg(folder, t))) return true;
        }
        return false;
    };
    for (const char *t : kPortal2Rows) {
        if (tailIs(portal2Folders, t)) return true;
    }
    for (const char *t : kHl2VpkRows) {
        if (tailIs(hl2Folders, t)) return true;
    }
    for (const char *t : kHl2DirRows) {
        if (tailIs(hl2Folders, t)) return true;
    }
    return false;
}

// Folders and VPKs the user mounts in every mod (sfm_launcher.ini [Mounts]).
struct UserMount {
    QString path;
    bool enabled = true;
    bool overrides = false;  // above the base game's rows instead of below everything
};

QList<UserMount> loadMounts(QSettings &settings) {
    QList<UserMount> mounts;
    const int n = settings.beginReadArray(QStringLiteral("Mounts"));
    for (int i = 0; i < n; ++i) {
        settings.setArrayIndex(i);
        UserMount m;
        m.path = settings.value(QStringLiteral("Path")).toString().trimmed();
        m.enabled = settings.value(QStringLiteral("Enabled"), true).toBool();
        m.overrides = settings.value(QStringLiteral("Override"), false).toBool();
        if (!m.path.isEmpty()) mounts << m;
    }
    settings.endArray();
    return mounts;
}

void saveMounts(QSettings &settings, const QList<UserMount> &mounts) {
    settings.remove(QStringLiteral("Mounts"));
    settings.beginWriteArray(QStringLiteral("Mounts"), int(mounts.size()));
    for (int i = 0; i < mounts.size(); ++i) {
        settings.setArrayIndex(i);
        settings.setValue(QStringLiteral("Path"), mounts[i].path);
        settings.setValue(QStringLiteral("Enabled"), mounts[i].enabled);
        settings.setValue(QStringLiteral("Override"), mounts[i].overrides);
    }
    settings.endArray();
}

bool isVpkPath(const QString &path) {
    return path.endsWith(QLatin1String(".vpk"), Qt::CaseInsensitive);
}

// Absolute native path without a trailing separator; a VPK part (_003.vpk) becomes its _dir.vpk.
QString cleanMountPath(const QString &path) {
    QString p = QDir::cleanPath(QDir::fromNativeSeparators(path.trimmed()));
    static const QRegularExpression partRe(QStringLiteral("_\\d{3}\\.vpk$"), QRegularExpression::CaseInsensitiveOption);
    p.replace(partRe, QStringLiteral("_dir.vpk"));
    return QDir::toNativeSeparators(p);
}

// Why the engine could not mount this path; empty when it can. Such mounts are kept but not written.
QString mountProblem(const QString &path) {
    if (!QDir::isAbsolutePath(path)) {
        return QStringLiteral("Not a full path");
    }
    // The engine's search paths are ANSI and MAX_PATH long; braces would end the SearchPaths block.
    for (const QChar c : path) {
        if (c.unicode() < 32 || c.unicode() > 126 || c == QLatin1Char('"') || c == QLatin1Char('{') || c == QLatin1Char('}')) {
            return QStringLiteral("The engine cannot mount paths with the character %1").arg(c);
        }
    }
    if (path.size() > 200) {
        return QStringLiteral("Path is too long for the engine");
    }
    if (isVpkPath(path)) {
        if (!path.endsWith(QLatin1String("_dir.vpk"), Qt::CaseInsensitive)) {
            return QStringLiteral("Only *_dir.vpk archives can be mounted");
        }
        return QFileInfo(path).isFile() ? QString() : QStringLiteral("File not found");
    }
    return QFileInfo(path).isDir() ? QString() : QStringLiteral("Folder not found");
}

// What the user should know about a mount that works.
QString mountNote(const QString &path) {
    if (isVpkPath(path)) {
        return QStringLiteral("VPK archive");
    }
    const QDir dir(path);
    if (dir.exists(QStringLiteral("pak01_dir.vpk"))) {
        return QStringLiteral("Its pak01 VPK outranks all loose files, whatever the order here");
    }
    for (const char *sub : {"materials", "models", "maps", "sound", "particles", "scripts", "scenes", "resource", "cfg", "elements", "media"}) {
        if (dir.exists(QLatin1String(sub))) return QStringLiteral("Folder");
    }
    return QStringLiteral("No materials, models, maps or sound folder here: is this the right level?");
}

// Marks the rows the launcher owns, so the next launch can replace them whatever they name.
constexpr const char *kRowMarker = "// SFM Launcher";

QString gameRow(const QString &path) {
    return QStringLiteral("\t\t\tGame\t\t\"%1\"\t%2\n").arg(path, QLatin1String(kRowMarker));
}

QString userMountRows(const QList<UserMount> &mounts, bool overrides) {
    QString rows;
    for (const UserMount &m : mounts) {
        const QString path = cleanMountPath(m.path);
        if (m.enabled && m.overrides == overrides && mountProblem(path).isEmpty()) rows += gameRow(path);
    }
    return rows;
}

// Where syncGameInfoContent puts the retail rows: right after the mod's own |gameinfo_path| row, so
// the mod's SFM overrides stay first and the retail game outranks the bundled rows (with the retail
// rows last, names Portal 2 or HL2 share with TF, such as materials/console/background01, resolved
// to TF's copy). Without that row: before the first Game row of SearchPaths, else at its end.
// -1 when the file has no SearchPaths block.
qsizetype contentRowsInsertPos(const QString &text) {
    static const QRegularExpression blockRe(QStringLiteral(R"RE(SearchPaths\s*\{([^}]*\n)[ \t]*\})RE"));
    const QRegularExpressionMatch block = blockRe.match(text);
    if (!block.hasMatch()) {
        return -1;
    }
    const QString body = block.captured(1);
    const qsizetype begin = block.capturedStart(1);
    static const QRegularExpression modRowRe(QStringLiteral(R"RE(^[ \t]*Game[ \t]+"?\|gameinfo_path\|[^\r\n]*\r?\n)RE"),
                                             QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch m = modRowRe.match(body);
    if (m.hasMatch()) {
        return begin + m.capturedEnd();
    }
    static const QRegularExpression firstGameRe(QStringLiteral(R"RE(^[ \t]*Game[ \t]+)RE"),
                                                QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
    m = firstGameRe.match(body);
    return m.hasMatch() ? begin + m.capturedStart() : block.capturedEnd(1);
}

// End of the SearchPaths block, after its last row; -1 without one.
qsizetype searchPathsEnd(const QString &text) {
    static const QRegularExpression blockRe(QStringLiteral(R"RE(SearchPaths\s*\{([^}]*\n)[ \t]*\})RE"));
    const QRegularExpressionMatch block = blockRe.match(text);
    return block.hasMatch() ? block.capturedEnd(1) : -1;
}

// Makes <mod>/gameinfo.txt mount exactly the selected base game's retail content plus the user's
// mounts: overriding ones above the game's rows, the others after every bundled row. Rows written
// for a previous launch are removed first (by kRowMarker, or by path for launchers that did not mark
// them), then today's rows are inserted at contentRowsInsertPos, so a file an older launcher wrote
// with the retail rows last is reordered on the next launch and an up-to-date file is left alone. TF profiles pick their GAMEBIN from
// -sfm_tf_profile (filesystem_init.cpp), so only Portal 2 and HL2 rewrite GameBin.
bool syncGameInfoContent(const QString &gameInfoPath, const QString &baseGame, const GameAvailability &av,
                         const QList<UserMount> &mounts) {
    QFile in(gameInfoPath);
    if (!in.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    const QString text = QString::fromUtf8(in.readAll());
    in.close();

    const QString key = canonicalBaseGame(baseGame);
    const bool sdkGame = key == QLatin1String("portal2") || key == QLatin1String("hl2");
    QString updated = text;
    if (sdkGame) {
        const QString desiredGameBin = findSdkGamesGameBin(key);
        static const QRegularExpression gameBinRe(QStringLiteral(R"RE((^[ \t]*GameBin[ \t]+)"?[^"\r\n]+"?([ \t]*\r?\n))RE"),
                                                  QRegularExpression::MultilineOption);
        if (gameBinRe.match(updated).hasMatch()) {
            updated.replace(gameBinRe, QStringLiteral("\\1\"%1\"\\2").arg(desiredGameBin));
        } else {
            static const QRegularExpression spRe(QStringLiteral(R"((SearchPaths[ \t]*\r?\n[ \t]*\{[ \t]*\r?\n))"));
            auto m = spRe.match(updated);
            if (m.hasMatch()) {
                updated.replace(m.capturedStart(), m.capturedLength(),
                                m.captured(1) + QStringLiteral("\t\t\tGameBin\t\t\"%1\"\n").arg(desiredGameBin));
            }
        }
    }

    static const QRegularExpression markedRowRe(
        QStringLiteral(R"RE(^[ \t]*Game[ \t]+"[^"\r\n]*"[ \t]*%1[ \t]*\r?\n)RE").arg(QRegularExpression::escape(QLatin1String(kRowMarker))),
        QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
    updated.remove(markedRowRe);

    // Older launchers appended Portal 2's pak01_dir.vpk itself as a Game path. The filesystem treats
    // a Game path as a directory (it mounts <dir>/pak01_dir.vpk on its own), so that row mounted
    // nothing; drop it.
    static const QRegularExpression staleVpkRe(QStringLiteral(R"RE(^[ \t]*Game[ \t]+"[^"\r\n]*[\\/]pak01_dir\.vpk"[ \t]*\r?\n)RE"),
                                               QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
    updated.remove(staleVpkRe);

    QStringList knownRows = contentRowsFor(av.find(QStringLiteral("portal2")));
    knownRows << contentRowsFor(av.find(QStringLiteral("hl2")));
    const QStringList portal2Folders = managedFolders(av.find(QStringLiteral("portal2")), "portal 2");
    const QStringList hl2Folders = managedFolders(av.find(QStringLiteral("hl2")), "half-life 2");
    static const QRegularExpression gameRowRe(QStringLiteral(R"RE(^[ \t]*Game[ \t]+"([^"\r\n]*)"[^\r\n]*\r?\n)RE"),
                                              QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
    QString stripped;
    qsizetype last = 0;
    for (auto it = gameRowRe.globalMatch(updated); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        if (isManagedContentRow(m.captured(1), knownRows, portal2Folders, hl2Folders)) {
            stripped += updated.mid(last, m.capturedStart() - last);
            last = m.capturedEnd();
        }
    }
    stripped += updated.mid(last);
    updated = stripped;

    const QString below = userMountRows(mounts, false);
    if (!below.isEmpty()) {
        const qsizetype at = searchPathsEnd(updated);
        if (at >= 0) {
            updated.insert(at, below);
        }
    }

    // Overriding mounts, then the base game's content rows in the game's own search order, ahead of
    // the bundled rows.
    QString rows = userMountRows(mounts, true);
    if (sdkGame) {
        for (const QString &row : contentRowsFor(av.find(key))) {
            rows += gameRow(row);
        }
    }
    if (!rows.isEmpty()) {
        const qsizetype at = contentRowsInsertPos(updated);
        if (at >= 0) {
            updated.insert(at, rows);
        }
    }

    if (updated == text) {
        return true;
    }

    QSaveFile out(gameInfoPath);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    out.write(updated.toUtf8());
    return out.commit();
}

struct LaunchConfig {
    QString rootDir;
    QString modName;
    QString baseGame;
    QString editorMode;     // "qt" or "vgui"
    QString sessionPath;
    QString customArgs;
    bool forceNoSteam = false;
    bool dx11 = false;
    bool skipHiddenPresent = false;
    bool noMouse = false;
    bool sfmHome = true;
    QString userBase;       // base game chosen for usermod and user-made mods; what gets saved
    QList<UserMount> mounts;
};

// Variables that tell the engine about folders the user set. It finds Steam installs by itself, and
// variables that are already set win (detectGames never reports "manual" for those).
QList<QPair<QString, QString>> contentEnvironment(const GameAvailability &av) {
    QList<QPair<QString, QString>> env;
    if (av.sfm.found && av.sfm.source == QLatin1String("manual")) {
        env.append({QStringLiteral("SFM_RETAIL_GAME"), av.sfm.gameDir});
    }
    for (const GameStatus &g : av.games) {
        if (g.source == QLatin1String("manual")) {
            env.append({QString::fromLatin1(g.spec->overrideVar), g.contentDir});
        }
    }
    return env;
}

// Fold old hand-written switches into the Graphics API setting before applying CLI
// overrides. Otherwise a saved -dx11 could defeat an explicit --dx9.
void loadRendererPreference(LaunchConfig &cfg, const QSettings &settings) {
    cfg.dx11 = settings.value("Launch/DX11", false).toBool();
    auto args = splitCustomArgs(cfg.customArgs);
    if (!args.contains("-dx11", Qt::CaseInsensitive) && !args.contains("-dx9", Qt::CaseInsensitive))
        return;
    cfg.dx11 = !args.contains("-dx9", Qt::CaseInsensitive);
    QStringList keep;
    for (const QString &arg : args) {
        if (arg.compare("-dx11", Qt::CaseInsensitive) && arg.compare("-dx9", Qt::CaseInsensitive)) {
            keep << (arg.contains(QRegularExpression("\\s")) ? '"' + arg + '"' : arg);
        }
    }
    cfg.customArgs = keep.join(' ');
}

struct LaunchPlan {
    QString executable;
    QString workingDir;
    QStringList args;
    bool steamRunning = false;
    bool willWarnNoSteam = false;
    bool nosteamAdded = false;
};

LaunchPlan buildLaunchPlan(const LaunchConfig &cfg) {
    LaunchPlan plan;
    plan.executable = QDir::toNativeSeparators(cfg.rootDir + "/sfm.exe");
    plan.workingDir = QDir::toNativeSeparators(cfg.rootDir);

    QStringList extra = splitCustomArgs(cfg.customArgs);
    bool explicitNoSteam = cfg.forceNoSteam || extra.contains("-nosteam", Qt::CaseInsensitive);
    plan.steamRunning = isSteamProcessRunning(cfg.rootDir + "/bin");

    QStringList &a = plan.args;
    a << "-game" << cfg.modName;
    const QString baseKey = canonicalBaseGame(cfg.baseGame);
    if (baseKey == QLatin1String("tf2") || baseKey == QLatin1String("tf_movies")) {
        a << "-sfm_tf_profile" << (baseKey == QLatin1String("tf_movies") ? "tf_movies" : "tf");
    }

    auto hasAnyArg = [&](std::initializer_list<const char *> needles) {
        for (const char *n : needles) {
            if (extra.contains(QLatin1String(n), Qt::CaseInsensitive)) {
                return true;
            }
        }
        return false;
    };

    for (const char *flag : {"-novid", "-nohltv", "-noreplay", "-nopreloadmodels", "-norebuildaudiocache"}) {
        if (!extra.contains(QLatin1String(flag), Qt::CaseInsensitive)) {
            a << QLatin1String(flag);
        }
    }
    if (!hasAnyArg({"-fullscreen", "-window", "-windowed", "-sw", "-startwindowed"})) {
        a << "-windowed";
    }
    if (!hasAnyArg({"-w", "-width", "-h", "-height"})) {
        a << "-w" << "1280" << "-h" << "720";
    }

    if (cfg.dx11 && !hasAnyArg({"-dx11", "-dx9"})) {
        a << "-dx11";
    }
    if (cfg.sfmHome) {
        a << "-sfm_home";
    }
    if (cfg.editorMode == "vgui") {
        a << "-sfm_vgui";
    } else if (cfg.editorMode == "vgui_modern") {
        a << "-sfm_vgui_modern" << "-sfmclientparticles"
          << "+mat_hdr_level" << "3" << "+mat_focus_sleep" << "0" << "+fps_max" << "120";
    } else {
        a << "-sfm_externalcursor" << "-sfmclientparticles"
          << "+mat_hdr_level" << "3" << "+mat_focus_sleep" << "0" << "+fps_max" << "120";
    }
    if (cfg.skipHiddenPresent) {
        a << "-sfm_skip_hidden_present";
    }
    if (cfg.noMouse) {
        a << "-nomouse";
    }
    if (!cfg.sessionPath.isEmpty()) {
        a << "-sfm_loadsession" << QDir::toNativeSeparators(cfg.sessionPath);
    }
    a << extra;

    if (explicitNoSteam) {
        if (!a.contains("-nosteam", Qt::CaseInsensitive)) {
            a << "-nosteam";
        }
        plan.nosteamAdded = true;
        plan.willWarnNoSteam = false;
    } else if (!plan.steamRunning) {
        a << "-nosteam";
        plan.nosteamAdded = true;
        plan.willWarnNoSteam = true;
    }

    return plan;
}

class GameInfoDialog final : public QDialog {
public:
    explicit GameInfoDialog(const QString &gameInfoPath, QWidget *parent = nullptr)
        : QDialog(parent), m_path(gameInfoPath) {
        setWindowTitle(tr("Edit gameinfo.txt"));
        resize(640, 480);

        auto *lay = new QVBoxLayout(this);
        auto *lbl = new QLabel(QDir::toNativeSeparators(gameInfoPath), this);
        lay->addWidget(lbl);

        m_edit = new QPlainTextEdit(this);
        QFile f(gameInfoPath);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            m_edit->setPlainText(QString::fromUtf8(f.readAll()));
        }
        lay->addWidget(m_edit, 1);

        auto *btns = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        connect(btns, &QDialogButtonBox::accepted, this, &GameInfoDialog::saveAndAccept);
        connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
        lay->addWidget(btns);
    }

private:
    void saveAndAccept() {
        QSaveFile f(m_path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(this, tr("Save Failed"), tr("Could not write %1").arg(m_path));
            return;
        }
        f.write(m_edit->toPlainText().toUtf8());
        if (!f.commit()) {
            QMessageBox::warning(this, tr("Save Failed"), tr("Could not commit %1").arg(m_path));
            return;
        }
        accept();
    }

    QString m_path;
    QPlainTextEdit *m_edit = nullptr;
};

// The four built-in base games (choose which one is mounted, never remove) and the user's own mounts.
class MountEditorDialog final : public QDialog {
public:
    MountEditorDialog(const GameAvailability &av, const QString &baseGame, const QList<UserMount> &mounts, QWidget *parent = nullptr)
        : QDialog(parent) {
        setWindowTitle(tr("Mounts"));
        resize(760, 560);
        auto *lay = new QVBoxLayout(this);

        auto *baseGroup = new QGroupBox(tr("Base game (built in)"), this);
        auto *baseLay = new QVBoxLayout(baseGroup);
        for (const GameStatus &g : av.games) {
            const QString key = QString::fromLatin1(g.spec->key);
            auto *radio = new QRadioButton(QString::fromLatin1(g.spec->label), baseGroup);
            radio->setEnabled(g.available);
            radio->setChecked(g.available && key == canonicalBaseGame(baseGame));
            radio->setToolTip(availabilityDescription(g));
            const bool bundled = !g.spec->appId;
            const unsigned appId = bundled ? steamlib::kAppSfm : g.spec->appId;
            const QString where = !g.reason.isEmpty() ? g.reason : bundled ? av.sfm.gameDir : g.installDir;
            auto *lbl = new QLabel(tr("App %1: %2").arg(appId).arg(where), baseGroup);
            lbl->setWordWrap(true);
            lbl->setStyleSheet(QStringLiteral("color: #aeb5bd; font-size: 9pt; font-weight: 400; margin-left: 22px;"));
            baseLay->addWidget(radio);
            baseLay->addWidget(lbl);
            m_bases.append({key, radio});
        }
        lay->addWidget(baseGroup);

        auto *userGroup = new QGroupBox(tr("Your mounts (used by every mod)"), this);
        auto *userLay = new QVBoxLayout(userGroup);
        m_tree = new QTreeWidget(userGroup);
        m_tree->setRootIsDecorated(false);
        m_tree->setHeaderLabels({tr("Folder or VPK"), tr("Override game"), tr("Status")});
        m_tree->setColumnWidth(0, 360);
        m_tree->setColumnWidth(1, 110);
        userLay->addWidget(m_tree, 1);
        auto *hint = new QLabel(tr("Higher in the list wins. Mounts load after the game and SFM's own content unless "
                                   "Override game is ticked, which puts them above it. The mod's own folder comes before both. "
                                   "A pak01_dir.vpk inside any mounted folder beats every loose file."), userGroup);
        hint->setWordWrap(true);
        hint->setStyleSheet(QStringLiteral("color: #aeb5bd; font-size: 9pt; font-weight: 400;"));
        userLay->addWidget(hint);
        auto *row = new QHBoxLayout();
        auto button = [&](const QString &text, auto fn) {
            auto *b = new QPushButton(text, userGroup);
            b->setAutoDefault(false);
            connect(b, &QPushButton::clicked, this, fn);
            row->addWidget(b);
            return b;
        };
        button(tr("Add Folder..."), [this] {
            addPath(QFileDialog::getExistingDirectory(this, tr("Mount a content folder (the one holding materials, models...)")));
        });
        button(tr("Add VPK..."), [this] {
            addPath(QFileDialog::getOpenFileName(this, tr("Mount a VPK archive"), QString(), tr("VPK archives (*.vpk)")));
        });
        row->addStretch(1);
        m_up = button(tr("Move Up"), [this] { move(-1); });
        m_down = button(tr("Move Down"), [this] { move(1); });
        m_remove = button(tr("Remove"), [this] {
            delete m_tree->currentItem();
            updateButtons();
        });
        userLay->addLayout(row);
        lay->addWidget(userGroup, 1);

        for (const UserMount &m : mounts) {
            addItem(m);
        }
        connect(m_tree, &QTreeWidget::currentItemChanged, this, [this] { updateButtons(); });
        updateButtons();

        auto *btns = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
        lay->addWidget(btns);
    }

    QString baseGame() const {
        for (const auto &b : m_bases) {
            if (b.second->isChecked()) return b.first;
        }
        return QString::fromLatin1(kDefaultBase);
    }

    QList<UserMount> mounts() const {
        QList<UserMount> out;
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
            const QTreeWidgetItem *item = m_tree->topLevelItem(i);
            out.append({item->text(0), item->checkState(0) == Qt::Checked, item->checkState(1) == Qt::Checked});
        }
        return out;
    }

    QJsonObject state() const {
        QJsonArray bases, user;
        for (const auto &b : m_bases) {
            bases.append(QJsonObject{{"key", b.first}, {"enabled", b.second->isEnabled()}, {"selected", b.second->isChecked()}});
        }
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
            const QTreeWidgetItem *item = m_tree->topLevelItem(i);
            user.append(QJsonObject{{"path", item->text(0)}, {"enabled", item->checkState(0) == Qt::Checked},
                                    {"override", item->checkState(1) == Qt::Checked}, {"status", item->text(2)}});
        }
        return QJsonObject{{"base_games", bases}, {"mounts", user}};
    }

private:
    void addItem(const UserMount &m) {
        const QString path = cleanMountPath(m.path);
        const QString problem = mountProblem(path);
        auto *item = new QTreeWidgetItem(m_tree, {path, QString(), problem.isEmpty() ? mountNote(path) : tr("Not mounted: %1").arg(problem)});
        item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        item->setCheckState(0, m.enabled ? Qt::Checked : Qt::Unchecked);
        item->setCheckState(1, m.overrides ? Qt::Checked : Qt::Unchecked);
        for (int c : {0, 2}) item->setToolTip(c, item->text(c));
    }

    void addPath(const QString &picked) {
        if (picked.isEmpty()) {
            return;
        }
        const QString path = cleanMountPath(picked);
        const QString problem = mountProblem(path);
        if (!problem.isEmpty()) {
            QMessageBox::warning(this, tr("Cannot Mount"), QStringLiteral("%1\n\n%2").arg(path, problem));
            return;
        }
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i) {
            if (!m_tree->topLevelItem(i)->text(0).compare(path, Qt::CaseInsensitive)) {
                m_tree->setCurrentItem(m_tree->topLevelItem(i));
                return;
            }
        }
        addItem({path, true, false});
        m_tree->setCurrentItem(m_tree->topLevelItem(m_tree->topLevelItemCount() - 1));
    }

    void move(int delta) {
        const int i = m_tree->indexOfTopLevelItem(m_tree->currentItem());
        const int to = i + delta;
        if (i < 0 || to < 0 || to >= m_tree->topLevelItemCount()) {
            return;
        }
        QTreeWidgetItem *item = m_tree->takeTopLevelItem(i);
        m_tree->insertTopLevelItem(to, item);
        m_tree->setCurrentItem(item);
    }

    void updateButtons() {
        const int i = m_tree->indexOfTopLevelItem(m_tree->currentItem());
        m_remove->setEnabled(i >= 0);
        m_up->setEnabled(i > 0);
        m_down->setEnabled(i >= 0 && i + 1 < m_tree->topLevelItemCount());
    }

    QList<QPair<QString, QRadioButton *>> m_bases;
    QTreeWidget *m_tree = nullptr;
    QPushButton *m_up = nullptr;
    QPushButton *m_down = nullptr;
    QPushButton *m_remove = nullptr;
};

// Install folders for copies Steam does not know about. Blank means automatic.
class InstallDirsDialog final : public QDialog {
public:
    explicit InstallDirsDialog(const GameAvailability &av, QWidget *parent = nullptr) : QDialog(parent) {
        setWindowTitle(tr("Install Folders"));
        resize(680, 240);
        auto *lay = new QVBoxLayout(this);
        auto *hint = new QLabel(tr("Leave a folder blank to find the game through Steam."), this);
        lay->addWidget(hint);
        auto *form = new QFormLayout();
        lay->addLayout(form);
        // What blank would give, whatever is set now.
        const GameAvailability automatic = detectGames(QString(), InstallDirs());
        for (const char *k : kInstallDirKeys) {
            const QString key = QString::fromLatin1(k);
            const GameSpec *spec = gameSpec(key);
            const GameStatus *g = automatic.find(key);
            const QString found = spec ? (g && !g->contentDir.isEmpty() ? g->installDir : QString())
                                       : automatic.sfm.found ? QFileInfo(automatic.sfm.gameDir).absolutePath() : QString();
            auto *row = new QHBoxLayout();
            auto *edit = new QLineEdit(av.dirs.value(key), this);
            edit->setPlaceholderText(found.isEmpty() ? tr("Not found through Steam") : tr("Automatic: %1").arg(QDir::toNativeSeparators(found)));
            const QString var = spec ? QString::fromLatin1(spec->overrideVar) : QStringLiteral("SFM_RETAIL_GAME");
            auto *browse = new QPushButton(tr("Browse..."), this);
            browse->setAutoDefault(false);
            if (qEnvironmentVariableIsSet(var.toLatin1().constData())) {
                edit->setEnabled(false);
                browse->setEnabled(false);
                edit->setToolTip(tr("The %1 environment variable is set and takes precedence.").arg(var));
            }
            connect(browse, &QPushButton::clicked, this, [this, edit, key, found] {
                const QString start = edit->text().isEmpty() ? found : edit->text();
                const QString dir = QFileDialog::getExistingDirectory(this, tr("%1 install folder").arg(installDirName(key)), start);
                if (!dir.isEmpty()) edit->setText(QDir::toNativeSeparators(dir));
            });
            row->addWidget(edit, 1);
            row->addWidget(browse);
            form->addRow(tr("%1 (%2):").arg(installDirName(key)).arg(spec ? spec->appId : steamlib::kAppSfm), row);
            m_edits.append({key, edit});
        }
        lay->addStretch(1);
        auto *btns = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        connect(btns, &QDialogButtonBox::accepted, this, [this] {
            const InstallDirs d = dirs();
            QStringList problems;
            for (auto it = d.begin(); it != d.end(); ++it) {
                const QString problem = manualDirProblem(it.key(), it.value());
                if (!problem.isEmpty()) problems << problem;
            }
            if (problems.isEmpty()) {
                accept();
            } else {
                QMessageBox::warning(this, tr("Install Folders"), problems.join(QStringLiteral("\n\n")));
            }
        });
        connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
        lay->addWidget(btns);
    }

    InstallDirs dirs() const {
        InstallDirs d;
        for (const auto &e : m_edits) {
            const QString text = e.second->text().trimmed();
            if (!text.isEmpty()) d[e.first] = QDir::toNativeSeparators(text);
        }
        return d;
    }

private:
    QList<QPair<QString, QLineEdit *>> m_edits;
};

class SfmLauncherWindow final : public QWidget {
public:
    explicit SfmLauncherWindow(const QString &rootDir, const LaunchConfig &initial, GameAvailability availability,
                               const QString &notice, QWidget *parent = nullptr)
        : QWidget(parent), m_rootDir(rootDir), m_settings(rootDir + "/sfm_launcher.ini", QSettings::IniFormat),
          m_av(std::move(availability)) {
        setWindowTitle(QStringLiteral("Source Filmmaker x64 Launcher"));
        setMinimumWidth(600);

        const QString iconPath = m_rootDir + "/bin/assets/images/sdklauncher/sdklauncher_app.png";
        if (QFileInfo::exists(iconPath)) {
            setWindowIcon(QIcon(iconPath));
        }

        setStyleSheet(QStringLiteral(
            "QWidget { background-color: #202123; color: #e6e7e9; font-family: 'Segoe UI'; font-size: 10pt; }"
            "QGroupBox { border: 1px solid #35373c; border-radius: 6px; margin-top: 10px; padding-top: 10px; font-weight: 600; }"
            "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: #c7ccd1; }"
            "QComboBox, QLineEdit, QPlainTextEdit { background-color: #2a2c30; border: 1px solid #3e4147; border-radius: 4px; padding: 5px 8px; color: #f0f1f3; }"
            "QComboBox:disabled, QLineEdit:disabled, QRadioButton:disabled, QPushButton:disabled { color: #7b818a; }"
            "QTreeWidget { background-color: #2a2c30; border: 1px solid #3e4147; border-radius: 4px; }"
            "QHeaderView::section { background-color: #25272b; color: #c7ccd1; border: none; padding: 4px 6px; }"
            "QPushButton { background-color: #32353b; border: 1px solid #454952; border-radius: 4px; padding: 6px 12px; }"
            "QPushButton:hover { background-color: #3d4149; }"
            "QPushButton#LaunchBtn { background-color: #efab46; color: #191a1c; font-weight: 700; font-size: 11pt; border: none; padding: 10px 20px; border-radius: 5px; }"
            "QPushButton#LaunchBtn:hover { background-color: #f6bc63; }"
            "QMenuBar { background-color: #18191b; color: #d8dade; }"
            "QMenuBar::item:selected { background-color: #2e3137; }"
            "QMenu { background-color: #25272b; color: #e6e7e9; border: 1px solid #3d4147; }"
            "QMenu::item:selected { background-color: #3b4048; }"
            "QLabel#Notice { background-color: #3a2f1c; color: #f3c27a; border: 1px solid #6b5228; border-radius: 4px; padding: 6px 8px; }"
        ));

        auto *outer = new QVBoxLayout(this);
        outer->setContentsMargins(0, 0, 0, 0);

        // Tools menu bar
        auto *menuBar = new QMenuBar(this);
        auto *toolsMenu = menuBar->addMenu(tr("&Tools"));
        toolsMenu->addAction(tr("Open Portable Build Folder"), [this] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(m_rootDir));
        });
        toolsMenu->addAction(tr("Mounts..."), [this] { editMounts(); });
        toolsMenu->addAction(tr("Install Folders..."), [this] { editInstallDirs(); });
        toolsMenu->addAction(tr("Edit Selected Mod gameinfo.txt..."), [this] {
            editSelectedGameInfo();
        });
        toolsMenu->addAction(tr("Show Launch Command Line"), [this] {
            LaunchPlan p = buildLaunchPlan(currentConfig());
            QMessageBox::information(this, tr("Launch Command"),
                                     p.executable + QStringLiteral(" ") + p.args.join(QLatin1Char(' ')));
        });
        toolsMenu->addSeparator();
        toolsMenu->addAction(tr("Refresh Steam & Mod Discovery"), [this] { refreshDiscovery(); });
        outer->addWidget(menuBar);

        auto *body = new QVBoxLayout();
        body->setContentsMargins(16, 12, 16, 16);
        body->setSpacing(12);
        outer->addLayout(body);

        // Header banner
        auto *headerRow = new QHBoxLayout();
        const QString logoPath = m_rootDir + "/bin/assets/sdklauncher/images/sfm_logo.png";
        if (QFileInfo::exists(logoPath)) {
            auto *logoLbl = new QLabel(this);
            QPixmap pix(logoPath);
            logoLbl->setPixmap(pix.scaledToHeight(42, Qt::SmoothTransformation));
            headerRow->addWidget(logoLbl);
        }
        auto *titleBox = new QVBoxLayout();
        auto *titleLbl = new QLabel(QStringLiteral("Source Filmmaker x64"), this);
        titleLbl->setStyleSheet(QStringLiteral("font-size: 15pt; font-weight: 700; color: #ffffff;"));
        m_steamStatusLbl = new QLabel(this);
        titleBox->addWidget(titleLbl);
        titleBox->addWidget(m_steamStatusLbl);
        headerRow->addLayout(titleBox, 1);
        body->addLayout(headerRow);

        // Fallback / availability notices (hidden while empty)
        m_noticeLbl = new QLabel(this);
        m_noticeLbl->setObjectName(QStringLiteral("Notice"));
        m_noticeLbl->setWordWrap(true);
        m_noticeLbl->setVisible(false);
        body->addWidget(m_noticeLbl);

        // Game & Editor Configuration
        auto *cfgGroup = new QGroupBox(tr("Configuration"), this);
        auto *form = new QFormLayout(cfgGroup);

        auto *modRow = new QHBoxLayout();
        m_modCombo = new QComboBox(this);
        auto *editGiBtn = new QPushButton(tr("Edit gameinfo.txt"), this);
        connect(editGiBtn, &QPushButton::clicked, this, [this] { editSelectedGameInfo(); });
        modRow->addWidget(m_modCombo, 1);
        modRow->addWidget(editGiBtn);
        form->addRow(tr("Active Mod:"), modRow);

        // Every base game is listed; those whose retail content is not installed are disabled and
        // say why. TF Movies (SFM's own content) is always selectable.
        m_baseGameCombo = new QComboBox(this);
        populateBaseGames();
        form->addRow(tr("Base Game:"), m_baseGameCombo);

        auto *contentRow = new QHBoxLayout();
        auto *mountsBtn = new QPushButton(tr("Mounts..."), this);
        connect(mountsBtn, &QPushButton::clicked, this, [this] { editMounts(); });
        auto *dirsBtn = new QPushButton(tr("Install Folders..."), this);
        connect(dirsBtn, &QPushButton::clicked, this, [this] { editInstallDirs(); });
        contentRow->addWidget(mountsBtn);
        contentRow->addWidget(dirsBtn);
        contentRow->addStretch(1);
        form->addRow(tr("Content:"), contentRow);

        m_editorCombo = new QComboBox(this);
        m_editorCombo->addItem(tr("Qt 6 Editor (Default)"), QStringLiteral("qt"));
        if (QFileInfo::exists(m_rootDir + "/bin/sfm_vgui.dll")) {
            m_editorCombo->addItem(tr("Modern VGUI Editor (-sfm_vgui_modern)"), QStringLiteral("vgui_modern"));
        }
        if (QFileInfo::exists(m_rootDir + "/bin/tools/ifm_vgui.dll")) {
            m_editorCombo->addItem(tr("Legacy VGUI Fallback (-sfm_vgui)"), QStringLiteral("vgui"));
        }
        form->addRow(tr("Editor Mode:"), m_editorCombo);

        m_apiCombo = new QComboBox(this);
        m_apiCombo->addItem(tr("Direct3D 9"), QStringLiteral("dx9"));
        m_apiCombo->addItem(tr("Direct3D 11"), QStringLiteral("dx11"));
        form->addRow(tr("Graphics API:"), m_apiCombo);

        auto *sessRow = new QHBoxLayout();
        m_sessionEdit = new QLineEdit(this);
        m_sessionEdit->setPlaceholderText(tr("Optional session .dmx file to load on startup"));
        auto *browseSessBtn = new QPushButton(tr("Browse..."), this);
        connect(browseSessBtn, &QPushButton::clicked, this, [this] {
            QString f = QFileDialog::getOpenFileName(this, tr("Select SFM Session"), m_rootDir, tr("DMX Sessions (*.dmx);;All Files (*.*)"));
            if (!f.isEmpty()) {
                m_sessionEdit->setText(QDir::toNativeSeparators(f));
            }
        });
        sessRow->addWidget(m_sessionEdit, 1);
        sessRow->addWidget(browseSessBtn);
        form->addRow(tr("Session File:"), sessRow);

        m_customArgsEdit = new QLineEdit(this);
        m_customArgsEdit->setPlaceholderText(tr("Additional engine flags (e.g. -window -w 1600 -h 900)"));
        form->addRow(tr("Extra Arguments:"), m_customArgsEdit);

        body->addWidget(cfgGroup);

        // Runtime options
        auto *optsGroup = new QGroupBox(tr("Runtime & Compatibility"), this);
        auto *optsLay = new QVBoxLayout(optsGroup);
        m_homeCheck = new QCheckBox(tr("Use SFM layout presets (-sfm_home)"), this);
        m_noSteamCheck = new QCheckBox(tr("Force offline mode (-nosteam)"), this);
        m_skipPresentCheck = new QCheckBox(tr("Skip hidden viewport present (-sfm_skip_hidden_present)"), this);
        m_noMouseCheck = new QCheckBox(tr("Disable raw game mouse capture (-nomouse)"), this);
        optsLay->addWidget(m_homeCheck);
        optsLay->addWidget(m_noSteamCheck);
        optsLay->addWidget(m_skipPresentCheck);
        optsLay->addWidget(m_noMouseCheck);
        body->addWidget(optsGroup);

        // Discovered Steam assets
        auto *steamGroup = new QGroupBox(tr("Discovered Steam Content"), this);
        auto *steamLay = new QVBoxLayout(steamGroup);
        m_discoveryLbl = new QLabel(this);
        m_discoveryLbl->setWordWrap(true);
        m_discoveryLbl->setStyleSheet(QStringLiteral("color: #aeb5bd; font-size: 9pt;"));
        steamLay->addWidget(m_discoveryLbl);
        body->addWidget(steamGroup);

        // Bottom bar
        auto *bottomRow = new QHBoxLayout();
        bottomRow->addStretch(1);
        auto *launchBtn = new QPushButton(tr("Launch Source Filmmaker"), this);
        launchBtn->setObjectName(QStringLiteral("LaunchBtn"));
        connect(launchBtn, &QPushButton::clicked, this, &SfmLauncherWindow::onLaunchClicked);
        bottomRow->addWidget(launchBtn);
        body->addLayout(bottomRow);

        populateMods();
        loadFromSettings(initial);
        refreshSteamStatus();
        setNotice(notice);

        connect(m_modCombo, QOverload<int>::of(&QComboBox::activated), this, [this](int) { setNotice(QString()); });
        connect(m_modCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { applyModBase(); });
        // Only reachable for usermod and user-made mods: the named game mods disable the list.
        connect(m_baseGameCombo, QOverload<int>::of(&QComboBox::activated), this, [this](int) {
            m_userBase = m_baseGameCombo->currentData().toString();
            setNotice(QString());
        });
    }

    // --print-ui-state: what the GUI offers, so tests can check the combo boxes against detection.
    QJsonObject uiState() const {
        auto dump = [](const QComboBox *combo) {
            QJsonArray items;
            const auto *model = qobject_cast<const QStandardItemModel *>(combo->model());
            for (int i = 0; i < combo->count(); ++i) {
                const QStandardItem *item = model ? model->item(i) : nullptr;
                QJsonObject o;
                o["key"] = combo->itemData(i).toString();
                o["text"] = combo->itemText(i);
                o["enabled"] = item ? item->isEnabled() : true;
                o["tooltip"] = combo->itemData(i, Qt::ToolTipRole).toString();
                items.append(o);
            }
            return items;
        };
        QJsonObject obj;
        obj["base_games"] = dump(m_baseGameCombo);
        obj["base_game"] = m_baseGameCombo->currentData().toString();
        obj["base_game_locked"] = !m_baseGameCombo->isEnabled();
        obj["graphics_apis"] = dump(m_apiCombo);
        obj["graphics_api"] = m_apiCombo->currentData().toString();
        obj["mount_editor"] = MountEditorDialog(m_av, m_baseGameCombo->currentData().toString(), m_mounts).state();
        obj["mods"] = dump(m_modCombo);
        obj["mod"] = m_modCombo->currentData().toString();
        obj["notice"] = m_noticeLbl->isVisibleTo(this) ? m_noticeLbl->text() : QString();
        return obj;
    }

    // Final gate for every launch path (GUI button and --direct): re-checks the selected base game,
    // then makes the mod's gameinfo.txt mount exactly that game's content and the user's mounts.
    static bool executeLaunch(const LaunchConfig &cfg, const GameAvailability &av, QWidget *dialogParent) {
        if (!QFileInfo::exists(cfg.rootDir + "/sfm.exe")) {
            QMessageBox::critical(dialogParent, QObject::tr("Missing Executable"),
                                  QObject::tr("Could not find sfm.exe in:\n%1").arg(QDir::toNativeSeparators(cfg.rootDir)));
            return false;
        }

        const GameStatus *base = av.find(cfg.baseGame);
        if (!base || !base->available) {
            QMessageBox::critical(dialogParent, QObject::tr("Base Game Unavailable"),
                                  base ? unavailableMessage(*base)
                                       : QObject::tr("Unknown base game '%1'.").arg(cfg.baseGame));
            return false;
        }

        const QString giPath = cfg.rootDir + "/" + cfg.modName + "/gameinfo.txt";
        if (QFileInfo::exists(giPath)) {
            syncGameInfoContent(giPath, cfg.baseGame, av, cfg.mounts);
        }

        LaunchPlan plan = buildLaunchPlan(cfg);
        if (plan.willWarnNoSteam) {
            QMessageBox::warning(
                dialogParent,
                QObject::tr("Steam Not Running"),
                QObject::tr("Steam does not appear to be running on this machine.\n\nSource Filmmaker will automatically launch in -nosteam mode."),
                QMessageBox::Ok
            );
        }

        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        for (const char *k : {"VGAME", "VMOD", "VPROJECT", "VTOOLS"}) {
            env.remove(QLatin1String(k));
        }
        for (const auto &var : contentEnvironment(av)) {
            env.insert(var.first, var.second);
        }
        const QString binDir = QDir::toNativeSeparators(cfg.rootDir + "/bin");
        const QString oldPath = env.value(QStringLiteral("PATH"));
        env.insert(QStringLiteral("PATH"), oldPath.isEmpty() ? binDir : (binDir + QLatin1Char(';') + oldPath));

        QProcess proc;
        proc.setProgram(plan.executable);
        proc.setArguments(plan.args);
        proc.setWorkingDirectory(plan.workingDir);
        proc.setProcessEnvironment(env);

        qint64 pid = 0;
        if (!proc.startDetached(&pid)) {
            QMessageBox::critical(dialogParent, QObject::tr("Launch Failed"),
                                  QObject::tr("Failed to start:\n%1").arg(plan.executable));
            return false;
        }
        return true;
    }

private:
    void setNotice(const QString &text) {
        m_noticeLbl->setText(text);
        m_noticeLbl->setVisible(!text.isEmpty());
    }

    bool isBaseGameEnabled(int idx) const {
        const auto *model = qobject_cast<const QStandardItemModel *>(m_baseGameCombo->model());
        const QStandardItem *item = model ? model->item(idx) : nullptr;
        return idx >= 0 && (!item || item->isEnabled());
    }

    bool selectBaseGame(const QString &baseGame) {
        const int idx = m_baseGameCombo->findData(canonicalBaseGame(baseGame));
        if (idx < 0 || !isBaseGameEnabled(idx)) {
            return false;
        }
        m_baseGameCombo->setCurrentIndex(idx);
        return true;
    }

    // A named game mod shows its own game and locks the list; other mods get the user's choice back.
    void applyModBase() {
        const QString mod = m_modCombo->currentData().toString();
        const QString locked = lockedBaseFor(mod);
        m_baseGameCombo->setEnabled(locked.isEmpty());
        m_baseGameCombo->setToolTip(locked.isEmpty() ? QString() : tr("The %1 mod always runs this game. Use usermod to choose.").arg(mod));
        if (!selectBaseGame(locked.isEmpty() ? m_userBase : locked)) {
            selectBaseGame(QString::fromLatin1(kDefaultBase));
        }
    }

    void refreshDiscovery() {
        m_av = detectGames(m_rootDir, m_av.dirs);
        populateBaseGames();
        populateMods();
        refreshSteamStatus();
    }

    void editMounts() {
        const QString base = m_baseGameCombo->currentData().toString();
        MountEditorDialog dlg(m_av, base, m_mounts, this);
        if (dlg.exec() != QDialog::Accepted) {
            return;
        }
        m_mounts = dlg.mounts();
        saveMounts(m_settings, m_mounts);
        m_settings.sync();
        if (dlg.baseGame() == base) {
            return;
        }
        // A named game mod cannot change its game: switch to the mod that runs the chosen one.
        if (m_baseGameCombo->isEnabled() || dlg.baseGame() == QLatin1String(kDefaultBase)) {
            m_userBase = dlg.baseGame();
        }
        if (!m_baseGameCombo->isEnabled()) {
            const int idx = m_modCombo->findData(dedicatedModFor(dlg.baseGame()));
            if (idx >= 0) m_modCombo->setCurrentIndex(idx);
        }
        applyModBase();
    }

    void editInstallDirs() {
        InstallDirsDialog dlg(m_av, this);
        if (dlg.exec() != QDialog::Accepted) {
            return;
        }
        m_av.dirs = dlg.dirs();
        saveInstallDirs(m_settings, m_av.dirs);
        m_settings.sync();
        setNotice(QString());
        refreshDiscovery();
    }

    // Rebuilds the base-game list from m_av. A selection that became unavailable falls back to TF
    // Movies with a notice.
    void populateBaseGames() {
        populateBaseGameList();
        updateModAvailability();
    }

    void populateBaseGameList() {
        const QString prev = m_baseGameCombo->currentData().toString();
        {
            const QSignalBlocker block(m_baseGameCombo);
            m_baseGameCombo->clear();
            auto *model = qobject_cast<QStandardItemModel *>(m_baseGameCombo->model());
            for (const GameStatus &g : m_av.games) {
                QString text = QString::fromLatin1(g.spec->label);
                if (!g.available) {
                    text += QStringLiteral(" - ") + g.reason;
                }
                m_baseGameCombo->addItem(text, QString::fromLatin1(g.spec->key));
                const int idx = m_baseGameCombo->count() - 1;
                m_baseGameCombo->setItemData(idx, availabilityDescription(g), Qt::ToolTipRole);
                if (!g.available && model) {
                    if (QStandardItem *item = model->item(idx)) {
                        item->setEnabled(false);
                    }
                }
            }
        }
        if (prev.isEmpty() || selectBaseGame(prev)) {
            return;
        }
        selectBaseGame(QStringLiteral("tf_movies"));
        if (const GameStatus *g = m_av.find(prev)) {
            setNotice(unavailableMessage(*g) + tr(" Using TF Movies instead."));
        }
    }

    // The named game mods need their retail game: disable tf / portal2 / hl2 like their base games,
    // and move a selection that became unavailable to usermod.
    void updateModAvailability() {
        if (m_av.games.empty()) {
            return; // not detected yet; the next populateBaseGames() applies it
        }
        auto *model = qobject_cast<QStandardItemModel *>(m_modCombo->model());
        bool fallBack = false;
        for (int i = 0; i < m_modCombo->count(); ++i) {
            const QString mod = m_modCombo->itemData(i).toString();
            const QString base = lockedBaseFor(mod);
            if (base.isEmpty()) {
                continue;
            }
            const GameStatus *g = m_av.find(base);
            const bool ok = g && g->available;
            if (QStandardItem *item = model ? model->item(i) : nullptr) {
                item->setEnabled(ok);
            }
            m_modCombo->setItemData(i, ok ? QVariant() : QVariant(g ? unavailableMessage(*g) : tr("Unknown game")), Qt::ToolTipRole);
            fallBack |= !ok && i == m_modCombo->currentIndex();
        }
        if (fallBack) {
            const int u = m_modCombo->findData(QStringLiteral("usermod"));
            if (u >= 0) {
                m_modCombo->setCurrentIndex(u);
            }
        }
    }

    void populateMods() {
        QString prev = m_modCombo->currentData().toString();
        const QSignalBlocker block(m_modCombo);
        m_modCombo->clear();

        QDir dir(m_rootDir);
        const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const QString &name : entries) {
            if (QFileInfo::exists(m_rootDir + "/" + name + "/gameinfo.txt")) {
                m_modCombo->addItem(name, name);
            }
        }
        if (m_modCombo->count() == 0) {
            m_modCombo->addItem(QStringLiteral("usermod"), QStringLiteral("usermod"));
        }

        int idx = m_modCombo->findData(prev);
        if (idx >= 0) {
            m_modCombo->setCurrentIndex(idx);
        }
        updateModAvailability();
        applyModBase();
    }

    static QString appLine(const QString &label, unsigned appId, const QString &state) {
        return QStringLiteral("<b>%1</b> (%2): %3").arg(label.toHtmlEscaped()).arg(appId).arg(state);
    }

    void refreshSteamStatus() {
        const bool steamUp = isSteamProcessRunning(m_rootDir + "/bin");
        if (steamUp) {
            m_steamStatusLbl->setText(QStringLiteral("<span style='color:#69d187;'>Steam running</span> &bull; Portable root: %1")
                                          .arg(QDir::toNativeSeparators(m_rootDir).toHtmlEscaped()));
        } else {
            m_steamStatusLbl->setText(QStringLiteral("<span style='color:#efab46;'>Steam not running (will auto-launch with -nosteam after warning)</span>"));
        }

        QStringList lines;
        if (m_av.steam.roots.empty()) {
            lines << tr("<i>Steam installation not found</i>");
        } else {
            QStringList libs;
            for (const auto &lib : m_av.steam.libraries) {
                libs << nativePath(lib).toHtmlEscaped();
            }
            lines << tr("<b>Steam libraries</b>: %1").arg(libs.join(QStringLiteral("; ")));
        }
        // Retail SFM content is mounted by the engine itself (retail_content.cpp).
        lines << appLine(QStringLiteral("Source Filmmaker (Retail Content)"), steamlib::kAppSfm,
                         m_av.sfm.found ? m_av.sfm.gameDir.toHtmlEscaped()
                                        : QStringLiteral("<i>%1</i>").arg(m_av.sfm.reason.toHtmlEscaped()));
        for (const GameStatus &g : m_av.games) {
            if (!g.spec->appId) {
                continue;
            }
            QString state;
            if (g.available) {
                state = (g.source == QLatin1String("override")
                             ? QStringLiteral("%1 (%2)").arg(g.contentDir, QLatin1String(g.spec->overrideVar))
                             : g.installDir).toHtmlEscaped();
                if (!g.extras.isEmpty()) {
                    state += QStringLiteral(" + ") + g.extras.join(QStringLiteral(", ")).toHtmlEscaped();
                }
            } else {
                state = QStringLiteral("<i>%1</i>").arg(g.reason.toHtmlEscaped());
            }
            lines << appLine(QString::fromLatin1(g.spec->steamName), g.spec->appId, state);
        }
        m_discoveryLbl->setText(lines.join(QStringLiteral("<br/>")));
    }

    void loadFromSettings(const LaunchConfig &cli) {
        m_mounts = cli.mounts;
        m_userBase = canonicalBaseGame(cli.userBase);
        // SfmLauncherMain already replaced an unavailable base game, and the mod that needs it.
        int modIdx = m_modCombo->findData(cli.modName);
        if (modIdx < 0) modIdx = m_modCombo->findData(QString::fromLatin1(kDefaultMod));
        if (modIdx >= 0) m_modCombo->setCurrentIndex(modIdx);
        applyModBase();

        QString editor = !cli.editorMode.isEmpty() ? cli.editorMode : m_settings.value("Launch/EditorMode", "qt").toString();
        int edIdx = m_editorCombo->findData(editor);
        if (edIdx >= 0) m_editorCombo->setCurrentIndex(edIdx);

        m_sessionEdit->setText(cli.sessionPath);
        m_customArgsEdit->setText(cli.customArgs);
        m_homeCheck->setChecked(m_settings.value("Launch/SfmHome", cli.sfmHome).toBool());
        m_noSteamCheck->setChecked(cli.forceNoSteam);
        m_apiCombo->setCurrentIndex(m_apiCombo->findData(cli.dx11 ? QStringLiteral("dx11") : QStringLiteral("dx9")));
        m_skipPresentCheck->setChecked(cli.skipHiddenPresent || m_settings.value("Launch/SkipHiddenPresent", false).toBool());
        m_noMouseCheck->setChecked(cli.noMouse || m_settings.value("Launch/NoMouse", false).toBool());
    }

    void saveSettings(const LaunchConfig &cfg) {
        m_settings.setValue("Launch/Mod", cfg.modName);
        m_settings.setValue("Launch/BaseGame", cfg.userBase);
        m_settings.setValue("Launch/EditorMode", cfg.editorMode);
        m_settings.setValue("Launch/CustomArgs", cfg.customArgs);
        m_settings.setValue("Launch/SfmHome", cfg.sfmHome);
        m_settings.setValue("Launch/ForceNoSteam", cfg.forceNoSteam);
        m_settings.setValue("Launch/DX11", cfg.dx11);
        m_settings.setValue("Launch/SkipHiddenPresent", cfg.skipHiddenPresent);
        m_settings.setValue("Launch/NoMouse", cfg.noMouse);
        m_settings.sync();
    }

    LaunchConfig currentConfig() const {
        LaunchConfig cfg;
        cfg.rootDir = m_rootDir;
        cfg.modName = m_modCombo->currentData().toString();
        cfg.baseGame = m_baseGameCombo->currentData().toString();
        cfg.editorMode = m_editorCombo->currentData().toString();
        cfg.sessionPath = m_sessionEdit->text().trimmed();
        cfg.customArgs = m_customArgsEdit->text().trimmed();
        cfg.sfmHome = m_homeCheck->isChecked();
        cfg.forceNoSteam = m_noSteamCheck->isChecked();
        cfg.dx11 = m_apiCombo->currentData().toString() == QLatin1String("dx11");
        cfg.userBase = m_userBase;
        cfg.mounts = m_mounts;
        cfg.skipHiddenPresent = m_skipPresentCheck->isChecked();
        cfg.noMouse = m_noMouseCheck->isChecked();
        return cfg;
    }

    void editSelectedGameInfo() {
        const QString gi = m_rootDir + "/" + m_modCombo->currentData().toString() + "/gameinfo.txt";
        if (!QFileInfo::exists(gi)) {
            QMessageBox::warning(this, tr("Missing gameinfo.txt"), tr("Not found: %1").arg(gi));
            return;
        }
        GameInfoDialog dlg(gi, this);
        dlg.exec();
    }

    void onLaunchClicked() {
        // Installs can change while the window is open (uninstall, update started): check again.
        m_av = detectGames(m_rootDir, m_av.dirs);
        const QString chosen = m_baseGameCombo->currentData().toString();
        const GameStatus *base = m_av.find(chosen);
        if (!base || !base->available) {
            populateBaseGames();
            refreshSteamStatus();
            QMessageBox::warning(this, tr("Base Game Unavailable"),
                                 (base ? unavailableMessage(*base) : tr("Unknown base game '%1'.").arg(chosen)) +
                                     tr("\n\nChoose another base game."));
            return;
        }
        LaunchConfig cfg = currentConfig();
        saveSettings(cfg);
        if (executeLaunch(cfg, m_av, this)) {
            close();
        }
    }

    QString m_rootDir;
    QSettings m_settings;
    GameAvailability m_av;
    QLabel *m_steamStatusLbl = nullptr;
    QLabel *m_noticeLbl = nullptr;
    QLabel *m_discoveryLbl = nullptr;
    QComboBox *m_modCombo = nullptr;
    QComboBox *m_baseGameCombo = nullptr;
    QComboBox *m_editorCombo = nullptr;
    QComboBox *m_apiCombo = nullptr;
    QString m_userBase;
    QList<UserMount> m_mounts;
    QLineEdit *m_sessionEdit = nullptr;
    QLineEdit *m_customArgsEdit = nullptr;
    QCheckBox *m_homeCheck = nullptr;
    QCheckBox *m_noSteamCheck = nullptr;
    QCheckBox *m_skipPresentCheck = nullptr;
    QCheckBox *m_noMouseCheck = nullptr;
};

QJsonObject availabilityJson(const GameAvailability &av) {
    QJsonObject games;
    for (const GameStatus &g : av.games) {
        QJsonObject o;
        o["label"] = QString::fromLatin1(g.spec->steamName);
        o["app_id"] = static_cast<int>(g.spec->appId);
        o["available"] = g.available;
        o["built"] = g.built;
        o["source"] = g.source;
        o["reason"] = g.reason;
        o["install_dir"] = g.installDir;
        o["content_dir"] = g.contentDir;
        o["manifest_found"] = g.manifestFound;
        o["state_flags"] = static_cast<qint64>(g.stateFlags);
        o["missing"] = QJsonArray::fromStringList(g.missing);
        o["extras"] = QJsonArray::fromStringList(g.extras);
        QJsonObject parts;
        for (const auto &part : g.partInstalls) {
            parts[part.first] = part.second;
        }
        o["part_installs"] = parts;
        o["content_rows"] = QJsonArray::fromStringList(contentRowsFor(&g));
        if (g.spec->overrideVar) {
            o["override_var"] = QString::fromLatin1(g.spec->overrideVar);
        }
        games[QString::fromLatin1(g.spec->key)] = o;
    }
    return games;
}

QJsonObject steamJson(const steamlib::Install &steam) {
    QJsonArray roots, libraries;
    for (const auto &p : steam.roots) roots.append(nativePath(p));
    for (const auto &p : steam.libraries) libraries.append(nativePath(p));
    QJsonObject o;
    o["source"] = QString::fromStdWString(steam.source);
    o["found"] = !steam.roots.empty();
    o["roots"] = roots;
    o["libraries"] = libraries;
    return o;
}

// GUI-subsystem process: reuse the parent console for --print-launch-plan and CLI errors when the
// standard handles were not redirected.
void attachParentConsole() {
    const bool needOut = GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) == FILE_TYPE_UNKNOWN;
    const bool needErr = GetFileType(GetStdHandle(STD_ERROR_HANDLE)) == FILE_TYPE_UNKNOWN;
    if ((needOut || needErr) && AttachConsole(ATTACH_PARENT_PROCESS)) {
        if (needOut) std::freopen("CONOUT$", "w", stdout);
        if (needErr) std::freopen("CONOUT$", "w", stderr);
    }
}

}  // namespace

extern "C" __declspec(dllexport) int SfmLauncherMain(int argc, wchar_t **argv) {
    // Convert wide argv to UTF-8 argv for QApplication
    std::vector<QByteArray> utf8Args;
    std::vector<char *> cArgv;
    utf8Args.reserve(argc > 0 ? argc : 1);
    cArgv.reserve(argc > 0 ? argc : 1);
    if (argc <= 0) {
        utf8Args.emplace_back("SFM Launcher.exe");
        cArgv.push_back(utf8Args.back().data());
    } else {
        for (int i = 0; i < argc; ++i) {
            utf8Args.push_back(QString::fromWCharArray(argv[i]).toUtf8());
            cArgv.push_back(utf8Args.back().data());
        }
    }
    int qtArgc = static_cast<int>(cArgv.size());

    // Add portable root plugins directory (dist/platforms, dist/imageformats, etc.)
    wchar_t exeBuf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exeBuf, MAX_PATH);
    QFileInfo exeInfo(QString::fromWCharArray(exeBuf));
    const QString rootDir = exeInfo.absolutePath();
    QCoreApplication::addLibraryPath(rootDir);

    QApplication app(qtArgc, cArgv.data());

    // Read persistent defaults first so CLI overrides layer on top
    QSettings settings(rootDir + "/sfm_launcher.ini", QSettings::IniFormat);
    LaunchConfig cfg;
    cfg.rootDir = rootDir;
    const QString savedMod = settings.value("Launch/Mod", kDefaultMod).toString();
    cfg.modName = canonicalModName(savedMod);
    // BaseGame is usermod's choice. Older launchers also saved the sfm_ mods' own game there.
    cfg.baseGame = isLegacyModName(savedMod) ? QString::fromLatin1(kDefaultBase)
                                             : settings.value("Launch/BaseGame", kDefaultBase).toString();
    cfg.userBase = cfg.baseGame;
    cfg.mounts = loadMounts(settings);
    cfg.editorMode = settings.value("Launch/EditorMode", "qt").toString();
    cfg.customArgs = settings.value("Launch/CustomArgs", "").toString();
    cfg.sfmHome = settings.value("Launch/SfmHome", true).toBool();
    cfg.forceNoSteam = settings.value("Launch/ForceNoSteam", false).toBool();
    loadRendererPreference(cfg, settings);
    cfg.skipHiddenPresent = settings.value("Launch/SkipHiddenPresent", false).toBool();
    cfg.noMouse = settings.value("Launch/NoMouse", false).toBool();

    bool direct = false;
    bool printPlan = false;
    bool printUi = false;
    // Test hook (tests/test_launcher.py): rewrite this gameinfo.txt as a launch of the resolved
    // base game would, then exit (0 written or already current, 1 on an I/O error).
    QString syncGameInfoPath;
    bool baseFromCli = false;
    bool modFromCli = false;
    QStringList passthrough;

    for (int i = 1; i < argc; ++i) {
        QString arg = QString::fromWCharArray(argv[i]);
        if (arg == "--direct") {
            direct = true;
        } else if (arg == "--print-ui-state") {
            printUi = true;
        } else if (arg == "--print-launch-plan") {
            printPlan = true;
        } else if (arg == "--sync-gameinfo" && i + 1 < argc) {
            syncGameInfoPath = QString::fromWCharArray(argv[++i]);
        } else if (arg == "--nosteam" || arg == "-nosteam") {
            cfg.forceNoSteam = true;
        } else if (arg == "--steam") {
            cfg.forceNoSteam = false;
        } else if (arg == "--dx11" || arg == "-dx11") {
            cfg.dx11 = true;
        } else if (arg == "--dx9" || arg == "-dx9") {
            cfg.dx11 = false;
        } else if (arg == "--vgui" || arg == "-sfm_vgui") {
            cfg.editorMode = QStringLiteral("vgui");
        } else if (arg == "--vgui-modern" || arg == "-sfm_vgui_modern") {
            cfg.editorMode = QStringLiteral("vgui_modern");
        } else if (arg == "--qt") {
            cfg.editorMode = QStringLiteral("qt");
        } else if ((arg == "--game" || arg == "-game") && i + 1 < argc) {
            cfg.modName = QString::fromWCharArray(argv[++i]);
            modFromCli = true;
        } else if (arg == "--base-game" && i + 1 < argc) {
            cfg.baseGame = QString::fromWCharArray(argv[++i]);
            baseFromCli = true;
        } else if (arg == "-sfm_loadsession" && i + 1 < argc) {
            cfg.sessionPath = QString::fromWCharArray(argv[++i]);
            direct = true;
        } else if (!arg.startsWith('-') && arg.endsWith(".dmx", Qt::CaseInsensitive)) {
            cfg.sessionPath = arg;
            direct = true;
        } else {
            passthrough << arg;
        }
    }

    if (!passthrough.isEmpty()) {
        if (!cfg.customArgs.isEmpty()) {
            cfg.customArgs += QLatin1Char(' ');
        }
        cfg.customArgs += passthrough.join(QLatin1Char(' '));
    }

    // The named game mods always run their own game. --game tf / portal2 / hl2 names it as explicitly
    // as --base-game; a --base-game for another game moves a merely saved mod aside for usermod.
    cfg.modName = canonicalModName(cfg.modName);
    bool explicitBase = baseFromCli;
    QString conflict;
    QString locked = lockedBaseFor(cfg.modName);
    if (!locked.isEmpty() && baseFromCli && canonicalBaseGame(cfg.baseGame) != locked) {
        if (modFromCli) {
            conflict = QStringLiteral("The %1 mod always runs %2. Use --game usermod to run another base game.")
                           .arg(cfg.modName, QLatin1String(gameSpec(locked)->steamName));
        } else {
            cfg.modName = QString::fromLatin1(kDefaultMod);
            locked.clear();
        }
    }
    if (!locked.isEmpty()) {
        cfg.baseGame = locked;
        explicitBase |= modFromCli;
    } else if (baseFromCli) {
        cfg.userBase = cfg.baseGame;
    }
    const bool savedBase = !explicitBase && (settings.contains("Launch/BaseGame") || settings.contains("Launch/Mod"));

    const bool cliOnly = printPlan || printUi || !syncGameInfoPath.isEmpty();
    if (cliOnly) {
        attachParentConsole();
    }

    const GameAvailability availability = detectGames(rootDir, loadInstallDirs(settings));
    BaseGameChoice choice;
    if (conflict.isEmpty()) {
        choice = resolveBaseGame(cfg.baseGame, cfg.modName, availability, explicitBase, savedBase);
    } else {
        choice.ok = false;
        choice.error = conflict;
    }
    if (!choice.ok) {
        const QByteArray msg = (QStringLiteral("SFM Launcher: ") + choice.error + QLatin1Char('\n')).toUtf8();
        std::fwrite(msg.constData(), 1, static_cast<size_t>(msg.size()), stderr);
        std::fflush(stderr);
        if (!cliOnly) {
            QMessageBox::critical(nullptr, QStringLiteral("SFM Launcher"), choice.error);
        }
        return 2;
    }

    if (!syncGameInfoPath.isEmpty()) {
        return syncGameInfoContent(syncGameInfoPath, cfg.baseGame, availability, cfg.mounts) ? 0 : 1;
    }

    if (printPlan) {
        LaunchPlan plan = buildLaunchPlan(cfg);
        QJsonObject obj;
        obj["executable"] = plan.executable;
        obj["working_dir"] = plan.workingDir;
        obj["mod"] = cfg.modName;
        obj["base_game"] = cfg.baseGame;
        obj["base_game_requested"] = choice.requested;
        obj["base_game_notice"] = choice.notice;
        obj["editor_mode"] = cfg.editorMode;
        obj["steam_running"] = plan.steamRunning;
        obj["nosteam"] = plan.nosteamAdded;
        obj["will_warn_nosteam"] = plan.willWarnNoSteam;
        obj["args"] = QJsonArray::fromStringList(plan.args);
        obj["games"] = availabilityJson(availability);
        obj["steam"] = steamJson(availability.steam);
        obj["sfm"] = QJsonObject{{"found", availability.sfm.found}, {"source", availability.sfm.source},
                                 {"game_dir", availability.sfm.gameDir}, {"reason", availability.sfm.reason}};
        QJsonObject environment;
        for (const auto &var : contentEnvironment(availability)) environment[var.first] = var.second;
        obj["environment"] = environment;
        QByteArray json = QJsonDocument(obj).toJson(QJsonDocument::Indented);
        std::fwrite(json.constData(), 1, static_cast<size_t>(json.size()), stdout);
        std::fflush(stdout);
        return 0;
    }

    if (direct && !printUi) {
        if (!choice.notice.isEmpty()) {
            QMessageBox::information(nullptr, QStringLiteral("SFM Launcher"), choice.notice);
        }
        return SfmLauncherWindow::executeLaunch(cfg, availability, nullptr) ? 0 : 1;
    }

    SfmLauncherWindow win(rootDir, cfg, availability, choice.notice);
    if (printUi) {
        QByteArray json = QJsonDocument(win.uiState()).toJson(QJsonDocument::Indented);
        std::fwrite(json.constData(), 1, static_cast<size_t>(json.size()), stdout);
        std::fflush(stdout);
        return 0;
    }
    win.show();
    return app.exec();
}

#pragma once
// A movie export can be divided between several copies of the editor. The
// exporting process owns a table of whole shots in shared memory. Helpers are
// hidden copies that open the same session, claim shots from the table and
// encode each one as its own part of the movie. The exporting process renders
// shots as well and joins the parts when all of them are there.
//
// Plain Win32, because the host starts the helpers of an unattended export
// before the editor frontend knows about it.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>

// What the host knows about one output frame before rendering it.
struct ExportFramePlan {
    int samples = 1;
    int cost = 1;           // roughly, in units of 10 microseconds
    bool cut = false;       // the first frame of a shot
    // What a process that skips the frame still has to do.
    enum : unsigned char { Entities = 1, Commands = 2 };
    unsigned char events = 0;   // temporary entities, such as decals, and the shot's console commands
};

struct ExportBoard {
    enum : DWORD { Magic = 0x584d4653, Version = 4 };
    enum { MaxMembers = 16, MaxSegments = 4096, MaxFrames = 1 << 20 };
    enum State : LONG { Free, Running, Done };
    struct Segment {
        int offset, count;      // output frames from the start of the export
        volatile LONG state, owner, written;
        int cost;
    };
    DWORD magic, version;
    volatile LONG ready, cancel;
    volatile LONG pid[MaxMembers], beat[MaxMembers];    // member 0 is the exporting process
    int first, total, width, height, crf, bits, overlay, lighting, serial, segments;
    bool ordered;               // no segment out of film order
    char codec[16], chroma[8];
    wchar_t folder[1024];       // of the part files
    Segment segment[MaxSegments];
    unsigned char events[MaxFrames];    // by source frame
    char vars[1 << 16];         // console variables of the exporting process
};

class ExportTeam {
    HANDLE mapping = nullptr, job = nullptr;
    HANDLE process[ExportBoard::MaxMembers]{};
    std::wstring root;
    int launched = 0;

    static std::wstring quote(const std::wstring &arg) {
        if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) return arg;
        std::wstring out = L"\"";
        size_t slashes = 0;
        for (wchar_t c : arg) {
            if (c == L'\\') { ++slashes; continue; }
            out.append(c == L'"' ? 2 * slashes + 1 : slashes, L'\\');
            slashes = 0;
            out += c;
        }
        return out.append(2 * slashes, L'\\') + L"\"";
    }
    static std::wstring absolute(const std::wstring &path) {
        wchar_t full[MAX_PATH * 2];
        const DWORD n = GetFullPathNameW(path.c_str(), MAX_PATH * 2, full, nullptr);
        return n && n < MAX_PATH * 2 ? std::wstring(full, n) : path;
    }
    bool map(HANDLE handle) {
        mapping = handle;
        if (mapping) board = static_cast<ExportBoard *>(MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(ExportBoard)));
        return board != nullptr;
    }
    // This process's own command line, for a hidden copy of it.
    static std::wstring commandLine(const std::wstring &session) {
        int count = 0;
        auto argv = CommandLineToArgvW(GetCommandLineW(), &count);
        if (!argv) return {};
        wchar_t exe[MAX_PATH * 2]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH * 2);
        std::wstring line = quote(exe);
        for (int i = 1; i < count; ++i) {
            const wchar_t *arg = argv[i];
            auto is = [&](const wchar_t *name) { return !_wcsicmp(arg, name); };
            if (is(L"-sfm_frame") || (is(L"-sfm_loadsession") && !session.empty())) { ++i; continue; }
            if (is(L"-sfm_home") || is(L"-nosound") || is(L"-allowmultiple")) continue;
            line += L" " + quote(arg);
        }
        LocalFree(argv);
        if (!session.empty()) line += L" -sfm_loadsession " + quote(session);
        return line + L" -allowmultiple -nosound -sfm_skip_hidden_present -sfm_hidden_window +mat_focus_sleep 0";
    }
    static std::wstring gameFolder() {
        int count = 0;
        std::wstring game = L"usermod";
        if (auto argv = CommandLineToArgvW(GetCommandLineW(), &count)) {
            for (int i = 1; i + 1 < count; ++i) if (!_wcsicmp(argv[i], L"-game")) game = argv[i + 1];
            LocalFree(argv);
        }
        return absolute(game);
    }
    static std::vector<wchar_t> environment(const std::map<std::wstring, std::wstring> &changes) {
        struct Less {
            bool operator()(const std::wstring &a, const std::wstring &b) const { return _wcsicmp(a.c_str(), b.c_str()) < 0; }
        };
        std::map<std::wstring, std::wstring, Less> all;
        if (auto block = GetEnvironmentStringsW()) {
            for (auto p = block; *p; p += wcslen(p) + 1) {
                const std::wstring entry = p;
                const size_t eq = entry.find(L'=', 1);
                if (eq != std::wstring::npos) all[entry.substr(0, eq)] = entry.substr(eq + 1);
            }
            FreeEnvironmentStringsW(block);
        }
        for (auto &change : changes) {
            if (change.second.empty()) all.erase(change.first);
            else all[change.first] = change.second;
        }
        std::vector<wchar_t> out;
        for (auto &entry : all) {
            const std::wstring line = entry.first + L"=" + entry.second;
            out.insert(out.end(), line.begin(), line.end());
            out.push_back(0);
        }
        out.push_back(0);
        return out;
    }
public:
    ExportBoard *board = nullptr;
    std::wstring name;
    int index = 0;              // this process's place in the team
    enum { MinFrames = 48 };    // shorter exports are not worth dividing

    static std::wstring variable(const wchar_t *name) {
        wchar_t value[1024];
        const DWORD n = GetEnvironmentVariableW(name, value, 1024);
        return n && n < 1024 ? std::wstring(value, n) : std::wstring();
    }

    ExportTeam() = default;
    ExportTeam(const ExportTeam &) = delete;
    ~ExportTeam() {
        if (board) {
            if (!index) InterlockedExchange(&board->cancel, 1);
            UnmapViewOfFile(board);
        }
        if (mapping) CloseHandle(mapping);
        // Helpers have nothing left to do once their parts are finished.
        if (job) { TerminateJobObject(job, 0); CloseHandle(job); }
        for (auto handle : process) if (handle) {
            if (!root.empty()) WaitForSingleObject(handle, 2000);
            CloseHandle(handle);
        }
        for (int i = 1; !root.empty() && i <= launched; ++i) {
            const auto folder = root + L"\\" + std::to_wstring(i);
            WIN32_FIND_DATAW entry;
            const HANDLE find = FindFirstFileW((folder + L"\\*").c_str(), &entry);
            if (find != INVALID_HANDLE_VALUE) {
                do if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) DeleteFileW((folder + L"\\" + entry.cFileName).c_str());
                while (FindNextFileW(find, &entry));
                FindClose(find);
            }
            RemoveDirectoryW(folder.c_str());
        }
        if (!root.empty()) RemoveDirectoryW(root.c_str());
    }

    static int helperIndex() { return _wtoi(variable(L"SFM_EXPORT_HELPER").c_str()); }

    // Members including this process. Each one needs a processor or two, its
    // own copy of the level, and a share of the GPU.
    static int size() {
        int members = _wtoi(variable(L"SFM_EXPORT_PROCESSES").c_str());
        if (members <= 0)
            members = GetPrivateProfileIntW(L"Performance", L"ExportProcesses", 0, absolute(L"..\\sfm-options.ini").c_str());
        if (members <= 0) {
            SYSTEM_INFO system;
            GetSystemInfo(&system);
            // Measured with 12 logical processors: 4 and 5 are close, 6 gains nothing.
            members = std::clamp(int(system.dwNumberOfProcessors) * 5 / 12, 1, 5);
            // A process was measured at 2.3-3 GB when its model cache stopped at 256 MB.
            // The cache can now grow to 1 GB (mem_max_heapsize).
            MEMORYSTATUSEX memory{sizeof(memory)};
            if (GlobalMemoryStatusEx(&memory))
                members = std::min<int>(members, 1 + int(memory.ullAvailPhys / (5ull << 30)));
        }
        return std::clamp(members, 1, int(ExportBoard::MaxMembers));
    }

    // Start the table and members-1 helpers. An empty session is the one on
    // this process's command line.
    bool launch(int members, const std::wstring &session = std::wstring()) {
        static LONG serial = 0;
        const auto id = std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount()) +
                        L"-" + std::to_wstring(InterlockedIncrement(&serial));
        name = L"Local\\sfm-export-" + id;
        if (!map(CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(ExportBoard), name.c_str())))
            return false;
        board->magic = ExportBoard::Magic;
        board->version = ExportBoard::Version;
        board->pid[0] = LONG(GetCurrentProcessId());
        job = CreateJobObjectW(nullptr, nullptr);
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!job || !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) return false;
        wchar_t temp[MAX_PATH + 1]{};
        GetTempPathW(MAX_PATH + 1, temp);
        root = std::wstring(temp) + L"sfm-export-" + id;
        CreateDirectoryW(root.c_str(), nullptr);
        const auto line = commandLine(session);
        if (line.empty()) return false;
        for (int i = 1; i < members; ++i) {
            const auto folder = root + L"\\" + std::to_wstring(i);
            CreateDirectoryW(folder.c_str(), nullptr);
            CopyFileW(L"..\\sfm-options.ini", (folder + L"\\options.ini").c_str(), FALSE);
            CopyFileW(L"..\\qt-layout.ini", (folder + L"\\layout.ini").c_str(), FALSE);
            auto env = environment({
                {L"SFM_EXPORT_BOARD", name}, {L"SFM_EXPORT_HELPER", std::to_wstring(i)},
                {L"SFM_QT_HDR_JOB", folder}, {L"SFM_QT_SILENT", L"1"}, {L"VPROJECT", gameFolder()},
                {L"SFM_QT_MOVIE", L""}, {L"SFM_QT_COUNT", L""}, {L"SFM_QT_ADJUSTMENTS", L""},
                {L"SFM_RENDER_PROFILE", L""}, {L"SFM_RENDER_DETAIL", L""}});
            std::vector<wchar_t> command(line.begin(), line.end());
            command.push_back(0);
            STARTUPINFOW start{sizeof(start)};
            start.dwFlags = STARTF_USESHOWWINDOW;
            start.wShowWindow = SW_HIDE;
            PROCESS_INFORMATION info{};
            if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE,
                                CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT, env.data(), nullptr, &start, &info)) break;
            AssignProcessToJobObject(job, info.hProcess);
            process[i] = info.hProcess;
            board->beat[i] = LONG(GetTickCount());
            board->pid[i] = LONG(info.dwProcessId);
            ++launched;
            ResumeThread(info.hThread);
            CloseHandle(info.hThread);
        }
        return launched > 0;
    }

    // Open a table that the host or the exporting process has made.
    bool join() {
        name = variable(L"SFM_EXPORT_BOARD");
        if (name.empty() || !map(OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, name.c_str())) ||
            board->magic != ExportBoard::Magic || board->version != ExportBoard::Version) return false;
        index = std::clamp(helperIndex(), 0, int(ExportBoard::MaxMembers) - 1);
        for (int i = 0; i < ExportBoard::MaxMembers; ++i)
            if (i != index && board->pid[i])
                process[i] = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, DWORD(board->pid[i]));
        return true;
    }

    int members() const {
        int n = 1;
        for (int i = 1; i < ExportBoard::MaxMembers; ++i) n += board->pid[i] != 0;
        return n;
    }
    bool alive(int member) const {
        if (member == index) return true;
        return process[member] && WaitForSingleObject(process[member], 0) == WAIT_TIMEOUT;
    }
    bool ready() const { return InterlockedCompareExchange(&board->ready, 0, 0) != 0; }
    bool cancelled() const { return board->cancel != 0; }
    void beat() { InterlockedExchange(&board->beat[index], LONG(GetTickCount())); }

    // Segments go out in film order, so that a canceled export leaves a movie of
    // its beginning. A shot that would take most of the time that is left has
    // to start next, or all the other members would wait for it in the end. Not
    // in a film whose shots run console commands: some cannot be undone when the
    // same process goes back to an earlier shot.
    int claim() {
        while (!cancelled()) {
            int best = -1, longest = -1;
            long long left = 0;
            for (int i = 0; i < board->segments; ++i) {
                if (board->segment[i].state != ExportBoard::Free) continue;
                left += board->segment[i].cost;
                if (best < 0) best = i;
                if (longest < 0 || board->segment[i].cost > board->segment[longest].cost) longest = i;
            }
            if (best < 0) return -1;
            if (best > 0 && !board->ordered && board->segment[longest].cost * (long long)members() * 5 >= left * 4) best = longest;
            auto &segment = board->segment[best];
            if (InterlockedCompareExchange(&segment.state, ExportBoard::Running, ExportBoard::Free) != ExportBoard::Free) continue;
            segment.written = 0;
            InterlockedExchange(&segment.owner, index);
            beat();
            return best;
        }
        return -1;
    }
    void finish(int segment, int frames) {
        InterlockedExchange(&board->segment[segment].written, frames);
        InterlockedExchange(&board->segment[segment].state, ExportBoard::Done);
        beat();
    }
    void giveUp(int segment) {
        InterlockedExchange(&board->segment[segment].written, 0);
        // The next member marks it as running before it writes its own index.
        InterlockedExchange(&board->segment[segment].owner, -1);
        InterlockedExchange(&board->segment[segment].state, ExportBoard::Free);
    }
    // Take back the work of helpers that died or stopped making progress.
    // Returns whether any other member still has work.
    bool others() {
        bool busy = false;
        for (int i = 0; i < board->segments; ++i) {
            auto &segment = board->segment[i];
            if (segment.state != ExportBoard::Running || segment.owner == index) continue;
            const int owner = segment.owner;
            if (owner < 0) { busy = true; continue; }   // being claimed right now
            // The beat can be a little newer than the time that is read here.
            if (alive(owner) && LONG(GetTickCount() - DWORD(board->beat[owner])) > 90000) {
                TerminateProcess(process[owner], 1);
                WaitForSingleObject(process[owner], 5000);
            }
            if (alive(owner)) busy = true;
            else if (segment.state == ExportBoard::Running) giveUp(i);
        }
        return busy;
    }
    int written() const {
        int n = 0;
        for (int i = 0; i < board->segments; ++i) n += board->segment[i].written;
        return n;
    }
};

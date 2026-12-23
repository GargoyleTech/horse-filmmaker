#pragma once

#include <cstdio>
#include <cstring>
#include "tier0/icommandline.h"
#include "tier1/KeyValues.h"
#include "tier1/strtools.h"
#include "../ifm_message_probe/ifm_message_dispatch.h"

// CMovieDoc issues the initial map command during construction. The tool
// starts forwarding messages to this document only after construction returns.
class IfmMapLoad final {
public:
    bool Request(void* engineTool, const char* mapFile) {
        if (pending_ || !engineTool || !mapFile) return false;

        char map[256];
        V_FileBase(mapFile, map, sizeof(map));
        if (!map[0] || std::strpbrk(map, "\r\n;\"")) return false;

        using IsMapValid = bool (__thiscall*)(void*, const char*);
        if (!Method<IsMapValid>(engineTool, 0x6c)(engineTool, map)) return false;

        char command[256];
        const int length = std::snprintf(command, sizeof(command), "wait; map %s\n", map);
        if (length <= 0 || static_cast<unsigned>(length) >= sizeof(command)) return false;

        pending_ = true;
        Queue(engineTool, command);
        Execute(engineTool);
        return true;
    }

    void Attach() { attached_ = true; }

    void PostToolMessage(KeyValues* message, void* engineTool) {
        // The engine owns this message until the synchronous callback returns.
        if (!attached_ || !message || !ifm_message::IsLevelLoadingFinished(message->GetName())) return;
        pending_ = false; // stock 0x102b8e68, including error-bearing finishes
        if (!engineTool) return;

        if (CommandLine()->CheckParm("-sfm_buildcubemaps")) {
            Queue(engineTool, "buildcubemaps");
            Execute(engineTool);
            Queue(engineTool, "quit");
            Execute(engineTool);
        }

        using PrecacheSound = bool (__thiscall*)(void*, const char*, bool);
        const auto precache = Method<PrecacheSound>(engineTool, 0xf4);
        precache(engineTool, "tools/ifm/preroll.wav", true);
        precache(engineTool, "tools/ifm/postroll.wav", true);

        // Ordinary document branch (stock doc +0x4a4 == null). The current
        // candidate opens ordinary sessions and cannot create the alternate job.
        Queue(engineTool, "mp_respawnwavetime 9999999; mp_disable_respawn_times 1; mp_enableroundwaittime 0; mp_waitingforplayers_cancel 1");
        Queue(engineTool, "mp_teams_unbalance_limit 30");
        Queue(engineTool, "r_shadowcolor 255 255 255");
        Execute(engineTool);
    }

    void Detach() {
        attached_ = false;
        pending_ = false;
    }

private:
    template <typename Fn>
    static Fn Method(void* object, unsigned offset) {
        static_assert(sizeof(void*) == 4, "The shipped engine tool uses an x86 vtable");
        return reinterpret_cast<Fn>((*static_cast<void***>(object))[offset / sizeof(void*)]);
    }
    static void Queue(void* engineTool, const char* command) {
        using Fn = void (__thiscall*)(void*, const char*);
        Method<Fn>(engineTool, 0x5c)(engineTool, command);
    }
    static void Execute(void* engineTool) {
        using Fn = void (__thiscall*)(void*);
        Method<Fn>(engineTool, 0x60)(engineTool);
    }

    bool attached_ = false;
    bool pending_ = false;
};

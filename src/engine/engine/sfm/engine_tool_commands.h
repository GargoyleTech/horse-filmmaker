#pragma once

// Independent command-dispatch slice, not the VENGINETOOL003 vtable.
// All callbacks and string arguments must be valid. append_text must consume
// its text during the call; its player argument is resolved at dispatch time.
namespace sfm_engine_tool {

struct CommandHost {
    void *context;
    int (*current_player)(void *context);
    void (*append_text)(void *context, int player, const char *text);
    void (*execute)(void *context);
    bool (*map_is_valid)(void *context, const char *map_name);
};

void command(const CommandHost &host, const char *text);
void execute(const CommandHost &host);
void change_to_map(const CommandHost &host, const char *map_name);

} // namespace sfm_engine_tool

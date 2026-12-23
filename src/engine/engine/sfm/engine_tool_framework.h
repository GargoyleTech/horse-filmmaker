#pragma once

// Independent stock tool-framework dispatch patterns, not a binary interface.
// The host owns the list and ensures the captured count remains addressable
// throughout each dispatch. Callback order and failure aggregation are retained.
namespace sfm_engine_tool {

using ToolFactory = void *(*)(const char *name, int *status);

struct FrameworkDispatch {
    void *const *tools;
    int count;
    ToolFactory client_factory;
    ToolFactory server_factory;
    bool (*client_init)(void *tool, ToolFactory factory);
    bool (*server_init)(void *tool, ToolFactory factory);
    void (*client_shutdown)(void *tool);
    void (*server_shutdown)(void *tool);
    bool (*tool_init)(void *tool);
    void (*switch_to_tool)(void *context, int index);
    void (*think)(void *tool, bool final_tick);
    void *context;
};

bool framework_client_init(FrameworkDispatch &host, ToolFactory factory);
bool framework_server_init(FrameworkDispatch &host, ToolFactory factory);
void framework_client_shutdown(const FrameworkDispatch &host);
void framework_server_shutdown(const FrameworkDispatch &host);
bool framework_post_init(const FrameworkDispatch &host);
void framework_think(const FrameworkDispatch &host, bool final_tick);

} // namespace sfm_engine_tool

#pragma once

// Independent translation of the server-engine-tools selection behavior.
// This is not an interface or a replacement vtable. The host supplies the
// currently registered tool objects and dispatch callbacks. For a nonnegative
// active_index, tools[active_index] must be a valid tool, as in the stock path.
namespace sfm_engine_tool {

struct ServerToolHost {
    void *const *tools;
    int count;
    int active_index;
    const char *(*get_entity_data)(void *tool, const char *actual_data);
    void *(*query_interface)(void *tool, const char *name);
};

const char *server_entity_data(const ServerToolHost &host, const char *actual_data);
void *server_query_interface(const ServerToolHost &host, const char *name);

} // namespace sfm_engine_tool

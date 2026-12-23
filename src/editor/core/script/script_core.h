#pragma once
#include <string>
#include <variant>
#include <vector>

namespace sfm_core {

using ScriptScalar = std::variant<std::monostate, bool, int, double, std::string>;

struct ScriptResult {
    ScriptScalar scalar;
    bool list = false;
    std::vector<ScriptResult> items;

    ScriptResult() = default;
    ScriptResult(int n) : scalar(n) {}
    ScriptResult(bool b) : scalar(b) {}
    ScriptResult(double d) : scalar(d) {}
    ScriptResult(std::string s) : scalar(std::move(s)) {}
    ScriptResult(const char *s) : scalar(std::string(s ? s : "")) {}

    static ScriptResult array() {
        ScriptResult r;
        r.list = true;
        return r;
    }
    ScriptResult &operator<<(const ScriptResult &item) {
        items.push_back(item);
        return *this;
    }
};

using ScriptArgs = std::vector<ScriptScalar>;
using ScriptCallFn = ScriptResult (*)(const std::string &cmd, const ScriptArgs &args, std::string &err);

bool executePython(const std::string &source, const std::string &filename, int firstLine, ScriptCallFn callback);
// Only during synchronous execution while the UI thread holds the GIL.
bool scriptWidgetSignal(int id, const char *name, const ScriptArgs &args);
void shutdownPython();

} // namespace sfm_core

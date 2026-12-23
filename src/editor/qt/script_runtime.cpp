// Thin Qt6 adapter over sfm_core::executePython / scriptWidgetSignal / shutdownPython.
#include "script_runtime.h"
#include "script/script_core.h"

namespace {

ScriptCall g_qtDispatch = nullptr;

sfm_core::ScriptScalar toCoreScalar(const QVariant &v) {
    switch (v.type()) {
        case QVariant::Invalid: return std::monostate{};
        case QVariant::Bool: return v.toBool();
        case QVariant::Int: return v.toInt();
        case QVariant::Double: return v.toDouble();
        default: {
            const auto u = v.toString().toUtf8();
            return std::string(u.constData(), size_t(u.size()));
        }
    }
}

QVariant fromCoreScalar(const sfm_core::ScriptScalar &v) {
    if (std::holds_alternative<std::monostate>(v)) return {};
    if (const auto *b = std::get_if<bool>(&v)) return *b;
    if (const auto *n = std::get_if<int>(&v)) return *n;
    if (const auto *d = std::get_if<double>(&v)) return *d;
    const auto &s = std::get<std::string>(v);
    return QString::fromUtf8(s.data(), int(s.size()));
}

sfm_core::ScriptResult toCoreResult(const ScriptResult &r) {
    sfm_core::ScriptResult out;
    out.list = r.list;
    out.scalar = toCoreScalar(r.scalar);
    if (r.list) {
        out.items.reserve(r.items.size());
        for (const auto &item : r.items) out.items.push_back(toCoreResult(item));
    }
    return out;
}

sfm_core::ScriptResult qtTrampoline(const std::string &cmd, const sfm_core::ScriptArgs &args, std::string &err) {
    QVariantList qArgs;
    qArgs.reserve(int(args.size()));
    for (const auto &a : args) qArgs.push_back(fromCoreScalar(a));
    QString qErr;
    const ScriptResult res = g_qtDispatch(QString::fromUtf8(cmd.data(), int(cmd.size())), qArgs, qErr);
    if (!qErr.isEmpty()) {
        const auto u = qErr.toUtf8();
        err.assign(u.constData(), size_t(u.size()));
    }
    return toCoreResult(res);
}

} // namespace

bool executePython(const QString &source, const QString &filename, int firstLine, ScriptCall callback) {
    if (g_qtDispatch || !callback) return false;
    g_qtDispatch = callback;
    const auto srcU = source.toUtf8();
    const auto fileU = filename.toUtf8();
    const bool ok = sfm_core::executePython(
        std::string(srcU.constData(), size_t(srcU.size())),
        std::string(fileU.constData(), size_t(fileU.size())),
        firstLine,
        &qtTrampoline);
    g_qtDispatch = nullptr;
    return ok;
}

bool scriptWidgetSignal(int id, const char *name, const QVariantList &args) {
    sfm_core::ScriptArgs coreArgs;
    coreArgs.reserve(size_t(args.size()));
    for (const auto &v : args) coreArgs.push_back(toCoreScalar(v));
    return sfm_core::scriptWidgetSignal(id, name, coreArgs);
}

void shutdownPython() {
    sfm_core::shutdownPython();
}

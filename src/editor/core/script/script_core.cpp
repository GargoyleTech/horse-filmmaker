// Pure C++17 Python 2.7 runtime shared between Qt6 and Modern VGUI frontends.
// The Python DLL owns all Python allocations and file handles.
#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include <windows.h>
#include "script_core.h"
#include "base/core_util.h"
#include "script_api.inc"
#include <string>
#include <variant>

namespace sfm_core {
namespace {

ScriptCallFn dispatch = nullptr;
DWORD owner = 0;
bool initialized = false, ready = false;
PyThreadState *thread = nullptr;
std::string home, program;

std::string asString(PyObject *value) {
    if (PyUnicode_Check(value)) {
        const auto *w = reinterpret_cast<const wchar_t *>(PyUnicode_AS_UNICODE(value));
        const size_t len = size_t(PyUnicode_GET_SIZE(value));
        return wideToUtf8(std::wstring_view(w, len));
    }
    if (!PyString_Check(value)) return "Invalid Python string";
    return std::string(PyString_AS_STRING(value), size_t(PyString_GET_SIZE(value)));
}

PyObject *convert(const ScriptScalar &v) {
    if (std::holds_alternative<std::monostate>(v)) {
        Py_RETURN_NONE;
    }
    if (const auto *b = std::get_if<bool>(&v)) {
        return PyBool_FromLong(*b ? 1 : 0);
    }
    if (const auto *n = std::get_if<int>(&v)) {
        return PyInt_FromLong(*n);
    }
    if (const auto *d = std::get_if<double>(&v)) {
        return PyFloat_FromDouble(*d);
    }
    const auto &text = std::get<std::string>(v);
    return PyString_FromStringAndSize(text.data(), Py_ssize_t(text.size()));
}

PyObject *convert(const ScriptResult &result) {
    if (!result.list) return convert(result.scalar);
    PyObject *list = PyList_New(Py_ssize_t(result.items.size()));
    if (!list) return nullptr;
    for (size_t i = 0; i < result.items.size(); ++i) {
        PyObject *item = convert(result.items[i]);
        if (!item) {
            Py_DECREF(list);
            return nullptr;
        }
        PyList_SET_ITEM(list, Py_ssize_t(i), item);
    }
    return list;
}

PyObject *invoke(PyObject *, PyObject *args) {
    if (GetCurrentThreadId() != owner || !dispatch) {
        PyErr_SetString(PyExc_RuntimeError, "Editor calls require a running script on the UI thread");
        return nullptr;
    }
    const int n = int(PyTuple_GET_SIZE(args));
    if (!n || !PyString_Check(PyTuple_GET_ITEM(args, 0))) {
        PyErr_SetString(PyExc_TypeError, "Missing SFM command name");
        return nullptr;
    }
    ScriptArgs params;
    params.reserve(size_t(n - 1));
    for (int i = 1; i < n; ++i) {
        PyObject *v = PyTuple_GET_ITEM(args, i);
        if (PyString_Check(v) || PyUnicode_Check(v)) {
            params.emplace_back(asString(v));
        } else if (PyInt_Check(v)) {
            params.emplace_back(int(PyInt_AsLong(v)));
        } else if (PyFloat_Check(v)) {
            params.emplace_back(PyFloat_AS_DOUBLE(v));
        } else if (PyLong_Check(v)) {
            const long l = PyLong_AsLong(v);
            if (PyErr_Occurred()) return nullptr;
            params.emplace_back(int(l));
        } else {
            PyErr_SetString(PyExc_TypeError, "Expected a number or string");
            return nullptr;
        }
    }
    std::string err;
    const ScriptResult result = dispatch(asString(PyTuple_GET_ITEM(args, 0)), params, err);
    if (!err.empty()) {
        PyErr_SetString(PyExc_RuntimeError, err.c_str());
        return nullptr;
    }
    return convert(result);
}

PyMethodDef methods[] = {{"call", invoke, METH_VARARGS, "SFM editor command"}, {nullptr}};

void report(const std::string &message) {
    if (!dispatch) return;
    std::string ignored;
    ScriptArgs args;
    args.emplace_back(message);
    dispatch("stderr", args, ignored);
}

// PyErr_Print handles SystemExit by terminating the host. Display all
// exceptions, including SystemExit, without exiting the editor.
void exception() {
    PyObject *type = nullptr, *value = nullptr, *trace = nullptr;
    PyErr_Fetch(&type, &value, &trace);
    if (!type) {
        report("Python operation failed.\n");
        return;
    }
    PyErr_NormalizeException(&type, &value, &trace);
    PyObject *module = PyImport_ImportModule("traceback");
    PyObject *lines = module ? PyObject_CallMethod(module, const_cast<char *>("format_exception"),
                                                   const_cast<char *>("OOO"), type,
                                                   value ? value : Py_None, trace ? trace : Py_None)
                             : nullptr;
    if (lines && PyList_Check(lines)) {
        for (int i = 0; i < PyList_GET_SIZE(lines); ++i) {
            report(asString(PyList_GET_ITEM(lines, i)));
        }
    } else {
        PyErr_Clear();
        PyObject *str = value ? PyObject_Str(value) : nullptr;
        report((str ? asString(str) : std::string("Could not format Python exception")) + "\n");
        Py_XDECREF(str);
    }
    Py_XDECREF(lines);
    Py_XDECREF(module);
    Py_XDECREF(type);
    Py_XDECREF(value);
    Py_XDECREF(trace);
    PyErr_Clear();
}

static bool wideToAnsiExact(const std::wstring &w, std::string &out) {
    BOOL usedDefault = FALSE;
    const int needed = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w.data(), int(w.size()),
                                           nullptr, 0, nullptr, &usedDefault);
    if (needed <= 0 || usedDefault) return false;
    out.resize(size_t(needed));
    WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w.data(), int(w.size()),
                        out.data(), needed, nullptr, &usedDefault);
    if (usedDefault) return false;
    // Verify round-trip back to wide string.
    const int backNeeded = MultiByteToWideChar(CP_ACP, 0, out.data(), int(out.size()), nullptr, 0);
    if (backNeeded != int(w.size())) return false;
    std::wstring back(size_t(backNeeded), L'\0');
    MultiByteToWideChar(CP_ACP, 0, out.data(), int(out.size()), back.data(), backNeeded);
    return back == w;
}

bool setup() {
    if (initialized) {
        PyEval_RestoreThread(thread);
        return true;
    }
    if (Py_IsInitialized()) {
        report("The game is already using the Python interpreter.\n");
        return false;
    }
    wchar_t exeBuf[MAX_PATH * 2]{};
    const DWORD exeLen = GetModuleFileNameW(nullptr, exeBuf, MAX_PATH * 2);
    if (!exeLen || exeLen >= MAX_PATH * 2) {
        report("Cannot locate the host executable path.\n");
        return false;
    }
    const std::wstring exePath(exeBuf, exeLen);
    const size_t slash = exePath.find_last_of(L"\\/");
    if (slash == std::wstring::npos) {
        report("Cannot locate the bundled Python 2.7 library path.\n");
        return false;
    }
    const std::wstring pyDir = exePath.substr(0, slash) + L"\\bin\\python27";
    const std::wstring probe = pyDir + L"\\Lib\\encodings\\__init__.py";
    if (GetFileAttributesW(probe.c_str()) == INVALID_FILE_ATTRIBUTES ||
        !wideToAnsiExact(pyDir, home) ||
        home.size() > 225 ||
        home.find(';') != std::string::npos) {
        report("Cannot find or represent the bundled Python 2.7 library path.\n");
        return false;
    }
    if (!wideToAnsiExact(exePath, program)) {
        program = wideToUtf8(exePath);
    }
    Py_IgnoreEnvironmentFlag = 1;
    Py_NoSiteFlag = 1;
    Py_DontWriteBytecodeFlag = 1;
    Py_NoUserSiteDirectory = 1;
    Py_SetPythonHome(home.data());
    Py_SetProgramName(program.data());
    Py_InitializeEx(0);
    if (!Py_IsInitialized()) {
        report("Python initialization failed.\n");
        return false;
    }
    initialized = true;
    owner = GetCurrentThreadId();
    PyEval_InitThreads();
    std::string paths = home + "\\Lib;" + home + "\\DLLs";
    PySys_SetPath(paths.data());
    return true;
}

bool evaluate(const std::string &source, const std::string &filename, int firstLine) {
    PyObject *mainMod = PyImport_AddModule("__main__");
    if (!mainMod) return false;
    PyObject *globals = PyModule_GetDict(mainMod);
    if (!ready) {
        if (!Py_InitModule("_sfm_native", methods)) return false;
        PyObject *api = PyImport_AddModule("_sfm_api");
        if (!api) return false;
        PyObject *space = PyModule_GetDict(api);
        if (PyDict_SetItemString(space, "__builtins__", PyEval_GetBuiltins()) < 0) return false;
        PyObject *loaded = PyRun_String(scriptApi, Py_file_input, space, space);
        if (!loaded) return false;
        Py_DECREF(loaded);
        ready = true;
    }
    PyObject *api = PyImport_AddModule("_sfm_api");
    if (!api) return false;
    PyObject *run = PyObject_GetAttrString(api, "_execute");
    if (!run) return false;
    PyObject *text = PyString_FromStringAndSize(source.data(), Py_ssize_t(source.size()));
    PyObject *name = PyString_FromStringAndSize(filename.data(), Py_ssize_t(filename.size()));
    PyObject *result = (text && name)
                           ? PyObject_CallFunction(run, const_cast<char *>("OOiO"), text, name, firstLine, globals)
                           : nullptr;
    Py_XDECREF(name);
    Py_XDECREF(text);
    Py_XDECREF(run);
    if (!result) return false;
    Py_DECREF(result);
    return true;
}

} // namespace

bool executePython(const std::string &source, const std::string &filename, int firstLine, ScriptCallFn callback) {
    if (dispatch) return false;
    dispatch = callback;
    if (!setup()) {
        dispatch = nullptr;
        return false;
    }
    const bool ok = evaluate(source, filename, firstLine);
    if (!ok) exception();
    thread = PyEval_SaveThread();
    dispatch = nullptr;
    return ok;
}

bool scriptWidgetSignal(int id, const char *name, const ScriptArgs &args) {
    if (!dispatch || GetCurrentThreadId() != owner || !ready) return false;
    // A blocking native call (ctypes) releases the GIL and can still pump messages here.
    const PyGILState_STATE gil = PyGILState_Ensure();
    PyObject *api = PyImport_AddModule("_sfm_api");
    PyObject *cb = api ? PyObject_GetAttrString(api, "_widgetSignal") : nullptr;
    ScriptResult data = ScriptResult::array();
    for (const auto &v : args) {
        ScriptResult item;
        item.scalar = v;
        data << item;
    }
    PyObject *list = cb ? convert(data) : nullptr;
    PyObject *result = list ? PyObject_CallFunction(cb, const_cast<char *>("isO"), id, name, list) : nullptr;
    Py_XDECREF(list);
    Py_XDECREF(cb);
    if (!result) exception();
    const bool ok = (result == Py_True);
    Py_XDECREF(result);
    PyGILState_Release(gil);
    return ok;
}

void shutdownPython() {
    if (!initialized) return;
    PyEval_RestoreThread(thread);
    Py_Finalize();
    initialized = ready = false;
    thread = nullptr;
}

} // namespace sfm_core

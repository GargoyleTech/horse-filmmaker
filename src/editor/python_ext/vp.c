// Embedded IFM only. The host owns its app systems and initializes gAppFactory.
// No standalone engine, datamodel or shader device is created by this extension.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <Python.h>

typedef void (__cdecl *MsgFn)(const char *, ...);

static PyObject *app_factory(PyObject *self, PyObject *args)
{
    PyObject *main_module = PyImport_AddModule("__main__");
    PyObject *factory;
    if (!main_module) return NULL;
    factory = PyObject_GetAttrString(main_module, "gAppFactory");
    if (factory && !PyCObject_Check(factory)) {
        Py_DECREF(factory);
        PyErr_SetString(PyExc_TypeError, "expected IFM's gAppFactory PyCObject");
        return NULL;
    }
    return factory;
}

static PyObject *msg(PyObject *self, PyObject *args)
{
    const char *text;
    HMODULE tier;
    MsgFn output;
    if (!PyArg_ParseTuple(args, "s:Msg", &text)) return NULL;
    tier = GetModuleHandleA("tier0.dll");
    output = tier ? (MsgFn)GetProcAddress(tier, "Msg") : NULL;
    if (!output) {
        PyErr_SetString(PyExc_RuntimeError, "vp.Msg requires tier0!Msg in the host");
        return NULL;
    }
    output("%s", text);
    Py_RETURN_NONE;
}

static PyObject *redirect_output(PyObject *self, PyObject *args)
{
    // IFM's next snippets use sys directly in __main__, matching the retail
    // PyRun_SimpleString context. Retain both imports after redirection.
    PyObject *module = PyImport_AddModule("__main__");
    PyObject *scope;
    if (!module) return NULL;
    scope = PyModule_GetDict(module);
    if (!PyDict_GetItemString(scope, "__builtins__") &&
        PyDict_SetItemString(scope, "__builtins__", PyEval_GetBuiltins()) < 0)
        return NULL;
    return PyRun_String(
        "import vp\n"
        "import sys\n"
        "class _SpewStream(object):\n"
        "    def write(self, text):\n"
        "        if isinstance(text, unicode):\n"
        "            text = text.encode('utf-8', 'replace')\n"
        "        vp.Msg(text)\n"
        "    def flush(self): pass\n"
        "sys.stdout = _SpewStream()\n"
        "sys.stderr = _SpewStream()\n",
        Py_file_input, scope, scope);
}

static PyMethodDef methods[] = {
    {"GetAppFactory", app_factory, METH_NOARGS, "Return IFM's existing application factory."},
    {"Msg", msg, METH_VARARGS, "Write to the host's Valve spew function."},
    {"PythonToSpew", redirect_output, METH_NOARGS, "Redirect stdout and stderr to tier0."},
    {NULL, NULL, 0, NULL}
};

PyMODINIT_FUNC initvp(void)
{
    Py_InitModule3("vp", methods, "SFM embedded Python output bridge.");
}

// No interfaces are registered in this embedded implementation.
__declspec(dllexport) void *__cdecl CreateInterface(const char *name, int *result)
{
    if (result) *result = 1; // IFACE_FAILED
    return NULL;
}

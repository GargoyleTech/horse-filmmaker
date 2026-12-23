/* Embedded IFM bootstrap, Python 2.7 only. Generated proxy code lives inside
 * the DLL so no changes are needed to the shipped vs package scripts. */
#include <Python.h>
#include "bindings.inc"

static PyMethodDef empty_methods[] = {{NULL, NULL, 0, NULL}};

static int attach(PyObject *vs, const Binding &b)
{
    b.initialize();
    if (PyErr_Occurred()) return -1;
    PyObject *raw = PyDict_GetItemString(PyImport_GetModuleDict(), b.raw);
    if (!raw) {
        PyErr_SetString(PyExc_ImportError, b.raw);
        return -1;
    }
    if (PyDict_SetItemString(PyImport_GetModuleDict(), b.qualified_raw, raw) ||
        PyObject_SetAttrString(vs, b.raw, raw)) return -1;

    PyObject *mod = PyImport_AddModule(b.qualified);
    if (!mod || PyObject_SetAttrString(vs, b.name, mod)) return -1;
    PyObject *scope = PyModule_GetDict(mod);
    if (PyDict_SetItemString(scope, "__builtins__", PyEval_GetBuiltins()) ||
        PyDict_SetItemString(scope, b.raw, raw)) return -1;
    PyObject *result = PyRun_String(b.source, Py_file_input, scope, scope);
    if (!result) return -1;
    Py_DECREF(result);
    Py_ssize_t pos = 0;
    PyObject *key, *value;
    while (PyDict_Next(scope, &pos, &key, &value)) {
        if (PyString_Check(key) && PyString_AS_STRING(key)[0] != '_' &&
            PyDict_SetItem(PyModule_GetDict(vs), key, value)) return -1;
    }
    return 0;
}

PyMODINIT_FUNC initvalve_pyd()
{
    PyObject *parent = PyImport_AddModule("vs");
    if (!parent || !Py_InitModule("valve_pyd", empty_methods)) return;
    for (size_t i=0; i<sizeof(bindings)/sizeof(bindings[0]); ++i)
        if (attach(parent, bindings[i])) return;
}

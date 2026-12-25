#undef PropertySheet
#undef MessageBox
#undef ShellExecute
#undef ShellExecuteEx
#include "vgui/VGUI.h"
#include "python/valvepython/valvepython.h"
#include "python/datamodel_lib_movieobjects_only.h"
#include "mathlib/vector.h"
#include "tier0/memdbgon.h"

// Prefer the bundled x64 vp and valve_pyd modules with their matching Python runtime.
void Valve_Py_Initialize()
{
    if (Py_IsInitialized()) return;

    static char home[MAX_PATH]; // Python keeps this pointer
    char exe[MAX_PATH], probe[MAX_PATH];
    const DWORD length = GetModuleFileNameA(NULL, exe, sizeof(exe));
    char *slash = (length && length < sizeof(exe)) ? strrchr(exe, '\\') : NULL;
    bool found = false;
    if (slash) {
        *slash = 0;
        Q_snprintf(home, sizeof(home), "%s\\bin\\python27", exe);
        Q_snprintf(probe, sizeof(probe), "%s\\Lib\\encodings\\__init__.py", home);
        found = GetFileAttributesA(probe) != INVALID_FILE_ATTRIBUTES;
    }

    // Py_InitializeEx calls exit(1) when it cannot import the site module.
    Py_NoSiteFlag = 1;
    Py_DontWriteBytecodeFlag = 1;
    if (!found) {
        Warning("Cannot find the bundled Python 2.7 library, scripts will not run correctly.\n");
        Py_InitializeEx(0);
        return;
    }
    Py_IgnoreEnvironmentFlag = 1;
    Py_NoUserSiteDirectory = 1;
    Py_SetPythonHome(home);
    Py_InitializeEx(0);

    char paths[MAX_PATH * 2 + 16];
    Q_snprintf(paths, sizeof(paths), "%s\\Lib;%s\\DLLs", home, home);
    PySys_SetPath(paths);
}

bool EmbedPyDataModel_movieobjects_only()
{
    PyObject *module = PyImport_ImportModule("valve_pyd");
    if (!module) { PyErr_Print(); return false; }
    Py_DECREF(module);
    return PyRun_SimpleString("import vs") == 0;
}

CValvePythonCommand *CValvePythonCommand::s_pFirstFactory = NULL;
CUtlVector<PyMethodDef> CValvePythonCommand::s_pyMethodDefs;

void CValvePythonCommand::Register(CUtlVector<PyMethodDef> &methods)
{
    PyMethodDef method = {m_name.Get(), m_pMeth, m_nFlags, m_doc.Get()};
    methods.AddToTail(method);
}

void CValvePythonCommand::Register(char *name)
{
    // CPython keeps pointers into the array for the lifetime of every function.
    if (!s_pyMethodDefs.Count()) {
        for (CValvePythonCommand *f = s_pFirstFactory; f; f = f->m_pNextFactory)
            f->Register(s_pyMethodDefs);
        PyMethodDef last = {};
        s_pyMethodDefs.AddToTail(last);
    }
    if (!Py_InitModule(name, s_pyMethodDefs.Base())) PyErr_Print();
}

CBasePythonCommand::CBasePythonCommand(const char *name, int flags, const char *doc, pydatamap_t *map)
    : m_pchCommandName(name), m_nFlags(flags), m_pchBaseHelpText(doc),
      m_HelpText(doc), m_pDataMap(map) {}
const char *CBasePythonCommand::GetName() const { return m_pchCommandName; }
int CBasePythonCommand::GetFlags() const
{
    // PYTHON_COMMAND_EXTENDED defines a three-argument function even for
    // positional-only commands. Ensure CPython supplies the keyword argument.
    return m_nFlags | METH_KEYWORDS;
}

static pytypedescription_t *FindField(pydatamap_t *map, const char *name, int index)
{
    for (; map; map = map->baseMap) {
        for (int i=0; i<map->dataNumFields; ++i) {
            pytypedescription_t *f = &map->dataDesc[i];
            if (f->type == PY_FIELD_VOID || f->argument_index != index) continue;
            if (!name || !Q_strcmp(name, f->parameter_name)) return f;
        }
    }
    return NULL;
}

static bool ReadVector(PyObject *value, Vector &v)
{
    const char *names[] = {"x","y","z"};
    for (int i=0; i<3; ++i) {
        PyObject *item = PySequence_Check(value) ? PySequence_GetItem(value,i)
                                                : PyObject_GetAttrString(value,names[i]);
        if (!item) return false;
        v[i] = (float)PyFloat_AsDouble(item);
        Py_DECREF(item);
        if (PyErr_Occurred()) return false;
    }
    return true;
}

void CBasePythonCommand::ExtractParameter(const char *name, pytypedescription_t *field, PyObject *value)
{
    char *dest = reinterpret_cast<char *>(this) + field->offset;
    switch (field->type) {
    case PY_FIELD_BOOLEAN:
        if (field->fieldSizeInBytes == sizeof(bool)) {
            *reinterpret_cast<bool *>(dest) = PyObject_IsTrue(value)>0;
            return;
        }
        if (field->fieldSizeInBytes == sizeof(int)) {
            *reinterpret_cast<int *>(dest) = PyObject_IsTrue(value);
            return;
        }
        break;
    case PY_FIELD_INTEGER:
        if (field->fieldSizeInBytes != sizeof(int)) break;
        *reinterpret_cast<int *>(dest) = PyInt_AsLong(value);
        return;
    case PY_FIELD_FLOAT:
        if (field->fieldSizeInBytes != sizeof(float)) break;
        *reinterpret_cast<float *>(dest) = (float)PyFloat_AsDouble(value);
        return;
    case PY_FIELD_UTLSTRING:
        if (field->fieldSizeInBytes != sizeof(CUtlString)) break;
        if (char *s=PyString_AsString(value)) *reinterpret_cast<CUtlString *>(dest)=s;
        return;
    case PY_FIELD_VECTOR:
        if (field->fieldSizeInBytes != sizeof(Vector)) break;
        ReadVector(value, *reinterpret_cast<Vector *>(dest));
        return;
    case PY_FIELD_OBJECT:
        if (field->fieldSizeInBytes != sizeof(PyObject *)) break;
        *reinterpret_cast<PyObject **>(dest) = value;
        return;
    }
    PyErr_Format(PyExc_TypeError, "Unsupported field %s in %s", name, GetName());
}

PyObject *CBasePythonCommand::DispatchRaw(PyObject *, PyObject *args, PyObject *keywords)
{
    SetDefaults();
    CUtlVector<CUtlString> strings;
    CUtlVector<int> typed;
    for (int i=0; i<PyTuple_Size(args); ++i) {
        PyObject *value = PyTuple_GET_ITEM(args,i);
        pytypedescription_t *f=FindField(m_pDataMap,NULL,i);
        if (f) {
            ExtractParameter(f->var_name,f,value);
            if (PyErr_Occurred()) return NULL;
            typed.AddToTail(i);
        } else {
            PyObject *s=PyObject_Str(value);
            if (!s) return NULL;
            strings.AddToTail(CUtlString(PyString_AS_STRING(s)));
            Py_DECREF(s);
        }
    }
    if (keywords) {
        Py_ssize_t pos=0;
        PyObject *key,*value;
        while (PyDict_Next(keywords,&pos,&key,&value)) {
            const char *name=PyString_AsString(key);
            if (!name) return NULL;
            pytypedescription_t *f=FindField(m_pDataMap,name,-1);
            if (!f || !(m_nFlags & METH_KEYWORDS)) {
                PyErr_Format(PyExc_TypeError,"Unexpected keyword %s in %s",name,GetName());
                return NULL;
            }
            ExtractParameter(name,f,value);
            if (PyErr_Occurred()) return NULL;
        }
    }
    return Dispatch(strings,typed);
}

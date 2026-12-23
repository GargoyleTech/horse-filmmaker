// Minimal python27 declarations for the sfmscriptmgr TU (stock imports python27.dll).
#ifndef C13_PYTHON_H
#define C13_PYTHON_H
struct _typeobject;
typedef struct _object { int ob_refcnt; struct _typeobject *ob_type; } PyObject;
typedef void (*destructor)(PyObject *);
struct _typeobject { int ob_refcnt; struct _typeobject *ob_type; int ob_size; const char *tp_name; int tp_basicsize, tp_itemsize; destructor tp_dealloc; };
#define Py_DECREF(op) do { if ( --((PyObject*)(op))->ob_refcnt == 0 ) (*((PyObject*)(op))->ob_type->tp_dealloc)((PyObject *)(op)); } while (0)
#define Py_file_input 257
typedef struct { int cf_flags; } PyCompilerFlags;
extern "C" {
__declspec(dllimport) int Py_IsInitialized(void);
__declspec(dllimport) void Py_Finalize(void);
__declspec(dllimport) PyObject *PyImport_AddModule(const char *);
__declspec(dllimport) PyObject *PyModule_GetDict(PyObject *);
__declspec(dllimport) PyObject *PyCObject_FromVoidPtr(void *, void (*)(void*));
__declspec(dllimport) int PyDict_SetItemString(PyObject *, const char *, PyObject *);
__declspec(dllimport) PyObject *PyRun_StringFlags(const char *, int, PyObject *, PyObject *, PyCompilerFlags *);
__declspec(dllimport) PyObject *PyErr_Occurred(void);
__declspec(dllimport) void PyErr_Print(void);
}
#define PyRun_String(str, s, g, l) PyRun_StringFlags(str, s, g, l, NULL)
#define PyRun_SimpleString(s) PyRun_SimpleStringFlags(s, NULL)
// DECOMP: soft
void Valve_Py_Initialize();
void PythonToSpew();
void EmbedPyDataModel_movieobjects_only();
// DECOMP: endsoft
#endif

// SFM's CDmeFilmClip::GetScene() is const and takes no create flag (0x4bc1f0, soft fact shared by other lanes).
class CDmeDag;
// DECOMP: soft
class SoftFilmClip_4bc1f0 { public: CDmeDag *Unk_4bc1f0() const; };
// DECOMP: endsoft
#define C13_GETSCENE( pShot ) ( ( (const SoftFilmClip_4bc1f0 *)(const void *)( pShot ) )->Unk_4bc1f0() )

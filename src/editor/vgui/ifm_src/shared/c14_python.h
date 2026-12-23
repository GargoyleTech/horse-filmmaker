// Minimal CPython 2.7 declarations for the c14 python script command TU (stock imports python27.dll).
#ifndef C14_PYTHON_H
#define C14_PYTHON_H
#pragma once

struct _typeobject;
struct _object
{
	int ob_refcnt;
	struct _typeobject *ob_type;
};
typedef struct _object PyObject;
typedef void ( *destructor )( PyObject * );
struct _typeobject
{
	int ob_refcnt;
	struct _typeobject *ob_type;
	int ob_size;
	const char *tp_name;
	int tp_basicsize;
	int tp_itemsize;
	destructor tp_dealloc;
	void *tp_slots[ 14 ];		// tp_print .. tp_as_buffer
	long tp_flags;				// 0x54
};

extern "C"
{
	__declspec( dllimport ) PyObject *Py_BuildValue( const char *, ... );
	__declspec( dllimport ) int PyArg_ParseTuple( PyObject *, const char *, ... );
	__declspec( dllimport ) int PyErr_WarnEx( PyObject *category, const char *msg, int stack_level );
	__declspec( dllimport ) extern PyObject *PyExc_RuntimeWarning;
	__declspec( dllimport ) int PyRun_SimpleStringFlags( const char *, void * );
	__declspec( dllimport ) PyObject *PySys_GetObject( char * );
	__declspec( dllimport ) PyObject *PyString_FromString( const char * );
	__declspec( dllimport ) int PyList_Append( PyObject *, PyObject * );
	__declspec( dllimport ) void PyErr_Print();
}

#define SFMPY_DECREF( op ) if ( --( op )->ob_refcnt != 0 ) ; else ( *( op )->ob_type->tp_dealloc )( op )
#define SFMPY_INCREF( op ) ( ( op )->ob_refcnt++ )
#define SFMPY_LIST_CHECK( op ) ( ( ( op )->ob_type->tp_flags & ( 1L << 25 ) ) != 0 )

#endif // C14_PYTHON_H

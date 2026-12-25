#ifndef RENDERMECHANISM_H
#define RENDERMECHANISM_H

#ifdef WIN32
	#include <windows.h>
	#include "../../dx9sdk/include/d3d9.h"
	#include "../../dx9sdk/include/d3dx9.h"
	typedef HWND VD3DHWND;
#endif

#define	GLMPRINTF(args)
#define	GLMPRINTSTR(args)
#define	GLMPRINTTEXT(args)

#endif // RENDERMECHANISM_H

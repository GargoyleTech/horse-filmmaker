#undef PropertySheet
#undef MessageBox
#undef ShellExecute
#undef ShellExecuteEx
#include "vgui/VGUI.h"
#include "python/valvepython/valvepython.h"
#include "tier0/memdbgon.h"

BEGIN_PY_PARAMETERS_NO_BASE(CBasePythonCommand)
END_PY_PARAMETERS()

char const *CBasePythonCommand::GetDoc() const
{
    return m_HelpText.Get();
}

void PythonToSpew()
{
    PyRun_SimpleString("import vp\nvp.PythonToSpew()\n");
}

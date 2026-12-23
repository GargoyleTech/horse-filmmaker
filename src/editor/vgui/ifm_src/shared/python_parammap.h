#pragma once
#include <string.h>
#include "tier1/utlvector.h"

typedef enum _pytypes { PY_FIELD_VOID = 0 } pytype_t;
struct pydatamap_t;
struct pytypedescription_t { pytype_t type; const char *var_name; int offset; int argument_index; const char *parameter_name; const char *help; pydatamap_t *td; int fieldSizeInBytes; };
struct pydatamap_t { pytypedescription_t *dataDesc; int dataNumFields; char const *dataClassName; pydatamap_t *baseMap; };
template <typename T> inline void ParameterMapAccess(T *ignored, pydatamap_t **p) { *p = &T::m_ParameterMap; }
class CParameterGeneratedNameHolder
{
public:
	CParameterGeneratedNameHolder( const char *pszBase ) : m_pszBase(pszBase) { m_nLenBase = strlen( m_pszBase ); }
	~CParameterGeneratedNameHolder() { for ( int i = 0; i < m_Names.Count(); i++ ) { delete m_Names[i]; } }
private:
	const char *m_pszBase;
	size_t m_nLenBase;
	CUtlVector<char *> m_Names;
};
#define DECLARE_PY_PARAMETER_DESC() \
	static pydatamap_t m_ParameterMap; \
	static pydatamap_t *GetBaseParameterMap(); \
	template <typename T> friend void ParameterMapAccess(T *, pydatamap_t **p); \
	template <typename T> friend pydatamap_t *ParameterMapInit(T *); \
	virtual pydatamap_t *GetParameterMap( void );
template <typename T> pydatamap_t *ParameterMapInit(T *);
class CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); };
class CBaseConstraintCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CFindDagCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CSelectCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CSelectAllCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CClearSelectionCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CPushSelectionCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CPopSelectionCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CBeginRigCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CEndRigCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CGetCurrentRigCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CGetCurrentShotCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CGetCurrentAnimationSetCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CUsingAnimationSetCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CCreateAnimationSetCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CCreateModelCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CFirstSelectedDagCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CNextSelectedDagCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CSetOperationModeCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CSetCurrentFrameCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CGetCurrentFrameCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CParentCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CGenerateSamplesCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CGetPositionCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CGetRotationCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CMoveCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CRotateCommmand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CSetDefaultCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CReferencePoseCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CRemoveConstraintsCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CRigHandleCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CCreateAttachmentHandleCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CAimConstraintCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CIKConstraintCommand : public CBaseConstraintCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBaseConstraintCommand BaseClass; };
class CCreateDagCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };
class CPrintDagOperatorsCommand : public CBasePythonCommand { DECLARE_PY_PARAMETER_DESC(); typedef CBasePythonCommand BaseClass; };

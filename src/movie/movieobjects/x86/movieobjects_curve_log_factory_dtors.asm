; Typed curve-info and log factory callback-vector cleanup.
.686p
.model flat
OPTION CASEMAP:NONE
EXTERN vector_destructor:NEAR
EXTERN factory_IntCurveInfo:BYTE
EXTERN factory_FloatCurveInfo:BYTE
EXTERN factory_BoolCurveInfo:BYTE
EXTERN factory_ColorCurveInfo:BYTE
EXTERN factory_Vector2CurveInfo:BYTE
EXTERN factory_Vector3CurveInfo:BYTE
EXTERN factory_Vector4CurveInfo:BYTE
EXTERN factory_QAngleCurveInfo:BYTE
EXTERN factory_QuaternionCurveInfo:BYTE
EXTERN factory_VMatrixCurveInfo:BYTE
EXTERN factory_StringCurveInfo:BYTE
EXTERN factory_TimeCurveInfo:BYTE
EXTERN factory_IntLog:BYTE
EXTERN factory_FloatLog:BYTE
EXTERN factory_BoolLog:BYTE
EXTERN factory_ColorLog:BYTE
EXTERN factory_Vector2Log:BYTE
EXTERN factory_Vector3Log:BYTE
EXTERN factory_Vector4Log:BYTE
EXTERN factory_QAngleLog:BYTE
EXTERN factory_QuaternionLog:BYTE
EXTERN factory_VMatrixLog:BYTE
EXTERN factory_StringLog:BYTE
EXTERN factory_TimeLog:BYTE
.code
PUBLIC destroy_IntCurveInfo
destroy_IntCurveInfo PROC
 mov ecx, OFFSET factory_IntCurveInfo+4
 jmp vector_destructor
destroy_IntCurveInfo ENDP
PUBLIC destroy_FloatCurveInfo
destroy_FloatCurveInfo PROC
 mov ecx, OFFSET factory_FloatCurveInfo+4
 jmp vector_destructor
destroy_FloatCurveInfo ENDP
PUBLIC destroy_BoolCurveInfo
destroy_BoolCurveInfo PROC
 mov ecx, OFFSET factory_BoolCurveInfo+4
 jmp vector_destructor
destroy_BoolCurveInfo ENDP
PUBLIC destroy_ColorCurveInfo
destroy_ColorCurveInfo PROC
 mov ecx, OFFSET factory_ColorCurveInfo+4
 jmp vector_destructor
destroy_ColorCurveInfo ENDP
PUBLIC destroy_Vector2CurveInfo
destroy_Vector2CurveInfo PROC
 mov ecx, OFFSET factory_Vector2CurveInfo+4
 jmp vector_destructor
destroy_Vector2CurveInfo ENDP
PUBLIC destroy_Vector3CurveInfo
destroy_Vector3CurveInfo PROC
 mov ecx, OFFSET factory_Vector3CurveInfo+4
 jmp vector_destructor
destroy_Vector3CurveInfo ENDP
PUBLIC destroy_Vector4CurveInfo
destroy_Vector4CurveInfo PROC
 mov ecx, OFFSET factory_Vector4CurveInfo+4
 jmp vector_destructor
destroy_Vector4CurveInfo ENDP
PUBLIC destroy_QAngleCurveInfo
destroy_QAngleCurveInfo PROC
 mov ecx, OFFSET factory_QAngleCurveInfo+4
 jmp vector_destructor
destroy_QAngleCurveInfo ENDP
PUBLIC destroy_QuaternionCurveInfo
destroy_QuaternionCurveInfo PROC
 mov ecx, OFFSET factory_QuaternionCurveInfo+4
 jmp vector_destructor
destroy_QuaternionCurveInfo ENDP
PUBLIC destroy_VMatrixCurveInfo
destroy_VMatrixCurveInfo PROC
 mov ecx, OFFSET factory_VMatrixCurveInfo+4
 jmp vector_destructor
destroy_VMatrixCurveInfo ENDP
PUBLIC destroy_StringCurveInfo
destroy_StringCurveInfo PROC
 mov ecx, OFFSET factory_StringCurveInfo+4
 jmp vector_destructor
destroy_StringCurveInfo ENDP
PUBLIC destroy_TimeCurveInfo
destroy_TimeCurveInfo PROC
 mov ecx, OFFSET factory_TimeCurveInfo+4
 jmp vector_destructor
destroy_TimeCurveInfo ENDP
PUBLIC destroy_IntLog
destroy_IntLog PROC
 mov ecx, OFFSET factory_IntLog+4
 jmp vector_destructor
destroy_IntLog ENDP
PUBLIC destroy_FloatLog
destroy_FloatLog PROC
 mov ecx, OFFSET factory_FloatLog+4
 jmp vector_destructor
destroy_FloatLog ENDP
PUBLIC destroy_BoolLog
destroy_BoolLog PROC
 mov ecx, OFFSET factory_BoolLog+4
 jmp vector_destructor
destroy_BoolLog ENDP
PUBLIC destroy_ColorLog
destroy_ColorLog PROC
 mov ecx, OFFSET factory_ColorLog+4
 jmp vector_destructor
destroy_ColorLog ENDP
PUBLIC destroy_Vector2Log
destroy_Vector2Log PROC
 mov ecx, OFFSET factory_Vector2Log+4
 jmp vector_destructor
destroy_Vector2Log ENDP
PUBLIC destroy_Vector3Log
destroy_Vector3Log PROC
 mov ecx, OFFSET factory_Vector3Log+4
 jmp vector_destructor
destroy_Vector3Log ENDP
PUBLIC destroy_Vector4Log
destroy_Vector4Log PROC
 mov ecx, OFFSET factory_Vector4Log+4
 jmp vector_destructor
destroy_Vector4Log ENDP
PUBLIC destroy_QAngleLog
destroy_QAngleLog PROC
 mov ecx, OFFSET factory_QAngleLog+4
 jmp vector_destructor
destroy_QAngleLog ENDP
PUBLIC destroy_QuaternionLog
destroy_QuaternionLog PROC
 mov ecx, OFFSET factory_QuaternionLog+4
 jmp vector_destructor
destroy_QuaternionLog ENDP
PUBLIC destroy_VMatrixLog
destroy_VMatrixLog PROC
 mov ecx, OFFSET factory_VMatrixLog+4
 jmp vector_destructor
destroy_VMatrixLog ENDP
PUBLIC destroy_StringLog
destroy_StringLog PROC
 mov ecx, OFFSET factory_StringLog+4
 jmp vector_destructor
destroy_StringLog ENDP
PUBLIC destroy_TimeLog
destroy_TimeLog PROC
 mov ecx, OFFSET factory_TimeLog+4
 jmp vector_destructor
destroy_TimeLog ENDP
END

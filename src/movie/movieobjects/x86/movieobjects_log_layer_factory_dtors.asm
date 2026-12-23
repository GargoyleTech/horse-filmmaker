; Cleanup of each typed log-layer factory callback vector.
.686p
.model flat
OPTION CASEMAP:NONE
EXTERN vector_destructor:NEAR
EXTERN factory_Int:BYTE
EXTERN factory_Float:BYTE
EXTERN factory_Bool:BYTE
EXTERN factory_Color:BYTE
EXTERN factory_Vector2:BYTE
EXTERN factory_Vector3:BYTE
EXTERN factory_Vector4:BYTE
EXTERN factory_QAngle:BYTE
EXTERN factory_Quaternion:BYTE
EXTERN factory_VMatrix:BYTE
EXTERN factory_String:BYTE
.code
PUBLIC destroy_Int
destroy_Int PROC
 mov ecx, OFFSET factory_Int+4
 jmp vector_destructor
destroy_Int ENDP
PUBLIC destroy_Float
destroy_Float PROC
 mov ecx, OFFSET factory_Float+4
 jmp vector_destructor
destroy_Float ENDP
PUBLIC destroy_Bool
destroy_Bool PROC
 mov ecx, OFFSET factory_Bool+4
 jmp vector_destructor
destroy_Bool ENDP
PUBLIC destroy_Color
destroy_Color PROC
 mov ecx, OFFSET factory_Color+4
 jmp vector_destructor
destroy_Color ENDP
PUBLIC destroy_Vector2
destroy_Vector2 PROC
 mov ecx, OFFSET factory_Vector2+4
 jmp vector_destructor
destroy_Vector2 ENDP
PUBLIC destroy_Vector3
destroy_Vector3 PROC
 mov ecx, OFFSET factory_Vector3+4
 jmp vector_destructor
destroy_Vector3 ENDP
PUBLIC destroy_Vector4
destroy_Vector4 PROC
 mov ecx, OFFSET factory_Vector4+4
 jmp vector_destructor
destroy_Vector4 ENDP
PUBLIC destroy_QAngle
destroy_QAngle PROC
 mov ecx, OFFSET factory_QAngle+4
 jmp vector_destructor
destroy_QAngle ENDP
PUBLIC destroy_Quaternion
destroy_Quaternion PROC
 mov ecx, OFFSET factory_Quaternion+4
 jmp vector_destructor
destroy_Quaternion ENDP
PUBLIC destroy_VMatrix
destroy_VMatrix PROC
 mov ecx, OFFSET factory_VMatrix+4
 jmp vector_destructor
destroy_VMatrix ENDP
PUBLIC destroy_String
destroy_String PROC
 mov ecx, OFFSET factory_String+4
 jmp vector_destructor
destroy_String ENDP
END

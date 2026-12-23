; Cleanup typed CDmVariant fallback arrays.
.686p
.model flat
OPTION CASEMAP:NONE
EXTERN vector_destructor:NEAR
EXTERN fallback_Time:BYTE
EXTERN fallback_Symbol:BYTE
EXTERN fallback_QAngle:BYTE
EXTERN fallback_Vector4:BYTE
EXTERN fallback_Vector2:BYTE
EXTERN fallback_Matrix:BYTE
EXTERN fallback_Color:BYTE
EXTERN fallback_Int:BYTE
EXTERN fallback_Bool:BYTE
EXTERN fallback_Float:BYTE
.code
PUBLIC destroy_Time
destroy_Time PROC
 mov ecx, OFFSET fallback_Time
 jmp vector_destructor
destroy_Time ENDP
PUBLIC destroy_Symbol
destroy_Symbol PROC
 mov ecx, OFFSET fallback_Symbol
 jmp vector_destructor
destroy_Symbol ENDP
PUBLIC destroy_QAngle
destroy_QAngle PROC
 mov ecx, OFFSET fallback_QAngle
 jmp vector_destructor
destroy_QAngle ENDP
PUBLIC destroy_Vector4
destroy_Vector4 PROC
 mov ecx, OFFSET fallback_Vector4
 jmp vector_destructor
destroy_Vector4 ENDP
PUBLIC destroy_Vector2
destroy_Vector2 PROC
 mov ecx, OFFSET fallback_Vector2
 jmp vector_destructor
destroy_Vector2 ENDP
PUBLIC destroy_Matrix
destroy_Matrix PROC
 mov ecx, OFFSET fallback_Matrix
 jmp vector_destructor
destroy_Matrix ENDP
PUBLIC destroy_Color
destroy_Color PROC
 mov ecx, OFFSET fallback_Color
 jmp vector_destructor
destroy_Color ENDP
PUBLIC destroy_Int
destroy_Int PROC
 mov ecx, OFFSET fallback_Int
 jmp vector_destructor
destroy_Int ENDP
PUBLIC destroy_Bool
destroy_Bool PROC
 mov ecx, OFFSET fallback_Bool
 jmp vector_destructor
destroy_Bool ENDP
PUBLIC destroy_Float
destroy_Float PROC
 mov ecx, OFFSET fallback_Float
 jmp vector_destructor
destroy_Float ENDP
END

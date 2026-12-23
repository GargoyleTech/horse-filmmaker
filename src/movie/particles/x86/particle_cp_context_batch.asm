.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN MinPositiveFloat:DWORD
EXTERN GetControlPointTransform:NEAR
.code
PUBLIC RemapScalarContextInit
RemapScalarContextInit PROC
 push ebp
 mov ebp, esp
 mov eax, [ebp+0ch]
 movss xmm0, dword ptr [MinPositiveFloat]
 mov ecx, [ebp+8]
 movss dword ptr [eax], xmm0
 fld dword ptr [ecx+34h]
 fstp dword ptr [eax+4]
 pop ebp
 ret 8
RemapScalarContextInit ENDP
END

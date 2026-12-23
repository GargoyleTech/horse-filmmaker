.686p
.xmm
.model flat
EXTERN invalid_vec:DWORD
.code
PUBLIC remap_cp_vector_context
remap_cp_vector_context PROC
 push ebp
 mov ebp, esp
 movss xmm0, invalid_vec
 mov eax, dword ptr [ebp + 0ch]
 mov ecx, dword ptr [ebp + 8]
 movss dword ptr [eax], xmm0
 movss xmm0, invalid_vec+4
 movss dword ptr [eax + 4], xmm0
 movss xmm0, invalid_vec+8
 movss dword ptr [eax + 8], xmm0
 fld dword ptr [ecx + 034h]
 fstp dword ptr [eax + 0ch]
 pop ebp
 ret 8
remap_cp_vector_context ENDP
END

; Reconstructed retained particle method.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN set_control_point:NEAR
.code
PUBLIC particle_remap_vector_cp_63f9b0
particle_remap_vector_cp_63f9b0 PROC
 push ebp
 mov ebp, esp
 sub esp, 0ch
 mov eax, ecx
 push ebx
 mov ebx, dword ptr [eax + 06ch]
 test ebx, ebx
 js short L63fa1c
 mov ecx, dword ptr [ebp + 8]
 push esi
 mov esi, dword ptr [eax + 074h]
 cmp esi, dword ptr [ecx + 044h]
 jge short L63fa1b
 push edi
 mov edi, dword ptr [eax + 070h]
 mov eax, esi
 cdq 
 and edx, 3
 add eax, edx
 mov edx, dword ptr [ecx + edi*4 + 0f8h]
 sar eax, 2
 imul eax, dword ptr [ecx + edi*4 + 0158h]
 and esi, 3
 add eax, esi
 movss xmm0, dword ptr [edx + eax*4]
 lea eax, [edx + eax*4]
 movss dword ptr [ebp - 0ch], xmm0
 movss xmm0, dword ptr [eax + 010h]
 movss dword ptr [ebp - 8], xmm0
 movss xmm0, dword ptr [eax + 020h]
 lea eax, [ebp - 0ch]
 push eax
 push ebx
 movss dword ptr [ebp - 4], xmm0
 call set_control_point
 pop edi
L63fa1b:
 pop esi
L63fa1c:
 pop ebx
 mov esp, ebp
 pop ebp
 ret 0ch
particle_remap_vector_cp_63f9b0 ENDP
END

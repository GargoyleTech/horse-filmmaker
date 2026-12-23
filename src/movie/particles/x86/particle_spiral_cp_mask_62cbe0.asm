; Reconstructed particle control-point mask.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __allshl:NEAR
.code
PUBLIC particle_spiral_cp_mask_62cbe0
particle_spiral_cp_mask_62cbe0 PROC
 push ebx
 push esi
 mov ebx, ecx
 mov ecx, dword ptr [ebx + 070h]
 push edi
 mov eax, 1
 xor edx, edx
 call __allshl
 mov ecx, dword ptr [ebx + 074h]
 mov esi, eax
 mov edi, edx
 cmp ecx, -1
 je short L62cc10
 mov eax, 1
 xor edx, edx
 call __allshl
 or eax, esi
 or edx, edi
L62cc10:
 pop edi
 pop esi
 pop ebx
 ret 
particle_spiral_cp_mask_62cbe0 ENDP
END

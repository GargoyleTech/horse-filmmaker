; Reconstructed particle control-point mask.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __allshl:NEAR
.code
PUBLIC particle_model_height_cp_mask_62ce30
particle_model_height_cp_mask_62ce30 PROC
 push esi
 mov esi, dword ptr [ecx + 078h]
 mov ecx, dword ptr [ecx + 074h]
 xor edx, edx
 mov eax, 1
 test esi, esi
 js short L62ce63
 push ebx
 push edi
 call __allshl
 mov edi, eax
 mov ebx, edx
 mov eax, 1
 xor edx, edx
 mov ecx, esi
 call __allshl
 or eax, edi
 pop edi
 or edx, ebx
 pop ebx
 pop esi
 ret 
L62ce63:
 pop esi
 jmp __allshl
particle_model_height_cp_mask_62ce30 ENDP
END

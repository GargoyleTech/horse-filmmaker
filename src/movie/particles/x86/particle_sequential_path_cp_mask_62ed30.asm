; Reconstructed control-point mask computation.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __allshl:NEAR
.code
PUBLIC particle_sequential_path_cp_mask_62ed30
particle_sequential_path_cp_mask_62ed30 PROC
 push ebx
 push esi
 mov esi, ecx
 mov ecx, dword ptr [esi + 080h]
 xor edx, edx
 push edi
 mov eax, 1
 cmp byte ptr [esi + 079h], dl
 je short L62ed78
 inc ecx
 call __allshl
 mov ecx, dword ptr [esi + 07ch]
 mov edi, eax
 mov ebx, edx
 add edi, -1
 adc ebx, -1
 mov eax, 1
 xor edx, edx
 call __allshl
 add eax, -1
 adc edx, -1
 not eax
 and eax, edi
 pop edi
 not edx
 pop esi
 and edx, ebx
 pop ebx
 ret 
L62ed78:
 call __allshl
 mov ecx, dword ptr [esi + 07ch]
 mov edi, eax
 mov ebx, edx
 mov eax, 1
 xor edx, edx
 call __allshl
 or eax, edi
 pop edi
 pop esi
 or edx, ebx
 pop ebx
 ret 
particle_sequential_path_cp_mask_62ed30 ENDP
END

; Reconstructed control-point mask computation.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __allshl:NEAR
.code
PUBLIC particle_along_path_cp_mask_62ea90
particle_along_path_cp_mask_62ea90 PROC
 push ebp
 mov ebp, esp
 sub esp, 8
 push ebx
 push esi
 push edi
 mov edi, ecx
 xor edx, edx
 mov eax, 1
 cmp byte ptr [edi + 088h], dl
 je short L62eae4
 mov esi, dword ptr [edi + 074h]
 mov ecx, esi
 call __allshl
 mov edi, dword ptr [edi + 078h]
 mov ebx, eax
 mov dword ptr [ebp - 4], edx
 cmp esi, edi
 jg short L62ead8
L62eac0:
 mov eax, 1
 xor edx, edx
 mov ecx, esi
 call __allshl
 or dword ptr [ebp - 4], edx
 inc esi
 or ebx, eax
 cmp esi, edi
 jle short L62eac0
L62ead8:
 mov edx, dword ptr [ebp - 4]
 pop edi
 pop esi
 mov eax, ebx
 pop ebx
 mov esp, ebp
 pop ebp
 ret 
L62eae4:
 mov ecx, dword ptr [edi + 078h]
 call __allshl
 mov ecx, dword ptr [edi + 074h]
 mov esi, eax
 mov ebx, edx
 mov eax, 1
 xor edx, edx
 call __allshl
 pop edi
 or eax, esi
 pop esi
 or edx, ebx
 pop ebx
 mov esp, ebp
 pop ebp
 ret 
particle_along_path_cp_mask_62ea90 ENDP
END

; Reconstructed retained particle method.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __allshl:NEAR
.code
PUBLIC particle_sphere_cp_mask_62ce90
particle_sphere_cp_mask_62ce90 PROC
 push ebp
 mov ebp, esp
 sub esp, 0ch
 push ebx
 push esi
 mov dword ptr [ebp - 4], ecx
 mov ecx, dword ptr [ecx + 090h]
 push edi
 mov eax, 1
 xor edx, edx
 call __allshl
 mov esi, eax
 mov eax, dword ptr [ebp - 4]
 mov ecx, dword ptr [eax + 094h]
 mov edi, edx
 mov ebx, esi
 mov dword ptr [ebp - 8], edx
 cmp ecx, -1
 je short L62ced9
 mov eax, 1
 xor edx, edx
 call __allshl
 or ebx, eax
 or dword ptr [ebp - 8], edx
 mov edx, dword ptr [ebp - 8]
L62ced9:
 mov ecx, dword ptr [ebp - 4]
 cmp byte ptr [ecx + 0a6h], 0
 je short L62cef3
 add esi, -1
 adc edi, -1
 not esi
 not edi
 or ebx, esi
 or edx, edi
L62cef3:
 pop edi
 pop esi
 mov eax, ebx
 pop ebx
 mov esp, ebp
 pop ebp
 ret 
particle_sphere_cp_mask_62ce90 ENDP
END

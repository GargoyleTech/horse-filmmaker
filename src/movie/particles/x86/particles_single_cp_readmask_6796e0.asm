.686p
.xmm
.model flat
EXTERN shift_left:PROC
.code
PUBLIC single_cp_readmask
single_cp_readmask PROC
 push esi
 mov esi, ecx
 mov ecx, dword ptr [esi + 070h]
 push edi
 mov eax, 1
 xor edx, edx
 call shift_left
 cmp byte ptr [esi + 06ch], 0
 mov edi, eax
 je L6796ff
 pop edi
 cdq 
 pop esi
 ret 
L6796ff:
 mov ecx, dword ptr [esi + 080h]
 mov eax, 1
 xor edx, edx
 call shift_left
 mov ecx, eax
 mov esi, edx
 mov eax, edi
 cdq 
 pop edi
 or edx, esi
 or eax, ecx
 pop esi
 ret 
single_cp_readmask ENDP
END

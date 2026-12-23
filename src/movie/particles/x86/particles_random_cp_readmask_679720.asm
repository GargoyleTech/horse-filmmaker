.686p
.xmm
.model flat
EXTERN shift_left:PROC
.code
PUBLIC random_cp_readmask
random_cp_readmask PROC
 push esi
 mov esi, ecx
 mov ecx, dword ptr [esi + 070h]
 push edi
 mov eax, 1
 xor edx, edx
 call shift_left
 cmp byte ptr [esi + 06ch], 0
 mov edi, eax
 je L67973f
 pop edi
 cdq 
 pop esi
 ret 
L67973f:
 mov ecx, dword ptr [esi + 074h]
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
random_cp_readmask ENDP
END

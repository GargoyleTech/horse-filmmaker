.686p
.xmm
.model flat
EXTERN shift_left:PROC
.code
PUBLIC lock_path_readmask
lock_path_readmask PROC
 push ebx
 push esi
 mov esi, ecx
 mov ecx, dword ptr [esi + 084h]
 xor edx, edx
 push edi
 mov eax, 1
 cmp byte ptr [esi + 07ch], dl
 je L67a5ab
 inc ecx
 call shift_left
 mov ecx, dword ptr [esi + 080h]
 mov edi, eax
 mov ebx, edx
 add edi, -1
 adc ebx, -1
 mov eax, 1
 xor edx, edx
 call shift_left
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
L67a5ab:
 call shift_left
 mov ecx, dword ptr [esi + 080h]
 mov edi, eax
 mov ebx, edx
 mov eax, 1
 xor edx, edx
 call shift_left
 or eax, edi
 pop edi
 pop esi
 or edx, ebx
 pop ebx
 ret 
lock_path_readmask ENDP
END

.686p
.xmm
.model flat
EXTERN particle_manager:DWORD
.code
PUBLIC snapshot_replace_once
snapshot_replace_once PROC
 push ebp
 mov ebp, esp
 push esi
 mov esi, dword ptr [ebp + 010h]
 cmp byte ptr [esi], 0
 jne L6649c4
 mov eax, particle_manager
 mov eax, dword ptr [eax + 013ch]
 mov edx, dword ptr [eax]
 mov edx, dword ptr [edx + 098h]
 push edi
 mov edi, dword ptr [ecx + 070h]
 mov ecx, dword ptr [ecx + 06ch]
 push edi
 push ecx
 mov ecx, dword ptr [ebp + 8]
 push ecx
 mov ecx, eax
 call edx
 mov byte ptr [esi], 1
 pop edi
L6649c4:
 pop esi
 pop ebp
 ret 0ch
snapshot_replace_once ENDP
END

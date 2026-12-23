; Reconstructed retained particle method.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN particle_manager:DWORD
.code
PUBLIC particle_random_model_sequence_62e9b0
particle_random_model_sequence_62e9b0 PROC
 push ebp
 mov ebp, esp
 push ecx
 push edi
 mov edi, dword ptr [ebp + 010h]
 mov dword ptr [ebp - 4], ecx
 test edi, edi
 je short L62ea1f
 push ebx
 push esi
 mov esi, dword ptr [ebp + 0ch]
L62e9c4:
 mov eax, esi
 cdq 
 and edx, 3
 lea ecx, [eax + edx]
 mov eax, dword ptr [ebp + 8]
 sar ecx, 2
 imul ecx, dword ptr [eax + 018ch]
 mov eax, dword ptr [eax + 012ch]
 mov edx, esi
 and edx, 3
 add ecx, edx
 lea ebx, [eax + ecx*4]
 mov eax, dword ptr [ebp - 4]
 mov ecx, dword ptr [particle_manager]
 mov ecx, dword ptr [ecx + 013ch]
 mov edx, dword ptr [ecx]
 mov edx, dword ptr [edx + 06ch]
 add eax, 070h
 push eax
 mov eax, dword ptr [ebp - 4]
 mov eax, dword ptr [eax + 0270h]
 push eax
 call edx
 xorps xmm0, xmm0
 inc esi
 dec edi
 cvtsi2ss xmm0, eax
 movss dword ptr [ebx], xmm0
 jne short L62e9c4
 pop esi
 pop ebx
L62ea1f:
 pop edi
 mov esp, ebp
 pop ebp
 ret 014h
particle_random_model_sequence_62e9b0 ENDP
END

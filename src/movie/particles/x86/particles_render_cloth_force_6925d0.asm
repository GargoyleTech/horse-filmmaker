.686p
.xmm
.model flat
EXTERN particle_manager:DWORD, two_hundred:DWORD, thousand:DWORD
.code
PUBLIC render_cloth_force
render_cloth_force PROC
 push ebp
 mov ebp, esp
 sub esp, 0ch
 push ebx
 mov ebx, dword ptr [ebp + 8]
 push esi
 mov esi, dword ptr [ebp + 0ch]
 push edi
 xor edi, edi
L6925e1:
 cmp edi, dword ptr [ebx + 044h]
 jl L6925f1
 mov dword ptr [esi], 0
 jmp L692694
L6925f1:
 mov edx, dword ptr [ebx + 0f8h]
 mov eax, edi
 shr eax, 2
 imul eax, dword ptr [ebx + 0158h]
 mov ecx, edi
 and ecx, 3
 add eax, ecx
 movss xmm0, dword ptr [edx + eax*4]
 lea eax, [edx + eax*4]
 movss dword ptr [ebp - 0ch], xmm0
 movss xmm0, dword ptr [eax + 010h]
 movss dword ptr [ebp - 8], xmm0
 movss xmm0, dword ptr [eax + 020h]
 mov eax, particle_manager
 movss dword ptr [ebp - 4], xmm0
 mov ecx, dword ptr [eax + 013ch]
 mov edx, dword ptr [ecx]
 mov edx, dword ptr [edx + 0b4h]
 push esi
 lea eax, [ebp - 0ch]
 push eax
 push 1
 call edx
 mov eax, particle_manager
 mov ecx, dword ptr [eax + 013ch]
 mov edx, dword ptr [ecx]
 movss xmm0, two_hundred
 mov eax, dword ptr [edx + 0b8h]
 push esi
 push ecx
 movss dword ptr [esp], xmm0
 push 1
 call eax
 mov ecx, particle_manager
 mov ecx, dword ptr [ecx + 013ch]
 mov edx, dword ptr [ecx]
 movss xmm0, thousand
 mov eax, dword ptr [edx + 0b8h]
 push esi
 push ecx
 movss dword ptr [esp], xmm0
 push 0ah
 call eax
L692694:
 inc edi
 add esi, 4
 cmp edi, 4
 jl L6925e1
 pop edi
 pop esi
 pop ebx
 mov esp, ebp
 pop ebp
 ret 8
render_cloth_force ENDP
END

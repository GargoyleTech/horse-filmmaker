.686p
.xmm
.model flat
EXTERN highest_cp:PROC, cp_at_time:PROC
EXTERN random_table:DWORD
.code
PUBLIC create_from_cps
create_from_cps PROC
 push ebp
 mov ebp, esp
 sub esp, 010h
 push ebx
 push esi
 mov esi, dword ptr [ebp + 8]
 mov ebx, ecx
 push edi
 mov ecx, esi
 mov dword ptr [ebp - 4], ebx
 call highest_cp
 mov ecx, 1
 sub ecx, dword ptr [ebx + 078h]
 add eax, ecx
 jne L61b0e6
 mov edi, dword ptr [ebp + 010h]
 test edi, edi
 je L61b208
 xorps xmm0, xmm0
 mov ecx, dword ptr [ebp + 0ch]
L61b0b5:
 mov eax, ecx
 cdq 
 and edx, 3
 add eax, edx
 sar eax, 2
 imul eax, dword ptr [esi + 015ch]
 mov edx, ecx
 and edx, 3
 add eax, edx
 mov edx, dword ptr [esi + 0fch]
 inc ecx
 dec edi
 movss dword ptr [edx + eax*4], xmm0
 jne L61b0b5
 pop edi
 pop esi
 pop ebx
 mov esp, ebp
 pop ebp
 ret 014h
L61b0e6:
 cmp dword ptr [ebp + 010h], 0
 je L61b208
 mov edi, dword ptr [ebp + 0ch]
L61b0f3:
 dec dword ptr [ebp + 010h]
 cmp byte ptr [ebx + 070h], 0
 mov ecx, esi
 je L61b13c
 call highest_cp
 mov ecx, dword ptr [esi + 0364h]
 lea edx, [ecx + 1]
 mov dword ptr [esi + 0364h], edx
 mov edx, dword ptr [esi + 0368h]
 add edx, ecx
 mov ecx, dword ptr [ebp + 018h]
 and edx, 0fffh
 inc eax
 xorps xmm0, xmm0
 cvtsi2ss xmm0, eax
 mulss xmm0, dword ptr [edx*4 + random_table]
 cvttss2si eax, xmm0
 mov dword ptr [ecx], eax
 jmp L61b14d
L61b13c:
 call highest_cp
 mov ecx, dword ptr [ebp + 018h]
 cmp dword ptr [ecx], eax
 jle L61b14d
 mov edx, dword ptr [ebx + 078h]
 mov dword ptr [ecx], edx
L61b14d:
 mov eax, edi
 cdq 
 and edx, 3
 add eax, edx
 mov edx, dword ptr [esi + 0158h]
 sar eax, 2
 imul edx, eax
 mov ebx, dword ptr [esi + 0100h]
 mov ecx, edi
 mov edi, dword ptr [esi + 0f8h]
 and ecx, 3
 add edx, ecx
 lea edi, [edi + edx*4]
 mov edx, dword ptr [esi + 0160h]
 imul edx, eax
 add edx, ecx
 lea ebx, [ebx + edx*4]
 lea edx, [ebp - 010h]
 push edx
 mov edx, dword ptr [esi + 0178h]
 imul edx, eax
 mov eax, dword ptr [esi + 0118h]
 add edx, ecx
 movss xmm0, dword ptr [eax + edx*4]
 push ecx
 mov ecx, dword ptr [ebp + 018h]
 mov edx, dword ptr [ecx]
 movss dword ptr [esp], xmm0
 push edx
 mov ecx, esi
 call cp_at_time
 movss xmm0, dword ptr [ebp - 010h]
 mov eax, dword ptr [ebp + 018h]
 movss dword ptr [ebx], xmm0
 movss xmm0, dword ptr [ebp - 0ch]
 movss dword ptr [ebx + 010h], xmm0
 movss xmm0, dword ptr [ebp - 8]
 movss dword ptr [ebx + 020h], xmm0
 movss xmm0, dword ptr [ebp - 010h]
 mov ebx, dword ptr [ebp - 4]
 movss dword ptr [edi], xmm0
 movss xmm0, dword ptr [ebp - 0ch]
 movss dword ptr [edi + 010h], xmm0
 movss xmm0, dword ptr [ebp - 8]
 movss dword ptr [edi + 020h], xmm0
 mov edi, dword ptr [ebp + 0ch]
 mov ecx, dword ptr [ebx + 074h]
 add dword ptr [eax], ecx
 inc edi
 cmp dword ptr [ebp + 010h], 0
 mov dword ptr [ebp + 0ch], edi
 jne L61b0f3
L61b208:
 pop edi
 pop esi
 pop ebx
 mov esp, ebp
 pop ebp
 ret 014h
create_from_cps ENDP
END

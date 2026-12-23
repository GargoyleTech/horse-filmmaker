.686p
.xmm
.model flat
EXTERN particle_manager:DWORD, one_float:DWORD
.code
PUBLIC remap_cp_visibility
remap_cp_visibility PROC
 push ebp
 mov ebp, esp
 sub esp, 014h
 push ebx
 push esi
 push edi
 mov edi, dword ptr [ebp + 8]
 mov esi, ecx
 mov ecx, dword ptr [edi + 07ch]
 mov eax, dword ptr [esi + 070h]
 dec ecx
 cmp eax, ecx
 jl L66c0db
 mov eax, ecx
L66c0db:
 mov ecx, particle_manager
 lea eax, [eax + eax*4]
 shl eax, 5
 add eax, dword ptr [edi + 080h]
 movq xmm0, qword ptr [eax]
 movq qword ptr [ebp - 014h], xmm0
 mov eax, dword ptr [eax + 8]
 movss xmm0, dword ptr [esi + 088h]
 mov dword ptr [ebp - 0ch], eax
 movss dword ptr [ebp - 4], xmm0
 mov ecx, dword ptr [ecx + 013ch]
 mov edx, dword ptr [ecx]
 mov edx, dword ptr [edx + 078h]
 lea eax, [ebp - 4]
 push eax
 lea eax, [ebp - 014h]
 push eax
 call edx
 fstp dword ptr [ebp - 8]
 xor ebx, ebx
 mov dword ptr [ebp + 8], ebx
 cmp dword ptr [edi + 044h], ebx
 jle L66c216
 movss xmm6, dword ptr [ebp - 8]
 xorps xmm5, xmm5
 movss xmm7, one_float
 nop 
L66c140:
 mov ecx, dword ptr [esi + 074h]
 movss xmm2, dword ptr [esi + 078h]
 movss xmm1, dword ptr [esi + 07ch]
 mov eax, ebx
 cdq 
 movss xmm4, dword ptr [esi + 080h]
 movss xmm3, dword ptr [esi + 084h]
 and edx, 3
 add edx, eax
 mov eax, dword ptr [edi + ecx*4 + 0158h]
 sar edx, 2
 imul eax, edx
 and ebx, 3
 add eax, ebx
 mov dword ptr [ebp - 8], ebx
 mov ebx, dword ptr [edi + ecx*4 + 0f8h]
 ucomiss xmm2, xmm1
 lea ebx, [ebx + eax*4]
 lahf 
 movaps xmm0, xmm6
 test ah, 044h
 jp L66c19e
 subss xmm0, xmm1
 comiss xmm0, xmm5
 jae L66c1c8
 movaps xmm0, xmm4
 jmp L66c1cb
L66c19e:
 subss xmm0, xmm2
 subss xmm1, xmm2
 divss xmm0, xmm1
 comiss xmm5, xmm0
 jbe L66c1b4
 movaps xmm0, xmm5
 jmp L66c1bc
L66c1b4:
 comiss xmm0, xmm7
 jbe L66c1bc
 movaps xmm0, xmm7
L66c1bc:
 subss xmm3, xmm4
 mulss xmm3, xmm0
 addss xmm3, xmm4
L66c1c8:
 movaps xmm0, xmm3
L66c1cb:
 cmp byte ptr [esi + 06ch], 0
 je L66c1f1
 mov eax, dword ptr [edi + ecx*4 + 0218h]
 mov ecx, dword ptr [edi + ecx*4 + 01b8h]
 imul eax, edx
 add eax, dword ptr [ebp - 8]
 movss xmm1, dword ptr [ecx + eax*4]
 mulss xmm1, xmm0
 movaps xmm0, xmm1
L66c1f1:
 movss xmm1, dword ptr [ebx]
 subss xmm0, xmm1
 mulss xmm0, dword ptr [ebp + 0ch]
 addss xmm0, xmm1
 movss dword ptr [ebx], xmm0
 mov ebx, dword ptr [ebp + 8]
 inc ebx
 mov dword ptr [ebp + 8], ebx
 cmp ebx, dword ptr [edi + 044h]
 jl L66c140
L66c216:
 pop edi
 pop esi
 pop ebx
 mov esp, ebp
 pop ebp
 ret 0ch
remap_cp_visibility ENDP
END

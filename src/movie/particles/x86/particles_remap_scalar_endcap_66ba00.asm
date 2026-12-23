.686p
.xmm
.model flat
EXTERN one_float:DWORD
.code
PUBLIC remap_scalar_endcap
remap_scalar_endcap PROC
 push ebp
 mov ebp, esp
 push esi
 mov esi, dword ptr [ebp + 8]
 cmp byte ptr [esi + 071h], 0
 push edi
 mov edi, ecx
 je L66bb59
 mov eax, dword ptr [ebp + 010h]
 cmp byte ptr [eax], 0
 jne L66bb59
 movss xmm6, one_float
 xorps xmm4, xmm4
 mov byte ptr [eax], 1
 mov ecx, dword ptr [edi + 070h]
 movss xmm0, dword ptr [edi + 07ch]
 movss xmm1, dword ptr [edi + 080h]
 mov eax, 1
 shl eax, cl
 movaps xmm3, xmm0
 movaps xmm5, xmm1
 test eax, 010080h
 je L66ba80
 comiss xmm0, xmm6
 jbe L66ba5c
 movaps xmm3, xmm6
 jmp L66ba69
L66ba5c:
 comiss xmm4, xmm0
 jbe L66ba66
 movaps xmm3, xmm4
 jmp L66ba69
L66ba66:
 movaps xmm3, xmm0
L66ba69:
 comiss xmm1, xmm6
 jbe L66ba73
 movaps xmm5, xmm6
 jmp L66ba80
L66ba73:
 comiss xmm4, xmm1
 jbe L66ba7d
 movaps xmm5, xmm4
 jmp L66ba80
L66ba7d:
 movaps xmm5, xmm1
L66ba80:
 xor ecx, ecx
 mov dword ptr [ebp + 8], ecx
 cmp dword ptr [esi + 044h], ecx
 jle L66bb59
 movss xmm7, dword ptr [ebp + 0ch]
 push ebx
L66ba94:
 mov ebx, dword ptr [edi + 070h]
 mov eax, ecx
 cdq 
 and edx, 3
 add eax, edx
 mov edx, dword ptr [esi + ebx*4 + 0158h]
 mov ebx, dword ptr [esi + ebx*4 + 0f8h]
 sar eax, 2
 imul edx, eax
 movss xmm2, dword ptr [edi + 074h]
 movss xmm1, dword ptr [edi + 078h]
 and ecx, 3
 add edx, ecx
 lea edx, [ebx + edx*4]
 mov dword ptr [ebp + 010h], edx
 mov edx, dword ptr [edi + 06ch]
 mov ebx, dword ptr [esi + edx*4 + 0158h]
 imul ebx, eax
 mov eax, dword ptr [esi + edx*4 + 0f8h]
 add ebx, ecx
 movss xmm0, dword ptr [eax + ebx*4]
 ucomiss xmm2, xmm1
 lahf 
 test ah, 044h
 jp L66baff
 subss xmm0, xmm1
 comiss xmm0, xmm4
 jb L66bafa
 movaps xmm0, xmm5
 jmp L66bb31
L66bafa:
 movaps xmm0, xmm3
 jmp L66bb31
L66baff:
 subss xmm0, xmm2
 subss xmm1, xmm2
 divss xmm0, xmm1
 comiss xmm4, xmm0
 jbe L66bb15
 movaps xmm1, xmm4
 jmp L66bb22
L66bb15:
 comiss xmm0, xmm6
 jbe L66bb1f
 movaps xmm1, xmm6
 jmp L66bb22
L66bb1f:
 movaps xmm1, xmm0
L66bb22:
 movaps xmm0, xmm5
 subss xmm0, xmm3
 mulss xmm0, xmm1
 addss xmm0, xmm3
L66bb31:
 mov eax, dword ptr [ebp + 010h]
 movss xmm1, dword ptr [eax]
 mov ecx, dword ptr [ebp + 8]
 subss xmm0, xmm1
 mulss xmm0, xmm7
 inc ecx
 addss xmm0, xmm1
 movss dword ptr [eax], xmm0
 mov dword ptr [ebp + 8], ecx
 cmp ecx, dword ptr [esi + 044h]
 jl L66ba94
 pop ebx
L66bb59:
 pop edi
 pop esi
 pop ebp
 ret 0ch
remap_scalar_endcap ENDP
END

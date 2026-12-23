.686p
.xmm
.model flat
EXTERN zero_float:DWORD, epsilon:DWORD, four_threes:OWORD, four_halves:OWORD
.code
PUBLIC normalize_vector
normalize_vector PROC
 push ebx
 mov ebx, esp
 sub esp, 8
 and esp, 0fffffff0h
 add esp, 4
 push ebp
 mov ebp, dword ptr [ebx + 4]
 mov dword ptr [esp + 4], ebp
 mov ebp, esp
 sub esp, 038h
 movss xmm0, zero_float
 movss xmm5, dword ptr [ecx + 070h]
 push esi
 mov esi, dword ptr [ecx + 06ch]
 push edi
 mov edi, dword ptr [ebx + 8]
 mov eax, 0aaaaaaabh
 mul dword ptr [edi + esi*4 + 0158h]
 mov eax, dword ptr [edi + esi*4 + 0f8h]
 mov edi, dword ptr [edi + 030h]
 movaps xmm6, xmm0
 shufps xmm6, xmm0, 0
 shufps xmm0, xmm0, 0
 shr edx, 3
 movaps xmmword ptr [ebp - 020h], xmm0
 movss xmm0, epsilon
 lea ecx, [edx + edx*2]
 shufps xmm0, xmm0, 0
 shufps xmm5, xmm5, 0
 movaps xmmword ptr [ebp - 010h], xmm0
 shl ecx, 4
L675f30:
 movaps xmm4, xmmword ptr [eax]
 movaps xmm1, xmmword ptr [eax + 010h]
 addps xmm1, xmmword ptr [ebp - 020h]
 movaps xmm2, xmmword ptr [eax + 020h]
 addps xmm2, xmmword ptr [ebp - 010h]
 addps xmm4, xmm6
 movaps xmm0, xmm1
 mulps xmm0, xmm1
 movaps xmm3, xmm4
 mulps xmm3, xmm4
 addps xmm0, xmm3
 movaps xmm3, xmm2
 mulps xmm3, xmm2
 addps xmm0, xmm3
 rsqrtps xmm3, xmm0
 movaps xmm7, xmm3
 mulps xmm7, xmm3
 mulps xmm7, xmm0
 movaps xmm0, four_threes
 subps xmm0, xmm7
 mulps xmm0, xmm3
 mulps xmm0, four_halves
 movaps xmm3, xmm0
 mulps xmm3, xmm4
 mulps xmm1, xmm0
 mulps xmm2, xmm0
 mulps xmm3, xmm5
 mulps xmm1, xmm5
 mulps xmm2, xmm5
 movaps xmmword ptr [eax], xmm3
 movaps xmmword ptr [eax + 010h], xmm1
 movaps xmmword ptr [eax + 020h], xmm2
 add eax, ecx
 dec edi
 jne L675f30
 pop edi
 pop esi
 mov esp, ebp
 pop ebp
 mov esp, ebx
 pop ebx
 ret 0ch
normalize_vector ENDP
END

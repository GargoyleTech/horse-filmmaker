.686p
.xmm
.model flat
EXTERN minus_one_vector:OWORD
.code
PUBLIC box_constraint
box_constraint PROC
 push ebx
 mov ebx, esp
 sub esp, 8
 and esp, 0fffffff0h
 add esp, 4
 push ebp
 mov ebp, dword ptr [ebx + 4]
 mov dword ptr [esp + 4], ebp
 mov ebp, esp
 mov eax, dword ptr [ecx + 084h]
 sub esp, 07ch
 push esi
 mov esi, dword ptr [ebx + 010h]
 mov edx, dword ptr [esi + 07ch]
 dec edx
 cmp eax, edx
 jl L5ee3dd
 mov eax, edx
L5ee3dd:
 movss xmm1, dword ptr [ecx + 070h]
 lea eax, [eax + eax*4]
 shl eax, 5
 add eax, dword ptr [esi + 080h]
 movss xmm2, dword ptr [ecx + 074h]
 movq xmm0, qword ptr [eax]
 mov eax, dword ptr [eax + 8]
 movq qword ptr [ebp - 0ch], xmm0
 movss xmm0, dword ptr [ebp - 0ch]
 addss xmm0, dword ptr [ecx + 06ch]
 addss xmm1, dword ptr [ebp - 8]
 mov dword ptr [ebp - 4], eax
 addss xmm2, dword ptr [ebp - 4]
 mov eax, 0aaaaaaabh
 mul dword ptr [esi + 0158h]
 xorps xmm6, xmm6
 movss xmm6, xmm0
 movaps xmm0, xmm6
 shufps xmm0, xmm0, 0
 movaps xmmword ptr [ebp - 040h], xmm0
 xorps xmm0, xmm0
 movss xmm0, xmm1
 movss xmm1, dword ptr [ecx + 07ch]
 addss xmm1, dword ptr [ebp - 8]
 shufps xmm0, xmm0, 0
 movaps xmm6, xmmword ptr minus_one_vector
 movaps xmmword ptr [ebp - 030h], xmm0
 xorps xmm0, xmm0
 movss xmm0, xmm2
 movss xmm2, dword ptr [ecx + 080h]
 addss xmm2, dword ptr [ebp - 4]
 shufps xmm0, xmm0, 0
 shr edx, 3
 movaps xmmword ptr [ebp - 020h], xmm0
 movss xmm0, dword ptr [ecx + 078h]
 addss xmm0, dword ptr [ebp - 0ch]
 mov eax, edx
 imul eax, dword ptr [ebx + 8]
 xorps xmm3, xmm3
 movss xmm3, xmm0
 movaps xmm0, xmm3
 shufps xmm0, xmm0, 0
 movaps xmmword ptr [ebp - 070h], xmm0
 xorps xmm0, xmm0
 movss xmm0, xmm1
 shufps xmm0, xmm0, 0
 lea eax, [eax + eax*2]
 movaps xmmword ptr [ebp - 060h], xmm0
 shl eax, 4
 add eax, dword ptr [esi + 0f8h]
 xorps xmm0, xmm0
 lea ecx, [edx + edx*2]
 mov edx, dword ptr [ebx + 0ch]
 movss xmm0, xmm2
 shufps xmm0, xmm0, 0
 movaps xmmword ptr [ebp - 050h], xmm0
 shl ecx, 4
L5ee4c7:
 movaps xmm0, xmmword ptr [eax]
 movaps xmm4, xmmword ptr [eax + 010h]
 movaps xmm5, xmmword ptr [eax + 020h]
 movaps xmm1, xmm0
 maxps xmm1, xmmword ptr [ebp - 040h]
 minps xmm1, xmmword ptr [ebp - 070h]
 movaps xmm2, xmm4
 maxps xmm2, xmmword ptr [ebp - 030h]
 minps xmm2, xmmword ptr [ebp - 060h]
 movaps xmm3, xmm5
 maxps xmm3, xmmword ptr [ebp - 020h]
 minps xmm3, xmmword ptr [ebp - 050h]
 cmpeqps xmm0, xmm1
 andps xmm6, xmm0
 movaps xmmword ptr [eax], xmm1
 movaps xmmword ptr [eax + 010h], xmm2
 movaps xmmword ptr [eax + 020h], xmm3
 cmpeqps xmm4, xmm2
 add eax, ecx
 dec edx
 andps xmm6, xmm4
 cmpeqps xmm5, xmm3
 andps xmm6, xmm5
 jne L5ee4c7
 xor eax, eax
 movmskps ecx, xmm6
 cmp ecx, 0fh
 setne al
 pop esi
 mov esp, ebp
 pop ebp
 mov esp, ebx
 pop ebx
 ret 014h
box_constraint ENDP
END

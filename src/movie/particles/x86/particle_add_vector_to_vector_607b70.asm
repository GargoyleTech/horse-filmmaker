; Reconstructed particle operator.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC particle_add_vector_to_vector_607b70
particle_add_vector_to_vector_607b70 PROC
 push ebp
 mov ebp, esp
 cmp dword ptr [ebp + 010h], 0
 je near ptr L607c30
 push ebx
 mov ebx, dword ptr [ebp + 0ch]
 push esi
 push edi
 mov edi, dword ptr [ebp + 8]
L607b86:
 mov esi, dword ptr [ecx + 080h]
 mov eax, ebx
 cdq 
 and edx, 3
 add eax, edx
 mov edx, ebx
 mov ebx, dword ptr [edi + esi*4 + 0158h]
 mov esi, dword ptr [edi + esi*4 + 0f8h]
 sar eax, 2
 imul ebx, eax
 movss xmm0, dword ptr [ecx + 070h]
 movss xmm1, dword ptr [ecx + 074h]
 movss xmm2, dword ptr [ecx + 078h]
 dec dword ptr [ebp + 010h]
 and edx, 3
 add ebx, edx
 mulss xmm0, dword ptr [esi + ebx*4]
 mulss xmm1, dword ptr [esi + ebx*4 + 010h]
 mulss xmm2, dword ptr [esi + ebx*4 + 020h]
 lea esi, [esi + ebx*4]
 mov ebx, dword ptr [ecx + 07ch]
 mov ebx, dword ptr [edi + ebx*4 + 0158h]
 imul ebx, eax
 mov eax, dword ptr [ecx + 07ch]
 mov eax, dword ptr [edi + eax*4 + 0f8h]
 add ebx, edx
 movss xmm3, dword ptr [eax + ebx*4]
 movss xmm4, dword ptr [eax + ebx*4 + 010h]
 movss xmm5, dword ptr [eax + ebx*4 + 020h]
 lea eax, [eax + ebx*4]
 mov ebx, dword ptr [ebp + 0ch]
 inc ebx
 cmp dword ptr [ebp + 010h], 0
 addss xmm3, xmm0
 addss xmm4, xmm1
 addss xmm5, xmm2
 movss dword ptr [eax], xmm3
 movss dword ptr [eax + 010h], xmm4
 movss dword ptr [eax + 020h], xmm5
 mov dword ptr [ebp + 0ch], ebx
 jne near ptr L607b86
 pop edi
 pop esi
 pop ebx
L607c30:
 pop ebp
 ret 014h
particle_add_vector_to_vector_607b70 ENDP
END

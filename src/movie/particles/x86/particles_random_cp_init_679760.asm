.686p
.xmm
.model flat
EXTERN zero_float:DWORD, neg_mask:OWORD, max_float:DWORD, random_table:DWORD
EXTERN set_cp:PROC
.code
PUBLIC random_cp_init
random_cp_init PROC
 push ebp
 mov ebp, esp
 mov eax, ecx
 movss xmm0, dword ptr [eax + 078h]
 comiss xmm0, zero_float
 mov ecx, dword ptr [ebp + 0ch]
 jb L67977f
 xorps xmm0, neg_mask
 jmp L679787
L67977f:
 movss xmm0, max_float
L679787:
 movss dword ptr [ecx], xmm0
 movss xmm1, dword ptr [eax + 088h]
 subss xmm1, dword ptr [eax + 07ch]
 push esi
 push edi
 lea esi, [ecx + 4]
 mov ecx, dword ptr [ebp + 8]
 mov edi, dword ptr [ecx + 0368h]
 mov edx, dword ptr [ecx + 0364h]
 add edx, edi
 add edi, edx
 and edi, 0fffh
 mulss xmm1, dword ptr [edi*4 + random_table]
 addss xmm1, dword ptr [eax + 07ch]
 movss dword ptr [esi], xmm1
 mov edi, dword ptr [ecx + 0368h]
 movss xmm0, dword ptr [eax + 080h]
 movss xmm1, dword ptr [eax + 08ch]
 lea edi, [edx + edi + 1]
 subss xmm1, xmm0
 and edi, 0fffh
 mulss xmm1, dword ptr [edi*4 + random_table]
 addss xmm1, xmm0
 movss dword ptr [esi + 4], xmm1
 mov edi, dword ptr [ecx + 0368h]
 movss xmm0, dword ptr [eax + 084h]
 movss xmm1, dword ptr [eax + 090h]
 lea edx, [edx + edi + 2]
 and edx, 0fffh
 subss xmm1, xmm0
 mulss xmm1, dword ptr [edx*4 + random_table]
 addss xmm1, xmm0
 movss dword ptr [esi + 8], xmm1
 add dword ptr [ecx + 0364h], 3
 cmp byte ptr [eax + 06ch], 0
 je L67984b
 mov eax, dword ptr [eax + 070h]
 push esi
 push eax
 call set_cp
L67984b:
 pop edi
 pop esi
 pop ebp
 ret 8
random_cp_init ENDP
END


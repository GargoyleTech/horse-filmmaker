.686p
.xmm
.model flat
EXTERN random_table:DWORD
.code
PUBLIC cp_orientation_init
cp_orientation_init PROC
 push ebp
 mov ebp, esp
 cmp byte ptr [ecx + 06eh], 0
 je L67996b
 mov eax, dword ptr [ebp + 8]
 movss xmm3, dword ptr [ecx + 078h]
 movss xmm0, dword ptr [ecx + 084h]
 push esi
 mov esi, dword ptr [eax + 0368h]
 push edi
 mov edi, dword ptr [eax + 0364h]
 lea edx, [edi + 1]
 mov dword ptr [eax + 0364h], edx
 movss xmm4, dword ptr [ecx + 07ch]
 add edi, esi
 subss xmm0, xmm3
 and edi, 0fffh
 mulss xmm0, dword ptr [edi*4 + random_table]
 movaps xmm1, xmm0
 movss xmm0, dword ptr [ecx + 088h]
 lea edi, [edx + 1]
 mov dword ptr [eax + 0364h], edi
 movss xmm5, dword ptr [ecx + 080h]
 add edx, esi
 subss xmm0, xmm4
 and edx, 0fffh
 mulss xmm0, dword ptr [edx*4 + random_table]
 movaps xmm2, xmm0
 movss xmm0, dword ptr [ecx + 08ch]
 add esi, edi
 lea ecx, [edi + 1]
 mov dword ptr [eax + 0364h], ecx
 mov eax, dword ptr [ebp + 0ch]
 and esi, 0fffh
 subss xmm0, xmm5
 mulss xmm0, dword ptr [esi*4 + random_table]
 pop edi
 addss xmm1, xmm3
 addss xmm2, xmm4
 addss xmm0, xmm5
 movss dword ptr [eax], xmm1
 movss dword ptr [eax + 4], xmm2
 movss dword ptr [eax + 8], xmm0
 pop esi
 pop ebp
 ret 8
L67996b:
 fld dword ptr [ecx + 078h]
 mov eax, dword ptr [ebp + 0ch]
 fstp dword ptr [eax]
 fld dword ptr [ecx + 07ch]
 fstp dword ptr [eax + 4]
 fld dword ptr [ecx + 080h]
 fstp dword ptr [eax + 8]
 pop ebp
 ret 8
cp_orientation_init ENDP
END

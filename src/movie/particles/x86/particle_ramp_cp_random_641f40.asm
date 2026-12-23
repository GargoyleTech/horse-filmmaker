; C_OP_RampCPLinearRandom::Operate retained implementation.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN random_table:DWORD
EXTERN set_control_point:NEAR
.code
PUBLIC particle_ramp_cp_random
particle_ramp_cp_random PROC
 push ebp
 mov ebp, esp
 mov eax, ecx
 mov ecx, dword ptr [ebp + 8]
 mov edx, dword ptr [ecx + 036ch]
 movss xmm0, dword ptr [eax + 07ch]
 subss xmm0, dword ptr [eax + 070h]
 movss xmm2, dword ptr [eax + 084h]
 subss xmm2, dword ptr [eax + 078h]
 movss xmm1, dword ptr [eax + 080h]
 subss xmm1, dword ptr [eax + 074h]
 sub esp, 0ch
 push esi
 mov esi, dword ptr [ecx + 0368h]
 add edx, esi
 add edx, esi
 mov esi, edx
 and esi, 0fffh
 mulss xmm0, dword ptr [esi*4 + random_table]
 addss xmm0, dword ptr [eax + 070h]
 lea esi, [edx + 1]
 add edx, 2
 and edx, 0fffh
 mulss xmm2, dword ptr [edx*4 + random_table]
 mov edx, dword ptr [ecx + 07ch]
 addss xmm2, dword ptr [eax + 078h]
 and esi, 0fffh
 mulss xmm1, dword ptr [esi*4 + random_table]
 addss xmm1, dword ptr [eax + 074h]
 mov eax, dword ptr [eax + 06ch]
 dec edx
 pop esi
 cmp eax, edx
 jge short L641fd2
 mov edx, eax
L641fd2:
 lea edx, [edx + edx*4]
 shl edx, 5
 add edx, dword ptr [ecx + 080h]
 movq xmm3, qword ptr [edx]
 movq qword ptr [ebp - 0ch], xmm3
 mov edx, dword ptr [edx + 8]
 movss xmm3, dword ptr [ecx + 048h]
 mulss xmm3, dword ptr [ebp + 0ch]
 mulss xmm0, xmm3
 addss xmm0, dword ptr [ebp - 0ch]
 movss dword ptr [ebp - 0ch], xmm0
 movss xmm0, dword ptr [ebp - 8]
 mov dword ptr [ebp - 4], edx
 mulss xmm1, xmm3
 addss xmm0, xmm1
 lea edx, [ebp - 0ch]
 movss dword ptr [ebp - 8], xmm0
 movss xmm0, dword ptr [ebp - 4]
 push edx
 mulss xmm2, xmm3
 addss xmm0, xmm2
 push eax
 movss dword ptr [ebp - 4], xmm0
 call set_control_point
 mov esp, ebp
 pop ebp
 ret 0ch
particle_ramp_cp_random ENDP
END

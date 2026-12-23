; Reconstructed retained particle method.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC particle_end_cap_timed_decay_645a20
particle_end_cap_timed_decay_645a20 PROC
 push ebp
 mov ebp, esp
 mov eax, dword ptr [ebp + 8]
 cmp byte ptr [eax + 071h], 0
 je short L645a77
 movss xmm0, dword ptr [eax + 034h]
 subss xmm0, dword ptr [eax + 038h]
 comiss xmm0, dword ptr [ecx + 06ch]
 jbe short L645a77
 xor ecx, ecx
 cmp dword ptr [eax + 044h], ecx
 jle short L645a77
 push ebx
 push esi
 lea edx, [ecx + 1]
 push edi
 db 08dh,0a4h,024h,000h,000h,000h,000h
L645a50:
 mov edi, dword ptr [eax + 0390h]
 mov ebx, dword ptr [eax + 0394h]
 mov esi, ecx
 and esi, 0ffffffh
 mov dword ptr [ebx + edi*4], esi
 add dword ptr [eax + 0390h], edx
 add ecx, edx
 cmp ecx, dword ptr [eax + 044h]
 jl short L645a50
 pop edi
 pop esi
 pop ebx
L645a77:
 pop ebp
 ret 0ch
particle_end_cap_timed_decay_645a20 ENDP
END

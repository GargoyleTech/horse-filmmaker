.686p
.xmm
.model flat
EXTERN one_float:DWORD
.code
PUBLIC visibility_scalar_init
visibility_scalar_init PROC
 mov eax, ecx
 mov ecx, dword ptr [eax + 074h]
 mov edx, 1
 shl edx, cl
 test edx, 010080h
 je L678cb3
 movss xmm0, dword ptr [eax + 080h]
 movss xmm1, one_float
 comiss xmm0, xmm1
 xorps xmm2, xmm2
 jbe L678c81
 movaps xmm0, xmm1
 jmp L678c89
L678c81:
 comiss xmm2, xmm0
 jbe L678c89
 movaps xmm0, xmm2
L678c89:
 movss dword ptr [eax + 080h], xmm0
 movss xmm0, dword ptr [eax + 084h]
 comiss xmm0, xmm1
 jbe L678ca3
 movaps xmm0, xmm1
 jmp L678cab
L678ca3:
 comiss xmm2, xmm0
 jbe L678cab
 movaps xmm0, xmm2
L678cab:
 movss dword ptr [eax + 084h], xmm0
L678cb3:
 mov ecx, dword ptr [eax + 070h]
 cmp ecx, 03fh
 jle L678cc6
 mov ecx, 03fh
 mov dword ptr [eax + 070h], ecx
 ret 4
L678cc6:
 xor edx, edx
 test ecx, ecx
 sets dl
 dec edx
 and ecx, edx
 mov dword ptr [eax + 070h], ecx
 ret 4
visibility_scalar_init ENDP
END

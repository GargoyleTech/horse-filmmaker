.686p
.xmm
.model flat
EXTERN one_float:DWORD
.code
PUBLIC sequence_model_init
sequence_model_init PROC
 mov edx, ecx
 mov eax, dword ptr [edx + 06ch]
 cmp eax, 03fh
 jg L679ef7
 test eax, eax
 jns L679ef2
 xor eax, eax
 jmp L679efc
L679ef2:
 cmp eax, 03fh
 jle L679efc
L679ef7:
 mov eax, 03fh
L679efc:
 mov ecx, dword ptr [edx + 070h]
 mov dword ptr [edx + 06ch], eax
 mov eax, 1
 shl eax, cl
 test eax, 010080h
 je L679f62
 movss xmm0, dword ptr [edx + 07ch]
 movss xmm1, one_float
 comiss xmm0, xmm1
 xorps xmm2, xmm2
 jbe L679f2a
 movaps xmm0, xmm1
 jmp L679f32
L679f2a:
 comiss xmm2, xmm0
 jbe L679f32
 movaps xmm0, xmm2
L679f32:
 movss dword ptr [edx + 07ch], xmm0
 movss xmm0, dword ptr [edx + 080h]
 comiss xmm0, xmm1
 jbe L679f52
 movaps xmm0, xmm1
 movss dword ptr [edx + 080h], xmm0
 ret 4
L679f52:
 comiss xmm2, xmm0
 jbe L679f5a
 movaps xmm0, xmm2
L679f5a:
 movss dword ptr [edx + 080h], xmm0
L679f62:
 ret 4
sequence_model_init ENDP
END

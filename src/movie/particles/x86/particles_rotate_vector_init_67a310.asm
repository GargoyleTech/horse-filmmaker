.686p
.xmm
.model flat
EXTERN origin:DWORD, one_float:DWORD, vector_normalize:PROC
.code
PUBLIC rotate_vector_init
rotate_vector_init PROC
 movss xmm0, origin
 ucomiss xmm0, dword ptr [ecx + 070h]
 xorps xmm0, xmm0
 movss xmm1, one_float
 lea edx, [ecx + 070h]
 lahf 
 test ah, 044h
 jp L67a362
 movss xmm2, origin+4
 ucomiss xmm2, dword ptr [edx + 4]
 lahf 
 test ah, 044h
 jp L67a362
 movss xmm2, origin+8
 ucomiss xmm2, dword ptr [edx + 8]
 lahf 
 test ah, 044h
 jp L67a362
 movss dword ptr [edx], xmm0
 movss dword ptr [edx + 4], xmm0
 movss dword ptr [edx + 8], xmm1
L67a362:
 movss xmm2, origin
 ucomiss xmm2, dword ptr [ecx + 07ch]
 push esi
 lea esi, [ecx + 07ch]
 lahf 
 test ah, 044h
 jp L67a3aa
 movss xmm2, origin+4
 ucomiss xmm2, dword ptr [esi + 4]
 lahf 
 test ah, 044h
 jp L67a3aa
 movss xmm2, origin+8
 ucomiss xmm2, dword ptr [esi + 8]
 lahf 
 test ah, 044h
 jp L67a3aa
 movss dword ptr [esi], xmm0
 movss dword ptr [esi + 4], xmm0
 movss dword ptr [esi + 8], xmm1
L67a3aa:
 push edx
 call vector_normalize
 fstp st(0)
 push esi
 call vector_normalize
 fstp st(0)
 add esp, 8
 pop esi
 ret 4
rotate_vector_init ENDP
END

.686p
.xmm
.model flat
EXTERN origin:DWORD, one_float:DWORD, vector_normalize:PROC
.code
PUBLIC shared_rotation_init
shared_rotation_init PROC
 movss xmm0, origin
 add ecx, 06ch
 ucomiss xmm0, dword ptr [ecx]
 lahf 
 test ah, 044h
 jp L67a2f1
 movss xmm0, origin+4
 ucomiss xmm0, dword ptr [ecx + 4]
 lahf 
 test ah, 044h
 jp L67a2f1
 movss xmm0, origin+8
 ucomiss xmm0, dword ptr [ecx + 8]
 lahf 
 test ah, 044h
 jp L67a2f1
 xorps xmm0, xmm0
 movss dword ptr [ecx], xmm0
 movss dword ptr [ecx + 4], xmm0
 movss xmm0, one_float
 movss dword ptr [ecx + 8], xmm0
L67a2f1:
 push ecx
 call vector_normalize
 fstp st(0)
 pop ecx
 ret 4
shared_rotation_init ENDP
END

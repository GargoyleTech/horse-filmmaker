.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ParticleMultiplier:DWORD
.code
PUBLIC ContinuousEmitterInit
ContinuousEmitterInit PROC
loc_105fab00:
    xorps xmm0, xmm0
loc_105fab03:
    comiss xmm0, dword ptr [ecx + 074h]
loc_105fab07:
    jbe loc_105fab0e
loc_105fab09:
    movss dword ptr [ecx + 074h], xmm0
loc_105fab0e:
    comiss xmm0, dword ptr [ecx + 06ch]
loc_105fab12:
    jbe loc_105fab19
loc_105fab14:
    movss dword ptr [ecx + 06ch], xmm0
loc_105fab19:
    movd xmm0, dword ptr [ParticleMultiplier]
loc_105fab21:
    mov eax, dword ptr [ecx + 084h]
loc_105fab27:
    cvtdq2ps xmm0, xmm0
loc_105fab2a:
    mulss xmm0, dword ptr [ecx + 074h]
loc_105fab2f:
    movss dword ptr [ecx + 074h], xmm0
loc_105fab34:
    test eax, eax
loc_105fab36:
    js loc_105fab3d
loc_105fab38:
    cmp eax, 3
loc_105fab3b:
    jle loc_105fab47
loc_105fab3d:
    mov dword ptr [ecx + 080h], 0ffffffffh
loc_105fab47:
    ret 4
ContinuousEmitterInit ENDP
END

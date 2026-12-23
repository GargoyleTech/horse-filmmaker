.686p
.xmm
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC ConstrainPathInitParams
ConstrainPathInitParams PROC
loc_105f2530:
    movss xmm0, dword ptr [ecx + 06ch]
loc_105f2535:
    movss xmm1, dword ptr [ecx + 070h]
loc_105f253a:
    comiss xmm0, xmm1
loc_105f253d:
    jbe loc_105f2542
loc_105f253f:
    movaps xmm1, xmm0
loc_105f2542:
    movss dword ptr [ecx + 070h], xmm1
loc_105f2547:
    movss xmm1, dword ptr [ecx + 074h]
loc_105f254c:
    comiss xmm0, xmm1
loc_105f254f:
    jbe loc_105f2554
loc_105f2551:
    movaps xmm1, xmm0
loc_105f2554:
    movss dword ptr [ecx + 074h], xmm1
loc_105f2559:
    movss xmm1, dword ptr [ecx + 078h]
loc_105f255e:
    comiss xmm0, xmm1
loc_105f2561:
    jbe loc_105f256b
loc_105f2563:
    movss dword ptr [ecx + 078h], xmm0
loc_105f2568:
    ret 4
loc_105f256b:
    movss dword ptr [ecx + 078h], xmm1
loc_105f2570:
    ret 4
ConstrainPathInitParams ENDP
END

.686p
.xmm
.model flat
OPTION CASEMAP:NONE

EXTERN ProfileGroup:DWORD
EXTERN ProfileName:DWORD
EXTERN __imp__g_VProfCurrentProfile:DWORD
EXTERN __imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z:DWORD
EXTERN __imp_?ExitScope@CVProfile@@QAEXXZ:DWORD
EXTERN MinTime:DWORD
EXTERN UpdatePrev:NEAR
EXTERN FirstFrame:NEAR
EXTERN ParticleManager:DWORD
EXTERN AttachKill:NEAR
EXTERN FloatPointOne:DWORD
EXTERN MaxTime:NEAR
EXTERN FloatTen:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN Memset:NEAR
EXTERN CopyAttributes:NEAR
EXTERN CheckOperator:NEAR
EXTERN ApplyKill:NEAR
EXTERN EmitInit:NEAR
EXTERN KillBuffers:DWORD
EXTERN KillBufferUse:DWORD
EXTERN BloatBounds:NEAR

.code
PUBLIC _IfmParticleSimulate
_IfmParticleSimulate PROC
    push ebp
    mov ebp, esp
    sub esp, 024h
    push esi
    push 4
    push 0
    push OFFSET ProfileGroup
    mov esi, ecx
    mov ecx, dword ptr [__imp__g_VProfCurrentProfile]
    push 0
    push OFFSET ProfileName
    mov dword ptr [ebp - 014h], esi
    call dword ptr [__imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z]
    cmp byte ptr [esi + 070h], 0
    jne near ptr loc_5e6a7a
    cmp dword ptr [esi + 060h], 0
    je near ptr loc_5e6a7a
    movss xmm0, dword ptr [esi + 034h]
    xorps xmm3, xmm3
    comiss xmm3, xmm0
    jbe short loc_5e651a
    movss xmm1, dword ptr [ebp + 8]
    cvtps2pd xmm2, xmm1
    comisd xmm2, qword ptr [MinTime]
    jb near ptr loc_5e6a7a
    addss xmm0, xmm1
    movss dword ptr [esi + 034h], xmm0
    xorps xmm2, xmm2
    movss xmm2, xmm0
    push ecx
    movaps xmm0, xmm2
    shufps xmm0, xmm0, 0
    mov ecx, esi
    movaps xmmword ptr [esi + 020h], xmm0
    movss dword ptr [esp], xmm1
    call UpdatePrev
    mov ecx, dword ptr [__imp__g_VProfCurrentProfile]
    call dword ptr [__imp_?ExitScope@CVProfile@@QAEXXZ]
    pop esi
    mov esp, ebp
    pop ebp
    ret 4
loc_5e651a:
    mov eax, dword ptr [esi + 0350h]
    test al, 1
    je short loc_5e6537
    mov ecx, esi
    call FirstFrame
    and dword ptr [esi + 0350h], 0fffffffeh
    xorps xmm3, xmm3
    jmp short loc_5e654d
loc_5e6537:
    test al, 2
    jne short loc_5e654d
    movss xmm0, dword ptr [esi + 04ch]
    push ecx
    mov ecx, esi
    movss dword ptr [esp], xmm0
    call UpdatePrev
loc_5e654d:
    movss xmm0, dword ptr [ebp + 8]
    movsd xmm1, qword ptr [MinTime]
    cvtps2pd xmm0, xmm0
    comisd xmm1, xmm0
    ja near ptr loc_5e6a7a
    xor eax, eax
    mov byte ptr [esi + 06eh], al
    mov byte ptr [ebp - 2], al
    cmp dword ptr [esi + 0394h], eax
    jne short loc_5e658a
    mov ecx, dword ptr [ParticleManager]
    push esi
    call AttachKill
    xorps xmm3, xmm3
    mov byte ptr [ebp - 2], 1
loc_5e658a:
    movss xmm0, dword ptr [ebp + 8]
    movss xmm4, dword ptr [FloatPointOne]
    push edi
    mov edi, dword ptr [esi + 060h]
    movss xmm1, dword ptr [edi + 03bch]
    comiss xmm1, xmm3
    movss dword ptr [ebp - 018h], xmm0
    movss dword ptr [ebp - 010h], xmm4
    jbe short loc_5e65c9
    mov ecx, esi
    call MaxTime
    fstp dword ptr [ebp - 010h]
    movss xmm4, dword ptr [ebp - 010h]
    movss xmm0, dword ptr [ebp - 018h]
    xorps xmm3, xmm3
loc_5e65c9:
    movss xmm1, dword ptr [edi + 03c0h]
    ucomiss xmm1, xmm3
    lahf
    test ah, 044h
    jnp short loc_5e6618
    mov eax, dword ptr [esi + 035ch]
    cmp eax, dword ptr [edi + 03cch]
    jg short loc_5e6618
    movss xmm2, dword ptr [esi + 034h]
    movaps xmm5, xmm2
    addss xmm5, dword ptr [ebp + 8]
    comiss xmm5, xmm1
    jbe short loc_5e6611
    subss xmm1, xmm2
    movaps xmm0, xmm1
    movss xmm1, dword ptr [edi + 03c4h]
    comiss xmm1, xmm0
    jbe short loc_5e6611
    movaps xmm0, xmm1
loc_5e6611:
    inc eax
    mov dword ptr [esi + 035ch], eax
loc_5e6618:
    movaps xmm1, xmm4
    mulss xmm1, dword ptr [FloatTen]
    comiss xmm1, xmm0
    ja short loc_5e662b
    movaps xmm0, xmm1
loc_5e662b:
    movaps xmm1, xmm0
    addss xmm1, dword ptr [esi + 040h]
    comiss xmm1, dword ptr [esi + 03ch]
    movss dword ptr [esi + 040h], xmm1
    jb short loc_5e664b
    movss xmm2, dword ptr [esi + 034h]
    comiss xmm2, xmm1
    jbe short loc_5e664b
    movaps xmm0, xmm3
loc_5e664b:
    comiss xmm0, xmm3
    movss xmm2, dword ptr [edi + 03c8h]
    addss xmm2, dword ptr [esi + 054h]
    movss dword ptr [ebp - 01ch], xmm2
    mov byte ptr [ebp - 1], 0
    jbe near ptr loc_5e69cb
    jmp short loc_5e667a
    db 08dh, 064h, 024h, 000h ; alignment nop
loc_5e6670:
    movss xmm2, dword ptr [ebp - 01ch]
    movss xmm4, dword ptr [ebp - 010h]
loc_5e667a:
    comiss xmm0, xmm4
    movaps xmm1, xmm0
    jbe short loc_5e6687
    movaps xmm1, xmm4
    jmp short loc_5e66a7
loc_5e6687:
    comiss xmm2, xmm0
    jbe short loc_5e66a7
    mov eax, dword ptr [esi + 060h]
    movaps xmm1, xmm2
    movss xmm2, dword ptr [eax + 03c8h]
    ucomiss xmm2, xmm3
    lahf
    test ah, 044h
    jnp short loc_5e66a7
    mov byte ptr [ebp - 1], 1
loc_5e66a7:
    subss xmm0, xmm1
    movss dword ptr [ebp - 018h], xmm0
    movss xmm0, dword ptr [esi + 048h]
    ucomiss xmm0, xmm3
    lahf
    test ah, 044h
    jnp short loc_5e66c3
    movss dword ptr [esi + 04ch], xmm0
loc_5e66c3:
    cmp byte ptr [ebp - 1], 0
    movss xmm0, dword ptr [esi + 034h]
    movss dword ptr [esi + 03ch], xmm0
    addss xmm0, xmm1
    movss dword ptr [esi + 048h], xmm1
    movss dword ptr [esi + 034h], xmm0
    xorps xmm1, xmm1
    movss xmm1, xmm0
    movaps xmm0, xmm1
    shufps xmm0, xmm0, 0
    movaps xmmword ptr [esi + 020h], xmm0
    je near ptr loc_5e681c
    cmp dword ptr [esi + 0e8h], 0
    jne near ptr loc_5e6815
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov eax, dword ptr [esi + 0d8h]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    mov edi, 013h
    add eax, edi
    push eax
    call edx
    test eax, eax
    jne short loc_5e6729
    xor ecx, ecx
    jmp short loc_5e6732
loc_5e6729:
    lea ecx, [edi + eax*1]
    and ecx, 0fffffff0h
    mov dword ptr [ecx - 4], eax
loc_5e6732:
    mov eax, dword ptr [esi + 0d8h]
    push eax
    push 0
    push ecx
    mov dword ptr [esi + 0e8h], ecx
    call Memset
    lea eax, [esi + 0f8h]
    lea edi, [esi + 0278h]
    mov ecx, 030h
    mov esi, eax
    add esp, 0ch
    rep movsd
    mov edx, 4
loc_5e6764:
    cmp dword ptr [eax + 060h], 0
    mov ecx, dword ptr [ebp - 014h]
    je short loc_5e6781
    mov esi, dword ptr [eax]
    sub esi, dword ptr [ecx + 0dch]
    add esi, dword ptr [ecx + 0e8h]
    mov dword ptr [eax + 0180h], esi
loc_5e6781:
    cmp dword ptr [eax + 064h], 0
    je short loc_5e679c
    mov esi, dword ptr [eax + 4]
    sub esi, dword ptr [ecx + 0dch]
    add esi, dword ptr [ecx + 0e8h]
    mov dword ptr [eax + 0184h], esi
loc_5e679c:
    cmp dword ptr [eax + 068h], 0
    je short loc_5e67b7
    mov esi, dword ptr [eax + 8]
    sub esi, dword ptr [ecx + 0dch]
    add esi, dword ptr [ecx + 0e8h]
    mov dword ptr [eax + 0188h], esi
loc_5e67b7:
    cmp dword ptr [eax + 06ch], 0
    je short loc_5e67d2
    mov esi, dword ptr [eax + 0ch]
    sub esi, dword ptr [ecx + 0dch]
    add esi, dword ptr [ecx + 0e8h]
    mov dword ptr [eax + 018ch], esi
loc_5e67d2:
    cmp dword ptr [eax + 070h], 0
    je short loc_5e67ed
    mov esi, dword ptr [eax + 010h]
    sub esi, dword ptr [ecx + 0dch]
    add esi, dword ptr [ecx + 0e8h]
    mov dword ptr [eax + 0190h], esi
loc_5e67ed:
    cmp dword ptr [eax + 074h], 0
    je short loc_5e6808
    mov esi, dword ptr [eax + 014h]
    sub esi, dword ptr [ecx + 0dch]
    add esi, dword ptr [ecx + 0e8h]
    mov dword ptr [eax + 0194h], esi
loc_5e6808:
    add eax, 018h
    dec edx
    jne near ptr loc_5e6764
    mov esi, dword ptr [ebp - 014h]
loc_5e6815:
    mov ecx, esi
    call CopyAttributes
loc_5e681c:
    mov edx, dword ptr [esi + 060h]
    xor ecx, ecx
    mov dword ptr [esi + 036ch], ecx
    mov eax, dword ptr [edx + 0434h]
    mov dword ptr [ebp - 8], eax
    mov dword ptr [ebp - 0ch], ecx
    cmp eax, ecx
    jle near ptr loc_5e68bf
    jmp short loc_5e6840
    db 08dh, 049h, 000h ; alignment nop
loc_5e6840:
    mov eax, dword ptr [esi + 060h]
    mov ecx, dword ptr [eax + 0428h]
    mov edx, dword ptr [ebp - 0ch]
    mov edi, dword ptr [ecx + edx*4]
    mov eax, dword ptr [edi]
    mov edx, dword ptr [eax + 088h]
    mov ecx, edi
    call edx
    test al, al
    je short loc_5e68b3
    push 0
    lea eax, [ebp - 020h]
    push eax
    push edi
    mov ecx, esi
    call CheckOperator
    test al, al
    je short loc_5e68b3
    mov eax, dword ptr [esi + 060h]
    mov ecx, dword ptr [eax + 04b4h]
    mov eax, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ecx + eax*4]
    add ecx, dword ptr [esi + 084h]
    mov edx, dword ptr [edi]
    movss xmm0, dword ptr [ebp - 020h]
    mov edx, dword ptr [edx + 028h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    push esi
    mov ecx, edi
    call edx
    cmp dword ptr [esi + 0390h], 0
    je short loc_5e68ac
    mov ecx, esi
    call ApplyKill
loc_5e68ac:
    add dword ptr [esi + 036ch], 011h
loc_5e68b3:
    mov eax, dword ptr [ebp - 0ch]
    inc eax
    mov dword ptr [ebp - 0ch], eax
    cmp eax, dword ptr [ebp - 8]
    jl short loc_5e6840
loc_5e68bf:
    push 0
    push esi
    call EmitInit
    mov eax, dword ptr [esi + 060h]
    xor ecx, ecx
    mov dword ptr [esi + 036ch], ecx
    mov eax, dword ptr [eax + 0434h]
    add esp, 8
    mov dword ptr [ebp - 8], eax
    cmp dword ptr [esi + 044h], ecx
    je near ptr loc_5e697b
    mov dword ptr [ebp - 0ch], ecx
    cmp eax, ecx
    jle near ptr loc_5e697b
loc_5e68f2:
    mov ecx, dword ptr [esi + 060h]
    mov edx, dword ptr [ecx + 0428h]
    mov eax, dword ptr [ebp - 0ch]
    mov edi, dword ptr [edx + eax*4]
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 088h]
    mov ecx, edi
    call eax
    test al, al
    jne short loc_5e696b
    push 0
    lea ecx, [ebp - 024h]
    push ecx
    push edi
    mov ecx, esi
    call CheckOperator
    test al, al
    je short loc_5e696b
    mov eax, dword ptr [esi + 060h]
    mov ecx, dword ptr [eax + 04b4h]
    mov eax, dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ecx + eax*4]
    add ecx, dword ptr [esi + 084h]
    mov edx, dword ptr [edi]
    movss xmm0, dword ptr [ebp - 024h]
    mov edx, dword ptr [edx + 028h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    push esi
    mov ecx, edi
    call edx
    cmp dword ptr [esi + 0390h], 0
    je short loc_5e695e
    mov ecx, esi
    call ApplyKill
loc_5e695e:
    cmp dword ptr [esi + 044h], 0
    je short loc_5e697b
    add dword ptr [esi + 036ch], 011h
loc_5e696b:
    mov eax, dword ptr [ebp - 0ch]
    inc eax
    mov dword ptr [ebp - 0ch], eax
    cmp eax, dword ptr [ebp - 8]
    jl near ptr loc_5e68f2
loc_5e697b:
    mov eax, dword ptr [esi + 060h]
    mov eax, dword ptr [eax + 0448h]
    xor edi, edi
    mov dword ptr [ebp - 8], eax
    test eax, eax
    jle short loc_5e69ba
    db 08dh, 049h, 000h ; alignment nop
loc_5e6990:
    mov eax, dword ptr [esi + 060h]
    mov ecx, dword ptr [eax + 043ch]
    mov eax, dword ptr [eax + 04c8h]
    mov eax, dword ptr [eax + edi*4]
    add eax, dword ptr [esi + 084h]
    mov ecx, dword ptr [ecx + edi*4]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 02ch]
    push eax
    push esi
    call edx
    inc edi
    cmp edi, dword ptr [ebp - 8]
    jl short loc_5e6990
loc_5e69ba:
    movss xmm0, dword ptr [ebp - 018h]
    xorps xmm3, xmm3
    comiss xmm0, xmm3
    ja near ptr loc_5e6670
loc_5e69cb:
    mov edi, dword ptr [esi + 0a4h]
    test edi, edi
    je short loc_5e6a1c
    jmp short loc_5e69e0
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h ; alignment nop
    mov edi, edi
loc_5e69e0:
    movss xmm0, dword ptr [ebp + 8]
    mov dword ptr [edi + 0390h], 0
    mov eax, dword ptr [esi + 0394h]
    push ecx
    mov ecx, edi
    mov dword ptr [edi + 0394h], eax
    movss dword ptr [esp], xmm0
    call _IfmParticleSimulate
    mov dword ptr [edi + 0394h], 0
    mov edi, dword ptr [edi + 088h]
    test edi, edi
    jne short loc_5e69e0
loc_5e6a1c:
    xor edx, edx
    pop edi
    cmp byte ptr [ebp - 2], dl
    je short loc_5e6a4e
    mov ecx, dword ptr [esi + 0394h]
    cmp ecx, edx
    je short loc_5e6a4e
    xor eax, eax
loc_5e6a30:
    cmp dword ptr [eax*4 + KillBuffers], ecx
    je short loc_5e6a41
    inc eax
    cmp eax, 010h
    jb short loc_5e6a30
    jmp short loc_5e6a4e
loc_5e6a41:
    mov dword ptr [esi + 0394h], edx
    mov dword ptr [eax*4 + KillBufferUse], edx
loc_5e6a4e:
    movss xmm0, dword ptr [ebp + 8]
    push ecx
    mov ecx, esi
    movss dword ptr [esp], xmm0
    call UpdatePrev
    call BloatBounds
    mov ecx, dword ptr [esi + 060h]
    movss xmm0, dword ptr [esi + 034h]
    comiss xmm0, dword ptr [ecx + 0414h]
    jbe short loc_5e6a7a
    mov byte ptr [esi + 070h], 1
loc_5e6a7a:
    mov ecx, dword ptr [__imp__g_VProfCurrentProfile]
    call dword ptr [__imp_?ExitScope@CVProfile@@QAEXXZ]
    pop esi
    mov esp, ebp
    pop ebp
    ret 4
_IfmParticleSimulate ENDP
END

; C_OP_NoiseEmitter::Emit, stock RVA 0x5f95a0.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN security_cookie:DWORD
EXTERN FloatHalf:DWORD
EXTERN FloatOne:DWORD
EXTERN __imp__Plat_MSTime:DWORD
EXTERN FloatUintBias:DWORD
EXTERN FloatIntMax:DWORD
EXTERN HighestControlPoint:NEAR
EXTERN NoiseSIMD:NEAR
EXTERN Floor:NEAR
EXTERN Ftol:NEAR
EXTERN CheckCookie:NEAR
.code
PUBLIC _IfmNoiseEmit
_IfmNoiseEmit PROC
L5F95A0:
    push ebx
L5F95A1:
    mov ebx, esp
L5F95A3:
    sub esp, 8
L5F95A6:
    and esp, 0fffffff0h
L5F95A9:
    add esp, 4
L5F95AC:
    push ebp
L5F95AD:
    mov ebp, dword ptr [ebx + 4]
L5F95B0:
    mov dword ptr [esp + 4], ebp
L5F95B4:
    mov ebp, esp
L5F95B6:
    sub esp, 098h
L5F95BC:
    mov eax, dword ptr [security_cookie]
L5F95C1:
    xor eax, ebp
L5F95C3:
    mov dword ptr [ebp - 4], eax
L5F95C6:
    mov eax, dword ptr [ebx + 010h]
L5F95C9:
    push esi
L5F95CA:
    mov esi, dword ptr [ebx + 8]
L5F95CD:
    push edi
L5F95CE:
    mov edi, ecx
L5F95D0:
    mov ecx, esi
L5F95D2:
    mov dword ptr [ebp - 04ch], eax
L5F95D5:
    call HighestControlPoint
; Scale by the highest used control point and construct noise coordinates.
L5F95DA:
    cmp byte ptr [edi + 07ch], 0
L5F95DE:
    movss xmm0, dword ptr [edi + 078h]
L5F95E3:
    xorps xmm1, xmm1
L5F95E6:
    cvtsi2ss xmm1, eax
L5F95EA:
    mulss xmm0, xmm1
L5F95EE:
    movss dword ptr [ebp - 054h], xmm0
L5F95F3:
    movss xmm0, dword ptr [FloatHalf]
L5F95FB:
    mov dword ptr [ebp - 048h], 0ffffffffh
L5F9602:
    movss dword ptr [ebp - 05ch], xmm0
L5F9607:
    je short L5F961D
L5F9609:
    movss xmm0, dword ptr [FloatOne]
L5F9611:
    mov dword ptr [ebp - 048h], 07fffffffh
L5F9618:
    movss dword ptr [ebp - 05ch], xmm0
L5F961D:
    movss xmm0, dword ptr [edi + 084h]
L5F9625:
    movss xmm1, dword ptr [edi + 08ch]
L5F962D:
    movss dword ptr [ebp - 060h], xmm0
L5F9632:
    movss xmm0, dword ptr [edi + 088h]
L5F963A:
    movss dword ptr [ebp - 064h], xmm0
L5F963F:
    movss xmm0, dword ptr [esi + 034h]
L5F9644:
    addss xmm0, dword ptr [edi + 080h]
L5F964C:
    movaps xmm2, xmm0
L5F964F:
    movaps xmm3, xmm0
L5F9652:
    mulss xmm2, xmm1
L5F9656:
    mulss xmm3, xmm1
L5F965A:
    mulss xmm0, xmm1
L5F965E:
    movss dword ptr [ebp - 07ch], xmm2
L5F9663:
    movss dword ptr [ebp - 078h], xmm3
L5F9668:
    movss dword ptr [ebp - 074h], xmm0
L5F966D:
    call dword ptr [__imp__Plat_MSTime]
L5F9673:
    mov dword ptr [ebp - 044h], eax
L5F9676:
    fild dword ptr [ebp - 044h]
L5F9679:
    test eax, eax
L5F967B:
    jns short L5F9683
L5F967D:
    fadd dword ptr [FloatUintBias]
L5F9683:
    fmul dword ptr [edi + 0a0h]
L5F9689:
    fstp dword ptr [ebp - 08ch]
L5F968F:
    call dword ptr [__imp__Plat_MSTime]
L5F9695:
    mov dword ptr [ebp - 044h], eax
L5F9698:
    fild dword ptr [ebp - 044h]
L5F969B:
    test eax, eax
L5F969D:
    jns short L5F96A5
L5F969F:
    fadd dword ptr [FloatUintBias]
L5F96A5:
    fmul dword ptr [edi + 0a0h]
L5F96AB:
    fstp dword ptr [ebp - 088h]
L5F96B1:
    call dword ptr [__imp__Plat_MSTime]
L5F96B7:
    mov dword ptr [ebp - 044h], eax
L5F96BA:
    fild dword ptr [ebp - 044h]
L5F96BD:
    test eax, eax
L5F96BF:
    jns short L5F96C7
L5F96C1:
    fadd dword ptr [FloatUintBias]
L5F96C7:
    movss xmm0, dword ptr [ebp - 08ch]
L5F96CF:
    fmul dword ptr [edi + 0a0h]
L5F96D5:
    addss xmm0, dword ptr [ebp - 07ch]
L5F96DA:
    movss xmm1, dword ptr [ebp - 088h]
L5F96E2:
    addss xmm1, dword ptr [ebp - 078h]
L5F96E7:
    fstp dword ptr [ebp - 084h]
L5F96ED:
    movss xmm2, dword ptr [ebp - 084h]
L5F96F5:
    addss xmm2, dword ptr [ebp - 074h]
L5F96FA:
    xorps xmm3, xmm3
L5F96FD:
    movss xmm3, xmm0
L5F9701:
    movaps xmm0, xmm3
L5F9704:
    shufps xmm0, xmm0, 0
L5F9708:
    movaps xmmword ptr [ebp - 040h], xmm0
L5F970C:
    xorps xmm0, xmm0
L5F970F:
    movss xmm0, xmm1
L5F9713:
    shufps xmm0, xmm0, 0
L5F9717:
    movaps xmmword ptr [ebp - 030h], xmm0
L5F971B:
    xorps xmm0, xmm0
L5F971E:
    lea ecx, [ebp - 040h]
L5F9721:
    movss xmm0, xmm2
L5F9725:
    shufps xmm0, xmm0, 0
L5F9729:
    push ecx
L5F972A:
    movaps xmmword ptr [ebp - 020h], xmm0
; Evaluate SIMD noise and apply absolute/inversion settings.
L5F972E:
    call NoiseSIMD
L5F9733:
    mov edx, dword ptr [ebp - 048h]
L5F9736:
    movss xmm3, dword ptr [ebp - 060h]
L5F973B:
    movss xmm4, dword ptr [ebp - 05ch]
L5F9740:
    movss xmm5, dword ptr [FloatOne]
L5F9748:
    movss xmm2, dword ptr [ebp - 064h]
L5F974D:
    movaps xmmword ptr [ebp - 080h], xmm0
L5F9751:
    movss xmm0, dword ptr [ebp - 080h]
L5F9756:
    movss dword ptr [ebp - 044h], xmm0
L5F975B:
    and dword ptr [ebp - 044h], edx
L5F975E:
    subss xmm2, xmm3
L5F9762:
    movaps xmm0, xmm5
L5F9765:
    subss xmm0, xmm4
L5F9769:
    add esp, 4
L5F976C:
    cmp byte ptr [edi + 07dh], 0
L5F9770:
    movaps xmm1, xmm2
L5F9773:
    mulss xmm0, xmm2
L5F9777:
    mulss xmm1, xmm4
L5F977B:
    addss xmm0, xmm3
L5F977F:
    je short L5F9788
L5F9781:
    subss xmm5, dword ptr [ebp - 044h]
L5F9786:
    jmp short L5F978D
L5F9788:
    movss xmm5, dword ptr [ebp - 044h]
L5F978D:
    mulss xmm1, xmm5
L5F9791:
    xorps xmm5, xmm5
L5F9794:
    addss xmm1, xmm0
L5F9798:
    movss xmm0, dword ptr [FloatIntMax]
L5F97A0:
    comiss xmm1, xmm0
L5F97A3:
    jbe short L5F97AA
L5F97A5:
    movaps xmm1, xmm0
L5F97A8:
    jmp short L5F97B2
L5F97AA:
    comiss xmm5, xmm1
L5F97AD:
    jbe short L5F97B2
L5F97AF:
    movaps xmm1, xmm5
L5F97B2:
    movss xmm0, dword ptr [ebp - 054h]
L5F97B7:
    mulss xmm1, dword ptr [ebx + 0ch]
L5F97BC:
    ucomiss xmm0, xmm5
L5F97BF:
    lahf
L5F97C0:
    test ah, 044h
L5F97C3:
    jnp short L5F97C9
L5F97C5:
    mulss xmm1, xmm0
L5F97C9:
    ucomiss xmm1, xmm5
L5F97CC:
    lahf
L5F97CD:
    test ah, 044h
L5F97D0:
    jp short L5F97D9
L5F97D2:
    xor eax, eax
L5F97D4:
    jmp near ptr L5F9A73
; Check emission window and accumulate fractional particle count.
L5F97D9:
    mov ecx, dword ptr [ebp - 04ch]
L5F97DC:
    cmp byte ptr [ecx + 018h], 0
L5F97E0:
    je short L5F97D2
L5F97E2:
    movss xmm3, dword ptr [edi + 06ch]
L5F97E7:
    ucomiss xmm3, xmm5
L5F97EA:
    lahf
L5F97EB:
    test ah, 044h
L5F97EE:
    jnp short L5F980D
L5F97F0:
    movss xmm2, dword ptr [edi + 070h]
L5F97F5:
    movss xmm0, dword ptr [esi + 034h]
L5F97FA:
    addss xmm2, dword ptr [ecx + 014h]
L5F97FF:
    subss xmm0, dword ptr [esi + 048h]
L5F9804:
    addss xmm2, xmm3
L5F9808:
    comiss xmm0, xmm2
L5F980B:
    ja short L5F97D2
L5F980D:
    movss xmm4, dword ptr [edi + 070h]
L5F9812:
    addss xmm4, dword ptr [ecx + 014h]
L5F9817:
    movss xmm2, dword ptr [esi + 034h]
L5F981C:
    comiss xmm4, xmm2
L5F981F:
    ja short L5F97D2
L5F9821:
    ucomiss xmm3, xmm5
L5F9824:
    lahf
L5F9825:
    movaps xmm0, xmm2
L5F9828:
    subss xmm0, dword ptr [esi + 048h]
L5F982D:
    movss dword ptr [ebp - 05ch], xmm0
L5F9832:
    movss dword ptr [ebp - 048h], xmm2
L5F9837:
    test ah, 044h
L5F983A:
    jnp short L5F985A
L5F983C:
    comiss xmm4, xmm0
L5F983F:
    jbe short L5F9849
L5F9841:
    movaps xmm0, xmm4
L5F9844:
    movss dword ptr [ebp - 05ch], xmm0
L5F9849:
    addss xmm3, xmm4
L5F984D:
    comiss xmm2, xmm3
L5F9850:
    jbe short L5F985A
L5F9852:
    movaps xmm2, xmm3
L5F9855:
    movss dword ptr [ebp - 048h], xmm2
L5F985A:
    mov eax, dword ptr [ecx + 0ch]
L5F985D:
    mov edi, dword ptr [ecx + 8]
L5F9860:
    subss xmm2, xmm0
L5F9864:
    movss dword ptr [ebp - 060h], xmm2
L5F9869:
    mulss xmm2, xmm1
L5F986D:
    cvtps2pd xmm0, xmm2
L5F9870:
    addsd xmm0, qword ptr [ecx]
L5F9874:
    movsd qword ptr [ebp - 058h], xmm0
L5F9879:
    fld qword ptr [ebp - 058h]
L5F987C:
    sub esp, 8
L5F987F:
    fstp qword ptr [esp]
L5F9882:
    movsd qword ptr [ecx], xmm0
L5F9886:
    mov dword ptr [ebp - 064h], eax
L5F9889:
    call Floor
L5F988E:
    mov eax, dword ptr [ebp - 064h]
L5F9891:
    mov ecx, eax
L5F9893:
    and eax, 07fffffffh
L5F9898:
    mov dword ptr [ebp - 054h], eax
L5F989B:
    mov dword ptr [ebp - 058h], edi
L5F989E:
    fild qword ptr [ebp - 058h]
L5F98A1:
    and ecx, 080000000h
L5F98A7:
    mov dword ptr [ebp - 054h], ecx
L5F98AA:
    mov dword ptr [ebp - 058h], 0
L5F98B1:
    fild qword ptr [ebp - 058h]
L5F98B4:
    add esp, 8
L5F98B7:
    fchs
L5F98B9:
    faddp st(1), st(0)
L5F98BB:
    fsubp st(1), st(0)
L5F98BD:
    call Ftol
L5F98C2:
    mov ecx, eax
L5F98C4:
    cdq
L5F98C5:
    add eax, edi
L5F98C7:
    adc edx, dword ptr [ebp - 064h]
L5F98CA:
    mov edi, eax
L5F98CC:
    mov eax, dword ptr [ebp - 04ch]
L5F98CF:
    mov dword ptr [eax + 8], edi
L5F98D2:
    mov dword ptr [eax + 0ch], edx
L5F98D5:
    test ecx, ecx
L5F98D7:
    je near ptr L5F97D2
; Clamp against capacity and assign creation times.
L5F98DD:
    mov edi, dword ptr [esi + 044h]
L5F98E0:
    mov eax, dword ptr [esi + 068h]
L5F98E3:
    sub eax, edi
L5F98E5:
    mov edx, ecx
L5F98E7:
    mov dword ptr [ebp - 044h], edx
L5F98EA:
    cmp eax, ecx
L5F98EC:
    jge short L5F98F3
L5F98EE:
    mov dword ptr [ebp - 044h], eax
L5F98F1:
    mov edx, eax
L5F98F3:
    test edx, edx
L5F98F5:
    jle near ptr L5F97D2
L5F98FB:
    movd xmm0, dword ptr [ebp - 044h]
L5F9900:
    movss xmm2, dword ptr [ebp - 060h]
L5F9905:
    lea ecx, [edx + edi]
L5F9908:
    lea eax, [ecx + 3]
L5F990B:
    cdq
L5F990C:
    and edx, 3
L5F990F:
    add eax, edx
L5F9911:
    cvtdq2ps xmm0, xmm0
L5F9914:
    sar eax, 2
L5F9917:
    divss xmm2, xmm0
L5F991B:
    movaps xmm0, xmm2
L5F991E:
    addss xmm0, dword ptr [ebp - 05ch]
L5F9923:
    mov dword ptr [ebp - 04ch], ecx
L5F9926:
    mov dword ptr [esi + 044h], ecx
L5F9929:
    mov dword ptr [esi + 030h], eax
L5F992C:
    cmp edi, ecx
L5F992E:
    jge near ptr L5F9A6E
L5F9934:
    movss xmm1, dword ptr [ebp - 048h]
L5F9939:
    mov edx, ecx
L5F993B:
    sub edx, edi
L5F993D:
    cmp edx, 4
L5F9940:
    jl near ptr L5F9A33
L5F9946:
    lea ecx, [edi + 1]
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; alignment lea
L5F9950:
    mov eax, edi
L5F9952:
    cdq
L5F9953:
    and edx, 3
L5F9956:
    add eax, edx
L5F9958:
    sar eax, 2
L5F995B:
    imul eax, dword ptr [esi + 0178h]
L5F9962:
    mov edx, edi
L5F9964:
    and edx, 3
L5F9967:
    add eax, edx
L5F9969:
    comiss xmm1, xmm0
L5F996C:
    mov edx, dword ptr [esi + 0118h]
L5F9972:
    lea eax, [edx + eax*4]
L5F9975:
    ja short L5F997A
L5F9977:
    movaps xmm0, xmm1
L5F997A:
    movss dword ptr [eax], xmm0
L5F997E:
    mov eax, ecx
L5F9980:
    cdq
L5F9981:
    and edx, 3
L5F9984:
    add eax, edx
L5F9986:
    sar eax, 2
L5F9989:
    imul eax, dword ptr [esi + 0178h]
L5F9990:
    mov edx, ecx
L5F9992:
    and edx, 3
L5F9995:
    add eax, edx
L5F9997:
    mov edx, dword ptr [esi + 0118h]
L5F999D:
    addss xmm0, xmm2
L5F99A1:
    comiss xmm1, xmm0
L5F99A4:
    lea eax, [edx + eax*4]
L5F99A7:
    ja short L5F99AC
L5F99A9:
    movaps xmm0, xmm1
L5F99AC:
    movss dword ptr [eax], xmm0
L5F99B0:
    lea eax, [ecx + 1]
L5F99B3:
    cdq
L5F99B4:
    and edx, 3
L5F99B7:
    add eax, edx
L5F99B9:
    sar eax, 2
L5F99BC:
    imul eax, dword ptr [esi + 0178h]
L5F99C3:
    lea edx, [ecx + 1]
L5F99C6:
    and edx, 3
L5F99C9:
    add eax, edx
L5F99CB:
    mov edx, dword ptr [esi + 0118h]
L5F99D1:
    addss xmm0, xmm2
L5F99D5:
    comiss xmm1, xmm0
L5F99D8:
    lea eax, [edx + eax*4]
L5F99DB:
    ja short L5F99E0
L5F99DD:
    movaps xmm0, xmm1
L5F99E0:
    movss dword ptr [eax], xmm0
L5F99E4:
    lea eax, [ecx + 2]
L5F99E7:
    cdq
L5F99E8:
    and edx, 3
L5F99EB:
    add eax, edx
L5F99ED:
    sar eax, 2
L5F99F0:
    imul eax, dword ptr [esi + 0178h]
L5F99F7:
    lea edx, [ecx - 2]
L5F99FA:
    and edx, 3
L5F99FD:
    add eax, edx
L5F99FF:
    mov edx, dword ptr [esi + 0118h]
L5F9A05:
    addss xmm0, xmm2
L5F9A09:
    comiss xmm1, xmm0
L5F9A0C:
    lea eax, [edx + eax*4]
L5F9A0F:
    ja short L5F9A14
L5F9A11:
    movaps xmm0, xmm1
L5F9A14:
    movss dword ptr [eax], xmm0
L5F9A18:
    mov eax, dword ptr [ebp - 04ch]
L5F9A1B:
    add edi, 4
L5F9A1E:
    add eax, -3
L5F9A21:
    add ecx, 4
L5F9A24:
    addss xmm0, xmm2
L5F9A28:
    cmp edi, eax
L5F9A2A:
    jl near ptr L5F9950
L5F9A30:
    mov ecx, dword ptr [ebp - 04ch]
L5F9A33:
    cmp edi, ecx
L5F9A35:
    jge short L5F9A6E
L5F9A37:
    mov eax, edi
L5F9A39:
    cdq
L5F9A3A:
    and edx, 3
L5F9A3D:
    add eax, edx
L5F9A3F:
    sar eax, 2
L5F9A42:
    imul eax, dword ptr [esi + 0178h]
L5F9A49:
    mov edx, edi
L5F9A4B:
    and edx, 3
L5F9A4E:
    add eax, edx
L5F9A50:
    comiss xmm1, xmm0
L5F9A53:
    mov edx, dword ptr [esi + 0118h]
L5F9A59:
    lea eax, [edx + eax*4]
L5F9A5C:
    ja short L5F9A61
L5F9A5E:
    movaps xmm0, xmm1
L5F9A61:
    inc edi
L5F9A62:
    movss dword ptr [eax], xmm0
L5F9A66:
    addss xmm0, xmm2
L5F9A6A:
    cmp edi, ecx
L5F9A6C:
    jl short L5F9A37
L5F9A6E:
    mov eax, 0100h
; Restore aligned stack and validate the cookie.
L5F9A73:
    mov ecx, dword ptr [ebp - 4]
L5F9A76:
    pop edi
L5F9A77:
    xor ecx, ebp
L5F9A79:
    pop esi
L5F9A7A:
    call CheckCookie
L5F9A7F:
    mov esp, ebp
L5F9A81:
    pop ebp
L5F9A82:
    mov esp, ebx
L5F9A84:
    pop ebx
L5F9A85:
    ret 0ch
_IfmNoiseEmit ENDP
END



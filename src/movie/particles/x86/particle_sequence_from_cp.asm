; C_INIT_SequenceFromCP scalar initializer, RVA 0x60cf40.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fmod_runtime:NEAR
EXTERN log10f_runtime:NEAR
EXTERN float_one:DWORD
EXTERN float_negative_one:DWORD
EXTERN float_half:DWORD
EXTERN float_tenth:DWORD
EXTERN float_ten:DWORD
EXTERN double_ten:DWORD
EXTERN float_sign_mask:DWORD
EXTERN float_integer_bias:DWORD
EXTERN float_zero:DWORD
EXTERN vector_origin:DWORD
EXTERN vector_origin_y:DWORD
EXTERN vector_origin_z:DWORD
.code
PUBLIC sequence_from_cp
sequence_from_cp PROC
L60cf40:
    push ebp
L60cf41:
    mov ebp, esp
L60cf43:
    sub esp, 028h
L60cf46:
    mov edx, dword ptr [ebp + 8]
L60cf49:
    push ebx
L60cf4a:
    mov ebx, ecx
L60cf4c:
    mov ecx, dword ptr [edx + 07ch]
L60cf4f:
    mov eax, dword ptr [ebx + 074h]
L60cf52:
    dec ecx
L60cf53:
    push esi
L60cf54:
    push edi
L60cf55:
    mov dword ptr [ebp - 8], ebx
L60cf58:
    cmp eax, ecx
L60cf5a:
    jl short L60cf5e
L60cf5c:
    mov eax, ecx
L60cf5e:
    lea eax, [eax + eax*4]
L60cf61:
    shl eax, 5
L60cf64:
    add eax, dword ptr [edx + 080h]
L60cf6a:
    mov esi, 2
L60cf6f:
    movq xmm0, qword ptr [eax]
L60cf73:
    mov eax, dword ptr [eax + 8]
L60cf76:
    movq qword ptr [ebp - 028h], xmm0
L60cf7b:
    movss xmm0, dword ptr [ebp - 028h]
L60cf80:
    mulss xmm0, dword ptr [float_ten]
L60cf88:
    mov dword ptr [ebp - 020h], eax
L60cf8b:
    call log10f_runtime
L60cf90:
    cvttss2si eax, xmm0
L60cf94:
    movss xmm0, dword ptr [ebp - 024h]
L60cf99:
    mulss xmm0, dword ptr [float_ten]
L60cfa1:
    xor ecx, ecx
L60cfa3:
    test eax, eax
L60cfa5:
    sets cl
L60cfa8:
    lea edi, [ecx - 1]
L60cfab:
    and edi, eax
L60cfad:
    call log10f_runtime
L60cfb2:
    cvttss2si eax, xmm0
L60cfb6:
    movss xmm0, dword ptr [ebp - 020h]
L60cfbb:
    mulss xmm0, dword ptr [float_ten]
L60cfc3:
    xor edx, edx
L60cfc5:
    test eax, eax
L60cfc7:
    sets dl
L60cfca:
    dec edx
L60cfcb:
    and eax, edx
L60cfcd:
    add edi, eax
L60cfcf:
    call log10f_runtime
L60cfd4:
    xor ecx, ecx
L60cfd6:
    cvttss2si eax, xmm0
L60cfda:
    test eax, eax
L60cfdc:
    sets cl
L60cfdf:
    dec ecx
L60cfe0:
    and eax, ecx
L60cfe2:
    add edi, eax
L60cfe4:
    mov eax, dword ptr [ebp + 010h]
L60cfe7:
    cmp edi, eax
L60cfe9:
    jl short L60cfed
L60cfeb:
    mov edi, eax
L60cfed:
    movss xmm1, dword ptr [ebx + 07ch]
L60cff2:
    movss xmm2, dword ptr [ebx + 080h]
L60cffa:
    dec edi
L60cffb:
    xorps xmm3, xmm3
L60cffe:
    cvtsi2ss xmm3, edi
L60d002:
    movaps xmm0, xmm3
L60d005:
    mulss xmm0, dword ptr [ebx + 078h]
L60d00a:
    mulss xmm1, xmm3
L60d00e:
    mulss xmm2, xmm3
L60d012:
    movss xmm3, dword ptr [float_half]
L60d01a:
    mulss xmm0, xmm3
L60d01e:
    mulss xmm1, xmm3
L60d022:
    mulss xmm2, xmm3
L60d026:
    movss dword ptr [ebp - 01ch], xmm0
L60d02b:
    movss dword ptr [ebp - 018h], xmm1
L60d030:
    movss dword ptr [ebp - 014h], xmm2
L60d035:
    test eax, eax
L60d037:
    je near ptr L60d0ce
L60d03d:
    movss xmm4, dword ptr [float_one]
L60d045:
    dec eax
L60d046:
    mov dword ptr [ebp + 010h], eax
L60d049:
    test esi, esi
L60d04b:
    js short L60d090
L60d04d:
    lea edx, [esi + 1]
L60d050:
    cmp edx, 4
L60d053:
    jl short L60d082
L60d055:
    lea eax, [ebp + esi*4 - 030h]
L60d059:
    db 08dh, 0a4h, 024h, 0, 0, 0, 0 ; seven-byte alignment nop
L60d060:
    comiss xmm4, dword ptr [eax + 8]
L60d064:
    jbe short L60d0e2
L60d066:
    comiss xmm4, dword ptr [eax + 4]
L60d06a:
    jbe short L60d0d7
L60d06c:
    comiss xmm4, dword ptr [eax]
L60d06f:
    jbe short L60d0da
L60d071:
    comiss xmm4, dword ptr [eax - 4]
L60d075:
    jbe short L60d0df
L60d077:
    sub esi, 4
L60d07a:
    sub eax, 010h
L60d07d:
    cmp esi, 3
L60d080:
    jge short L60d060
L60d082:
    test esi, esi
L60d084:
    js short L60d090
L60d086:
    comiss xmm4, dword ptr [ebp + esi*4 - 028h]
L60d08b:
    jbe short L60d0e2
L60d08d:
    dec esi
L60d08e:
    jns short L60d086
L60d090:
    mov ecx, dword ptr [ebp + 0ch]
L60d093:
    movss xmm0, dword ptr [float_negative_one]
L60d09b:
    mov eax, ecx
L60d09d:
    cdq
L60d09e:
    and edx, 3
L60d0a1:
    add edx, eax
L60d0a3:
    mov eax, dword ptr [ebp + 8]
L60d0a6:
    sar edx, 2
L60d0a9:
    imul edx, dword ptr [eax + 015ch]
L60d0b0:
    mov eax, dword ptr [eax + 0fch]
L60d0b6:
    and ecx, 3
L60d0b9:
    add edx, ecx
L60d0bb:
    movss dword ptr [eax + edx*4], xmm0
L60d0c0:
    mov eax, dword ptr [ebp + 010h]
L60d0c3:
    inc dword ptr [ebp + 0ch]
L60d0c6:
    test eax, eax
L60d0c8:
    jne near ptr L60d045
L60d0ce:
    pop edi
L60d0cf:
    pop esi
L60d0d0:
    pop ebx
L60d0d1:
    mov esp, ebp
L60d0d3:
    pop ebp
L60d0d4:
    ret 014h
L60d0d7:
    dec esi
L60d0d8:
    jmp short L60d0e2
L60d0da:
    sub esi, 2
L60d0dd:
    jmp short L60d0e2
L60d0df:
    sub esi, 3
L60d0e2:
    test esi, esi
L60d0e4:
    js short L60d090
L60d0e6:
    movss xmm0, dword ptr [ebp + esi*4 - 028h]
L60d0ec:
    comiss xmm0, dword ptr [float_zero]
L60d0f3:
    movss dword ptr [ebp - 4], xmm0
L60d0f8:
    jbe short L60d090
L60d0fa:
    mov ebx, dword ptr [ebp + 0ch]
L60d0fd:
    fld dword ptr [ebp - 4]
L60d100:
    fld qword ptr [double_ten]
L60d106:
    mov eax, ebx
L60d108:
    cdq
L60d109:
    and edx, 3
L60d10c:
    lea edi, [edx + eax*1]
L60d10f:
    sar edi, 2
L60d112:
    and ebx, 3
L60d115:
    call fmod_runtime
L60d11a:
    mov ecx, dword ptr [ebp + 8]
L60d11d:
    mov edx, dword ptr [ecx + 017ch]
L60d123:
    movss xmm2, dword ptr [ebp - 4]
L60d128:
    imul edx, edi
L60d12b:
    mulss xmm2, dword ptr [float_tenth]
L60d133:
    movss xmm0, dword ptr [float_sign_mask]
L60d13b:
    movss xmm1, dword ptr [float_integer_bias]
L60d143:
    movss xmm4, dword ptr [float_one]
L60d14b:
    andps xmm0, xmm2
L60d14e:
    movaps xmm3, xmm0
L60d151:
    lea eax, [esi + esi*4]
L60d154:
    add eax, eax
L60d156:
    mov dword ptr [ebp - 0ch], eax
L60d159:
    fiadd dword ptr [ebp - 0ch]
L60d15c:
    mov eax, dword ptr [ecx + 011ch]
L60d162:
    movaps xmm0, xmm2
L60d165:
    xorps xmm0, xmm3
L60d168:
    cmpltss xmm0, xmm1
L60d16d:
    andps xmm1, xmm0
L60d170:
    orps xmm1, xmm3
L60d173:
    movaps xmm0, xmm2
L60d176:
    addss xmm0, xmm1
L60d17a:
    subss xmm0, xmm1
L60d17e:
    movaps xmm1, xmm0
L60d181:
    add edx, ebx
L60d183:
    subss xmm1, xmm2
L60d187:
    fstp dword ptr [eax + edx*4]
L60d18a:
    mov edx, dword ptr [ebp - 8]
L60d18d:
    cmpnless xmm1, xmm3
L60d192:
    andps xmm1, xmm4
L60d195:
    subss xmm0, xmm1
L60d199:
    movss dword ptr [ebp + esi*4 - 028h], xmm0
L60d19f:
    movss xmm0, dword ptr [vector_origin]
L60d1a7:
    ucomiss xmm0, dword ptr [edx + 078h]
L60d1ab:
    lahf
L60d1ac:
    test ah, 044h
L60d1af:
    jp short L60d1dc
L60d1b1:
    movss xmm0, dword ptr [vector_origin_y]
L60d1b9:
    ucomiss xmm0, dword ptr [edx + 07ch]
L60d1bd:
    lahf
L60d1be:
    test ah, 044h
L60d1c1:
    jp short L60d1dc
L60d1c3:
    movss xmm0, dword ptr [vector_origin_z]
L60d1cb:
    ucomiss xmm0, dword ptr [edx + 080h]
L60d1d2:
    lahf
L60d1d3:
    test ah, 044h
L60d1d6:
    jnp near ptr L60d0c0
L60d1dc:
    mov edx, dword ptr [ecx + 0158h]
L60d1e2:
    mov eax, dword ptr [ecx + 0f8h]
L60d1e8:
    imul edx, edi
L60d1eb:
    add edx, ebx
L60d1ed:
    lea edx, [eax + edx*4]
L60d1f0:
    mov eax, dword ptr [ecx + 0160h]
L60d1f6:
    imul eax, edi
L60d1f9:
    mov dword ptr [ebp - 0ch], edx
L60d1fc:
    mov edx, dword ptr [ecx + 0100h]
L60d202:
    add eax, ebx
L60d204:
    lea eax, [edx + eax*4]
L60d207:
    mov edx, dword ptr [ebp - 8]
L60d20a:
    cmp byte ptr [edx + 071h], 0
L60d20e:
    movaps xmm3, xmm4
L60d211:
    mov dword ptr [ebp - 010h], eax
L60d214:
    je short L60d22c
L60d216:
    mov eax, dword ptr [ecx + 0164h]
L60d21c:
    mov ecx, dword ptr [ecx + 0104h]
L60d222:
    imul eax, edi
L60d225:
    add eax, ebx
L60d227:
    movss xmm3, dword ptr [ecx + eax*4]
L60d22c:
    mov eax, dword ptr [ebp - 0ch]
L60d22f:
    mov ecx, dword ptr [ebp - 010h]
L60d232:
    movss xmm6, dword ptr [ebp - 01ch]
L60d237:
    movss xmm1, dword ptr [ebp - 018h]
L60d23c:
    movss xmm2, dword ptr [ebp - 014h]
L60d241:
    mulss xmm1, xmm3
L60d245:
    mulss xmm2, xmm3
L60d249:
    movaps xmm0, xmm6
L60d24c:
    mulss xmm0, xmm3
L60d250:
    movaps xmm3, xmm0
L60d253:
    addss xmm0, dword ptr [ecx]
L60d257:
    addss xmm3, dword ptr [eax]
L60d25b:
    movaps xmm4, xmm1
L60d25e:
    addss xmm4, dword ptr [eax + 010h]
L60d263:
    addss xmm1, dword ptr [ecx + 010h]
L60d268:
    movaps xmm5, xmm2
L60d26b:
    addss xmm5, dword ptr [eax + 020h]
L60d270:
    addss xmm2, dword ptr [ecx + 020h]
L60d275:
    movss dword ptr [eax + 010h], xmm4
L60d27a:
    movss xmm4, dword ptr [float_one]
L60d282:
    movss dword ptr [eax], xmm3
L60d286:
    movss dword ptr [eax + 020h], xmm5
L60d28b:
    movss dword ptr [ecx], xmm0
L60d28f:
    movss xmm0, dword ptr [ebp - 018h]
L60d294:
    movss dword ptr [ecx + 010h], xmm1
L60d299:
    movss dword ptr [ecx + 020h], xmm2
L60d29e:
    subss xmm0, dword ptr [edx + 07ch]
L60d2a3:
    subss xmm6, dword ptr [edx + 078h]
L60d2a8:
    movss dword ptr [ebp - 018h], xmm0
L60d2ad:
    movss xmm0, dword ptr [ebp - 014h]
L60d2b2:
    subss xmm0, dword ptr [edx + 080h]
L60d2ba:
    movss dword ptr [ebp - 01ch], xmm6
L60d2bf:
    movss dword ptr [ebp - 014h], xmm0
L60d2c4:
    jmp near ptr L60d0c0
sequence_from_cp ENDP
END



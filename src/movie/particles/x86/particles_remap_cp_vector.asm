; C_INIT_RemapCPtoVector initializer, RVA 0x629290.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN vector_rotate:NEAR
EXTERN get_control_point_at_time:NEAR
EXTERN get_control_point_transform_at_time:NEAR
EXTERN security_check_cookie:NEAR
EXTERN security_cookie:DWORD
EXTERN vec3_origin_z:DWORD
EXTERN vec3_origin_xy:DWORD
EXTERN float_minus_one:DWORD
EXTERN float_one:DWORD
.code
PUBLIC particle_remap_cp_vector
particle_remap_cp_vector PROC
    push ebp
    mov ebp, esp
    sub esp, 078h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 0ch]
    push esi
    push edi
    mov edi, dword ptr [ebp + 8]
    movss xmm0, dword ptr [edi + 034h]
    mov esi, ecx
    mov edx, dword ptr [esi + 070h]
    lea ecx, [ebp - 068h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    push edx
    mov ecx, edi
    mov dword ptr [ebp - 050h], eax
    call get_control_point_at_time
    mov eax, dword ptr [esi + 098h]
    movq xmm0, qword ptr [esi + 090h]
    mov ecx, dword ptr [esi + 0a4h]
    mov dword ptr [ebp - 054h], eax
    mov eax, dword ptr [esi + 0b4h]
    movq qword ptr [ebp - 05ch], xmm0
    movq xmm0, qword ptr [esi + 09ch]
    movq qword ptr [ebp - 04ch], xmm0
    mov dword ptr [ebp - 044h], ecx
    cmp eax, -1
    je near ptr L0101
    movss xmm0, dword ptr [edi + 034h]
    lea edx, [ebp - 034h]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    push eax
    mov ecx, edi
    call get_control_point_transform_at_time
    mov eax, dword ptr [vec3_origin_z]
    movq xmm0, qword ptr [vec3_origin_xy]
    lea ecx, [ebp - 040h]
    push ecx
    lea edx, [ebp - 034h]
    mov dword ptr [ebp - 038h], eax
    push edx
    lea eax, [ebp - 05ch]
    push eax
    movq qword ptr [ebp - 040h], xmm0
    call vector_rotate
    movss xmm0, dword ptr [ebp - 040h]
    lea ecx, [ebp - 040h]
    push ecx
    movss dword ptr [ebp - 05ch], xmm0
    movss xmm0, dword ptr [ebp - 03ch]
    lea edx, [ebp - 034h]
    push edx
    lea eax, [ebp - 04ch]
    movss dword ptr [ebp - 058h], xmm0
    movss xmm0, dword ptr [ebp - 038h]
    push eax
    movss dword ptr [ebp - 054h], xmm0
    call vector_rotate
    movss xmm6, dword ptr [ebp - 040h]
    movss xmm7, dword ptr [ebp - 03ch]
    movss xmm3, dword ptr [ebp - 038h]
    add esp, 018h
    movss dword ptr [ebp - 04ch], xmm6
    movss dword ptr [ebp - 048h], xmm7
    movss dword ptr [ebp - 044h], xmm3
    jmp short L0110
L0101:
    movss xmm3, dword ptr [ebp - 044h]
    movss xmm7, dword ptr [ebp - 048h]
    movss xmm6, dword ptr [ebp - 04ch]
L0110:
    cmp dword ptr [ebp + 010h], 0
    je near ptr L04BA
    push ebx
    jmp short L0120
    db 08dh, 049h, 000h ; three-byte alignment NOP
L0120:
    mov eax, dword ptr [ebp - 050h]
    mov ecx, dword ptr [edi + 0178h]
    dec dword ptr [ebp + 010h]
    movss xmm0, dword ptr [esi + 0a8h]
    cdq
    and edx, 3
    lea ebx, [eax + edx]
    mov edx, dword ptr [ebp - 050h]
    mov eax, dword ptr [edi + 0118h]
    sar ebx, 2
    imul ecx, ebx
    and edx, 3
    add ecx, edx
    movss xmm1, dword ptr [eax + ecx*4]
    comiss xmm0, xmm1
    mov dword ptr [ebp - 06ch], edx
    ja short L0165
    comiss xmm1, dword ptr [esi + 0ach]
    jb short L018B
L0165:
    movss xmm1, dword ptr [float_minus_one]
    ucomiss xmm0, xmm1
    lahf
    test ah, 044h
    jnp short L018B
    movss xmm0, dword ptr [esi + 0ach]
    ucomiss xmm0, xmm1
    lahf
    test ah, 044h
    jp near ptr L04AC
L018B:
    mov ecx, dword ptr [esi + 074h]
    mov eax, dword ptr [edi + ecx*4 + 0158h]
    movss xmm2, dword ptr [esi + 078h]
    imul eax, ebx
    movss xmm1, dword ptr [esi + 084h]
    movss xmm0, dword ptr [ebp - 068h]
    movss xmm5, dword ptr [float_one]
    add eax, edx
    mov edx, dword ptr [edi + ecx*4 + 0f8h]
    ucomiss xmm2, xmm1
    lea edx, [edx + eax*4]
    lahf
    test ah, 044h
    jp short L01DA
    xorps xmm4, xmm4
    subss xmm0, xmm1
    comiss xmm0, xmm4
    jae short L020F
    movss xmm6, dword ptr [ebp - 05ch]
    jmp short L020F
L01DA:
    subss xmm1, xmm2
    subss xmm0, xmm2
    divss xmm0, xmm1
    xorps xmm1, xmm1
    comiss xmm1, xmm0
    jbe short L01F3
    movaps xmm0, xmm1
    jmp short L01FB
L01F3:
    comiss xmm0, xmm5
    jbe short L01FB
    movaps xmm0, xmm5
L01FB:
    movss xmm1, dword ptr [ebp - 05ch]
    xorps xmm4, xmm4
    subss xmm6, xmm1
    mulss xmm6, xmm0
    addss xmm6, xmm1
L020F:
    movss xmm2, dword ptr [esi + 07ch]
    movss xmm1, dword ptr [esi + 088h]
    movss xmm0, dword ptr [ebp - 064h]
    ucomiss xmm2, xmm1
    lahf
    test ah, 044h
    jp short L023A
    subss xmm0, xmm1
    comiss xmm0, xmm4
    jae short L0269
    movss xmm7, dword ptr [ebp - 058h]
    jmp short L0269
L023A:
    subss xmm0, xmm2
    subss xmm1, xmm2
    divss xmm0, xmm1
    comiss xmm4, xmm0
    jbe short L0250
    movaps xmm0, xmm4
    jmp short L0258
L0250:
    comiss xmm0, xmm5
    jbe short L0258
    movaps xmm0, xmm5
L0258:
    movss xmm1, dword ptr [ebp - 058h]
    subss xmm7, xmm1
    mulss xmm7, xmm0
    addss xmm7, xmm1
L0269:
    movss xmm2, dword ptr [esi + 080h]
    movss xmm1, dword ptr [esi + 08ch]
    movss xmm0, dword ptr [ebp - 060h]
    ucomiss xmm2, xmm1
    lahf
    test ah, 044h
    jp short L02A3
    subss xmm0, xmm1
    comiss xmm0, xmm4
    jb short L0297
    movss dword ptr [ebp - 038h], xmm3
    jmp short L02DC
L0297:
    movss xmm0, dword ptr [ebp - 054h]
    movss dword ptr [ebp - 038h], xmm0
    jmp short L02D7
L02A3:
    subss xmm0, xmm2
    subss xmm1, xmm2
    divss xmm0, xmm1
    comiss xmm4, xmm0
    jbe short L02B9
    movaps xmm0, xmm4
    jmp short L02C1
L02B9:
    comiss xmm0, xmm5
    jbe short L02C1
    movaps xmm0, xmm5
L02C1:
    movss xmm1, dword ptr [ebp - 054h]
    subss xmm3, xmm1
    mulss xmm3, xmm0
    addss xmm3, xmm1
    movss dword ptr [ebp - 038h], xmm3
L02D7:
    movss xmm3, dword ptr [ebp - 038h]
L02DC:
    cmp byte ptr [esi + 0b0h], 0
    je short L030D
    movss xmm0, dword ptr [edx]
    movss xmm1, dword ptr [edx + 010h]
    movss xmm2, dword ptr [edx + 020h]
    mulss xmm2, xmm3
    mulss xmm0, xmm6
    mulss xmm1, xmm7
    movaps xmm6, xmm0
    movaps xmm7, xmm1
    movss dword ptr [ebp - 038h], xmm2
    movaps xmm3, xmm2
L030D:
    mov eax, 1
    shl eax, cl
    test eax, 0c100c0h
    je short L0366
    comiss xmm5, xmm6
    jbe short L032A
    comiss xmm4, xmm6
    jbe short L032D
    movaps xmm6, xmm4
    jmp short L032D
L032A:
    movaps xmm6, xmm5
L032D:
    comiss xmm5, xmm7
    movss dword ptr [edx], xmm6
    jbe short L0340
    comiss xmm4, xmm7
    jbe short L0343
    movaps xmm7, xmm4
    jmp short L0343
L0340:
    movaps xmm7, xmm5
L0343:
    comiss xmm5, xmm3
    movss dword ptr [edx + 010h], xmm7
    jbe short L035E
    comiss xmm4, xmm3
    jbe near ptr L0498
    movaps xmm3, xmm4
    jmp near ptr L0498
L035E:
    movaps xmm3, xmm5
    jmp near ptr L0498
L0366:
    mov ecx, dword ptr [edi + 0160h]
    mov eax, dword ptr [edi + 0100h]
    imul ecx, ebx
    add ecx, dword ptr [ebp - 06ch]
    cmp byte ptr [esi + 0b2h], 0
    lea eax, [eax + ecx*4]
    je near ptr L0435
    cmp byte ptr [esi + 0b1h], 0
    movss xmm0, dword ptr [edi + 048h]
    movaps xmm1, xmm0
    je short L0416
    addss xmm7, dword ptr [edx + 010h]
    movss xmm2, dword ptr [edx + 020h]
    movss xmm4, dword ptr [eax + 010h]
    movss xmm5, dword ptr [eax + 020h]
    addss xmm2, dword ptr [ebp - 038h]
    addss xmm6, dword ptr [edx]
    movss xmm3, dword ptr [eax]
    movss dword ptr [ebp - 038h], xmm2
    addss xmm5, xmm2
    addss xmm4, xmm7
    movaps xmm2, xmm0
    movss dword ptr [ebp - 074h], xmm4
    movss xmm4, dword ptr [ebp - 038h]
    mulss xmm0, xmm4
    addss xmm0, xmm4
    movss dword ptr [edx + 020h], xmm0
    movss xmm0, dword ptr [ebp - 074h]
    mulss xmm1, xmm6
    mulss xmm2, xmm7
    addss xmm1, xmm6
    movss dword ptr [edx], xmm1
    addss xmm2, xmm7
    movss dword ptr [edx + 010h], xmm2
    addss xmm3, xmm6
    movss dword ptr [eax], xmm3
    movss dword ptr [eax + 010h], xmm0
    movss dword ptr [eax + 020h], xmm5
    jmp near ptr L049D
L0416:
    movaps xmm2, xmm0
    mulss xmm1, xmm6
    mulss xmm2, xmm7
    mulss xmm0, xmm3
    movss dword ptr [edx], xmm1
    movss dword ptr [edx + 010h], xmm2
    movss dword ptr [edx + 020h], xmm0
    jmp short L049D
L0435:
    cmp byte ptr [esi + 0b1h], 0
    je short L048F
    movss xmm0, dword ptr [edx]
    movss xmm1, dword ptr [edx + 010h]
    movss xmm2, dword ptr [edx + 020h]
    movss xmm3, dword ptr [eax]
    addss xmm2, dword ptr [ebp - 038h]
    movss xmm4, dword ptr [eax + 010h]
    movss xmm5, dword ptr [eax + 020h]
    addss xmm0, xmm6
    movaps xmm6, xmm0
    addss xmm1, xmm7
    addss xmm3, xmm6
    movaps xmm7, xmm1
    addss xmm4, xmm7
    addss xmm5, xmm2
    movss dword ptr [eax], xmm3
    movss dword ptr [ebp - 038h], xmm2
    movss dword ptr [eax + 010h], xmm4
    movss dword ptr [eax + 020h], xmm5
    movaps xmm3, xmm2
L048F:
    movss dword ptr [edx], xmm6
    movss dword ptr [edx + 010h], xmm7
L0498:
    movss dword ptr [edx + 020h], xmm3
L049D:
    movss xmm6, dword ptr [ebp - 04ch]
    movss xmm7, dword ptr [ebp - 048h]
    movss xmm3, dword ptr [ebp - 044h]
L04AC:
    inc dword ptr [ebp - 050h]
    cmp dword ptr [ebp + 010h], 0
    jne near ptr L0120
    pop ebx
L04BA:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop esi
    call security_check_cookie
    mov esp, ebp
    pop ebp
    ret 014h
particle_remap_cp_vector ENDP
END

; C_OP_ContinuousEmitter::SkipToTime, RVA 0x5fabf0.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN get_control_point_at_time:NEAR
EXTERN get_highest_control_point:NEAR
EXTERN check_operator_should_run:NEAR
EXTERN simulate_particles:NEAR
EXTERN double_point_one:DWORD
EXTERN double_one:DWORD
EXTERN float_point_one:DWORD
EXTERN float_four:DWORD
EXTERN double_sign_mask:DWORD
EXTERN double_integer_bias:DWORD
EXTERN float_zero:DWORD
EXTERN skip_simulation_flag:DWORD
.code
PUBLIC continuous_emitter_skip
continuous_emitter_skip PROC
L5fabf0:
    push ebp
L5fabf1:
    mov ebp, esp
L5fabf3:
    sub esp, 018h
L5fabf6:
    push esi
L5fabf7:
    mov esi, dword ptr [ebp + 0ch]
L5fabfa:
    push edi
L5fabfb:
    mov edi, ecx
L5fabfd:
    movss xmm0, dword ptr [edi + 06ch]
L5fac02:
    ucomiss xmm0, dword ptr [float_zero]
L5fac09:
    lahf
L5fac0a:
    test ah, 044h
L5fac0d:
    jp short L5fac19
L5fac0f:
    cmp byte ptr [esi + 071h], 0
L5fac13:
    je near ptr L5faf98
L5fac19:
    mov eax, dword ptr [ebp + 010h]
L5fac1c:
    movss xmm0, dword ptr [edi + 070h]
L5fac21:
    addss xmm0, dword ptr [eax + 014h]
L5fac26:
    comiss xmm0, dword ptr [ebp + 8]
L5fac2a:
    movss dword ptr [ebp - 0ch], xmm0
L5fac2f:
    jae near ptr L5faf98
L5fac35:
    cmp byte ptr [edi + 089h], 0
L5fac3c:
    jne near ptr L5faf98
L5fac42:
    mov ecx, esi
L5fac44:
    call get_highest_control_point
L5fac49:
    movss xmm1, dword ptr [edi + 07ch]
L5fac4e:
    push 0
L5fac50:
    xorps xmm0, xmm0
L5fac53:
    lea ecx, [ebp - 4]
L5fac56:
    cvtsi2ss xmm0, eax
L5fac5a:
    push ecx
L5fac5b:
    mulss xmm1, xmm0
L5fac5f:
    movss xmm0, dword ptr [edi + 074h]
L5fac64:
    push edi
L5fac65:
    mov ecx, esi
L5fac67:
    movss dword ptr [ebp - 8], xmm1
L5fac6c:
    movss dword ptr [ebp + 0ch], xmm0
L5fac71:
    call check_operator_should_run
L5fac76:
    test al, al
L5fac78:
    je short L5fac8b
L5fac7a:
    movss xmm1, dword ptr [ebp - 4]
L5fac7f:
    mulss xmm1, dword ptr [ebp + 0ch]
L5fac84:
    movss dword ptr [ebp + 0ch], xmm1
L5fac89:
    jmp short L5fac90
L5fac8b:
    movss xmm1, dword ptr [ebp + 0ch]
L5fac90:
    mov eax, dword ptr [edi + 080h]
L5fac96:
    test eax, eax
L5fac98:
    js short L5faccf
L5fac9a:
    movss xmm0, dword ptr [esi + 034h]
L5fac9f:
    lea edx, [ebp - 018h]
L5faca2:
    push edx
L5faca3:
    push ecx
L5faca4:
    movss dword ptr [esp], xmm0
L5faca9:
    push eax
L5facaa:
    mov ecx, esi
L5facac:
    call get_control_point_at_time
L5facb1:
    mov eax, dword ptr [edi + 084h]
L5facb7:
    movss xmm1, dword ptr [ebp + eax*4 - 018h]
L5facbd:
    xorps xmm2, xmm2
L5facc0:
    comiss xmm2, xmm1
L5facc3:
    jbe short L5facc8
L5facc5:
    movaps xmm1, xmm2
L5facc8:
    mulss xmm1, dword ptr [ebp + 0ch]
L5faccd:
    jmp short L5facd2
L5faccf:
    xorps xmm2, xmm2
L5facd2:
    movss xmm0, dword ptr [ebp - 8]
L5facd7:
    ucomiss xmm0, xmm2
L5facda:
    lahf
L5facdb:
    test ah, 044h
L5facde:
    jnp short L5face4
L5face0:
    mulss xmm1, xmm0
L5face4:
    movss xmm3, dword ptr [edi + 06ch]
L5face9:
    movss xmm4, dword ptr [esi + 034h]
L5facee:
    ucomiss xmm3, xmm2
L5facf1:
    lahf
L5facf2:
    movaps xmm0, xmm4
L5facf5:
    subss xmm0, dword ptr [ebp + 8]
L5facfa:
    movss dword ptr [ebp + 0ch], xmm4
L5facff:
    test ah, 044h
L5fad02:
    jnp short L5fad11
L5fad04:
    movss xmm2, dword ptr [ebp - 0ch]
L5fad09:
    comiss xmm2, xmm0
L5fad0c:
    jbe short L5fad11
L5fad0e:
    movaps xmm0, xmm2
L5fad11:
    movaps xmm5, xmm4
L5fad14:
    subss xmm5, xmm0
L5fad18:
    movss xmm0, dword ptr [float_four]
L5fad20:
    comiss xmm0, xmm5
L5fad23:
    ja short L5fad28
L5fad25:
    movaps xmm5, xmm0
L5fad28:
    mov eax, dword ptr [ebp + 010h]
L5fad2b:
    movsd xmm7, qword ptr [double_one]
L5fad33:
    movaps xmm0, xmm5
L5fad36:
    mulss xmm0, xmm1
L5fad3a:
    movsd xmm1, qword ptr [double_integer_bias]
L5fad42:
    cvtps2pd xmm2, xmm0
L5fad45:
    movsd xmm0, qword ptr [double_sign_mask]
L5fad4d:
    andpd xmm0, xmm2
L5fad51:
    movapd xmm3, xmm0
L5fad55:
    movapd xmm0, xmm2
L5fad59:
    xorpd xmm0, xmm3
L5fad5d:
    cmpltsd xmm0, xmm1
L5fad62:
    andpd xmm1, xmm0
L5fad66:
    orpd xmm1, xmm3
L5fad6a:
    movapd xmm0, xmm2
L5fad6e:
    addsd xmm0, xmm1
L5fad72:
    subsd xmm0, xmm1
L5fad76:
    xor ecx, ecx
L5fad78:
    movapd xmm1, xmm0
L5fad7c:
    subsd xmm1, xmm2
L5fad80:
    mov dword ptr [eax + 8], ecx
L5fad83:
    mov dword ptr [eax + 0ch], ecx
L5fad86:
    movsd qword ptr [eax], xmm2
L5fad8a:
    mov edi, dword ptr [esi + 044h]
L5fad8d:
    mov eax, dword ptr [esi + 068h]
L5fad90:
    cmpnlesd xmm1, xmm3
L5fad95:
    andpd xmm1, xmm7
L5fad99:
    subsd xmm0, xmm1
L5fad9d:
    cvttsd2si ecx, xmm0
L5fada1:
    lea edx, [edi + ecx*1]
L5fada4:
    movaps xmm6, xmm4
L5fada7:
    subss xmm6, xmm5
L5fadab:
    mov dword ptr [ebp + 8], ecx
L5fadae:
    cmp eax, edx
L5fadb0:
    jge short L5fadb9
L5fadb2:
    sub eax, edi
L5fadb4:
    mov dword ptr [ebp + 8], eax
L5fadb7:
    mov ecx, eax
L5fadb9:
    movd xmm0, dword ptr [ebp + 8]
L5fadbe:
    add ecx, edi
L5fadc0:
    lea eax, [ecx + 3]
L5fadc3:
    cdq
L5fadc4:
    and edx, 3
L5fadc7:
    add eax, edx
L5fadc9:
    cvtdq2ps xmm0, xmm0
L5fadcc:
    sar eax, 2
L5fadcf:
    divss xmm5, xmm0
L5fadd3:
    movaps xmm0, xmm5
L5fadd6:
    mov dword ptr [ebp + 010h], ecx
L5fadd9:
    mov dword ptr [esi + 044h], ecx
L5faddc:
    mov dword ptr [esi + 030h], eax
L5faddf:
    addss xmm0, xmm6
L5fade3:
    cmp edi, ecx
L5fade5:
    jge near ptr L5faf1e
L5fadeb:
    mov edx, ecx
L5faded:
    sub edx, edi
L5fadef:
    cmp edx, 4
L5fadf2:
    jl near ptr L5faee3
L5fadf8:
    lea ecx, [edi + 1]
L5fadfb:
    jmp short L5fae00
L5fadfd:
    db 08dh, 049h, 000h ; three-byte alignment nop
L5fae00:
    mov eax, edi
L5fae02:
    cdq
L5fae03:
    and edx, 3
L5fae06:
    add eax, edx
L5fae08:
    sar eax, 2
L5fae0b:
    imul eax, dword ptr [esi + 0178h]
L5fae12:
    mov edx, edi
L5fae14:
    and edx, 3
L5fae17:
    add eax, edx
L5fae19:
    comiss xmm4, xmm0
L5fae1c:
    mov edx, dword ptr [esi + 0118h]
L5fae22:
    lea eax, [edx + eax*4]
L5fae25:
    ja short L5fae2a
L5fae27:
    movaps xmm0, xmm4
L5fae2a:
    movss dword ptr [eax], xmm0
L5fae2e:
    mov eax, ecx
L5fae30:
    cdq
L5fae31:
    and edx, 3
L5fae34:
    add eax, edx
L5fae36:
    sar eax, 2
L5fae39:
    imul eax, dword ptr [esi + 0178h]
L5fae40:
    mov edx, ecx
L5fae42:
    and edx, 3
L5fae45:
    add eax, edx
L5fae47:
    mov edx, dword ptr [esi + 0118h]
L5fae4d:
    addss xmm0, xmm5
L5fae51:
    comiss xmm4, xmm0
L5fae54:
    lea eax, [edx + eax*4]
L5fae57:
    ja short L5fae5c
L5fae59:
    movaps xmm0, xmm4
L5fae5c:
    movss dword ptr [eax], xmm0
L5fae60:
    lea eax, [ecx + 1]
L5fae63:
    cdq
L5fae64:
    and edx, 3
L5fae67:
    add eax, edx
L5fae69:
    sar eax, 2
L5fae6c:
    imul eax, dword ptr [esi + 0178h]
L5fae73:
    lea edx, [ecx + 1]
L5fae76:
    and edx, 3
L5fae79:
    add eax, edx
L5fae7b:
    mov edx, dword ptr [esi + 0118h]
L5fae81:
    addss xmm0, xmm5
L5fae85:
    comiss xmm4, xmm0
L5fae88:
    lea eax, [edx + eax*4]
L5fae8b:
    ja short L5fae90
L5fae8d:
    movaps xmm0, xmm4
L5fae90:
    movss dword ptr [eax], xmm0
L5fae94:
    lea eax, [ecx + 2]
L5fae97:
    cdq
L5fae98:
    and edx, 3
L5fae9b:
    add eax, edx
L5fae9d:
    sar eax, 2
L5faea0:
    imul eax, dword ptr [esi + 0178h]
L5faea7:
    lea edx, [ecx - 2]
L5faeaa:
    and edx, 3
L5faead:
    add eax, edx
L5faeaf:
    mov edx, dword ptr [esi + 0118h]
L5faeb5:
    addss xmm0, xmm5
L5faeb9:
    comiss xmm4, xmm0
L5faebc:
    lea eax, [edx + eax*4]
L5faebf:
    ja short L5faec4
L5faec1:
    movaps xmm0, xmm4
L5faec4:
    movss dword ptr [eax], xmm0
L5faec8:
    mov eax, dword ptr [ebp + 010h]
L5faecb:
    add edi, 4
L5faece:
    add eax, -3
L5faed1:
    add ecx, 4
L5faed4:
    addss xmm0, xmm5
L5faed8:
    cmp edi, eax
L5faeda:
    jl near ptr L5fae00
L5faee0:
    mov ecx, dword ptr [ebp + 010h]
L5faee3:
    cmp edi, ecx
L5faee5:
    jge short L5faf1e
L5faee7:
    mov eax, edi
L5faee9:
    cdq
L5faeea:
    and edx, 3
L5faeed:
    add eax, edx
L5faeef:
    sar eax, 2
L5faef2:
    imul eax, dword ptr [esi + 0178h]
L5faef9:
    mov edx, edi
L5faefb:
    and edx, 3
L5faefe:
    add eax, edx
L5faf00:
    comiss xmm4, xmm0
L5faf03:
    mov edx, dword ptr [esi + 0118h]
L5faf09:
    lea eax, [edx + eax*4]
L5faf0c:
    ja short L5faf11
L5faf0e:
    movaps xmm0, xmm4
L5faf11:
    inc edi
L5faf12:
    movss dword ptr [eax], xmm0
L5faf16:
    addss xmm0, xmm5
L5faf1a:
    cmp edi, ecx
L5faf1c:
    jl short L5faee7
L5faf1e:
    cmp byte ptr [skip_simulation_flag], 0
L5faf25:
    jne short L5faf98
L5faf27:
    mov eax, dword ptr [esi + 060h]
L5faf2a:
    movaps xmm0, xmm4
L5faf2d:
    subss xmm0, dword ptr [eax + 03fch]
L5faf35:
    comiss xmm6, xmm0
L5faf38:
    ja short L5faf3d
L5faf3a:
    movaps xmm6, xmm0
L5faf3d:
    comiss xmm4, xmm6
L5faf40:
    xorps xmm0, xmm0
L5faf43:
    movss xmm0, xmm6
L5faf47:
    shufps xmm0, xmm0, 0
L5faf4b:
    movss dword ptr [esi + 034h], xmm6
L5faf50:
    movaps xmmword ptr [esi + 020h], xmm0
L5faf54:
    movss dword ptr [esi + 040h], xmm6
L5faf59:
    movss dword ptr [ebp + 8], xmm6
L5faf5e:
    jbe short L5faf98
L5faf60:
    movss xmm0, dword ptr [float_point_one]
L5faf68:
    push ecx
L5faf69:
    mov ecx, esi
L5faf6b:
    movss dword ptr [esp], xmm0
L5faf70:
    call simulate_particles
L5faf75:
    movss xmm0, dword ptr [ebp + 8]
L5faf7a:
    movss xmm1, dword ptr [ebp + 0ch]
L5faf7f:
    cvtps2pd xmm0, xmm0
L5faf82:
    addsd xmm0, qword ptr [double_point_one]
L5faf8a:
    cvtsd2ss xmm0, xmm0
L5faf8e:
    comiss xmm1, xmm0
L5faf91:
    movss dword ptr [ebp + 8], xmm0
L5faf96:
    ja short L5faf60
L5faf98:
    pop edi
L5faf99:
    pop esi
L5faf9a:
    mov esp, ebp
L5faf9c:
    pop ebp
L5faf9d:
    ret 0ch
continuous_emitter_skip ENDP
END



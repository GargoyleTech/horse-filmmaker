.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN CalculatePathValues:NEAR
EXTERN FourEpsilons:DWORD
EXTERN FourOnes:DWORD
EXTERN FourThrees:DWORD
EXTERN FourPointFives:DWORD
.code
PUBLIC _IfmConstrainDistanceToPath
_IfmConstrainDistanceToPath PROC
loc_5eed40:
    push ebx
loc_5eed41:
    mov ebx, esp
loc_5eed43:
    sub esp, 8
loc_5eed46:
    and esp, 0fffffff0h
loc_5eed49:
    add esp, 4
loc_5eed4c:
    push ebp
loc_5eed4d:
    mov ebp, dword ptr [ebx + 4]
loc_5eed50:
    mov dword ptr [esp + 4], ebp
loc_5eed54:
    mov ebp, esp
loc_5eed56:
    sub esp, 0248h
loc_5eed5c:
    push esi
loc_5eed5d:
    push edi
loc_5eed5e:
    mov dword ptr [ebp - 8], ecx
loc_5eed61:
    mov esi, dword ptr [ebx + 010h]
loc_5eed64:
    mov eax, 0aaaaaaabh
loc_5eed69:
    mul dword ptr [esi + 0158h]
loc_5eed6f:
    mov eax, edx
loc_5eed71:
    shr eax, 3
loc_5eed74:
    mov dword ptr [ebp - 01ch], eax
loc_5eed77:
    imul eax, dword ptr [ebx + 8]
loc_5eed7b:
    mov edx, dword ptr [esi + 0118h]
loc_5eed81:
    lea eax, [eax + eax*2]
loc_5eed84:
    shl eax, 4
loc_5eed87:
    mov edi, dword ptr [esi + 0f8h]
loc_5eed8d:
    add edi, eax
loc_5eed8f:
    mov eax, dword ptr [esi + 0178h]
loc_5eed95:
    shr eax, 2
loc_5eed98:
    mov dword ptr [ebp - 0ch], eax
loc_5eed9b:
    imul eax, dword ptr [ebx + 8]
loc_5eed9f:
    shl eax, 4
loc_5eeda2:
    mov dword ptr [ebp - 010h], edx
loc_5eeda5:
    add dword ptr [ebp - 010h], eax
loc_5eeda8:
    mov edx, dword ptr [ecx + 094h]
loc_5eedae:
    mov eax, dword ptr [esi + edx*4 + 0158h]
loc_5eedb5:
    mov edx, dword ptr [esi + edx*4 + 0f8h]
loc_5eedbc:
    movss xmm0, dword ptr [esi + 034h]
loc_5eedc1:
    shr eax, 2
loc_5eedc4:
    mov dword ptr [ebp - 014h], eax
loc_5eedc7:
    imul eax, dword ptr [ebx + 8]
loc_5eedcb:
    shl eax, 4
loc_5eedce:
    mov dword ptr [ebp - 018h], edx
loc_5eedd1:
    add dword ptr [ebp - 018h], eax
loc_5eedd4:
    lea eax, [ebp - 054h]
loc_5eedd7:
    push eax
loc_5eedd8:
    lea edx, [ebp - 048h]
loc_5eeddb:
    push edx
loc_5eeddc:
    lea eax, [ebp - 03ch]
loc_5eeddf:
    push eax
loc_5eede0:
    push ecx
loc_5eede1:
    add ecx, 07ch
loc_5eede4:
    movss dword ptr [esp], xmm0
loc_5eede9:
    push ecx
loc_5eedea:
    mov ecx, esi
loc_5eedec:
    call CalculatePathValues
loc_5eedf1:
    movss xmm0, dword ptr [esi + 034h]
loc_5eedf6:
    mov esi, dword ptr [ebp - 8]
loc_5eedf9:
    movss xmm3, dword ptr [esi + 070h]
loc_5eedfe:
    xorps xmm4, xmm4
loc_5eee01:
    shufps xmm0, xmm0, 0
loc_5eee05:
    xorps xmm7, xmm7
loc_5eee08:
    movaps xmmword ptr [ebp - 01d0h], xmm0
loc_5eee0f:
    movss xmm0, dword ptr [esi + 074h]
loc_5eee14:
    comiss xmm0, xmm4
loc_5eee17:
    movss xmm7, xmm3
loc_5eee1b:
    shufps xmm7, xmm7, 0
loc_5eee1f:
    movaps xmm1, xmm7
loc_5eee22:
    mov byte ptr [ebp - 1], 1
loc_5eee26:
    movaps xmmword ptr [ebp - 0190h], xmm7
loc_5eee2d:
    movaps xmmword ptr [ebp - 080h], xmm1
loc_5eee31:
    jb short loc_5eee5a
loc_5eee33:
    ucomiss xmm0, xmm3
loc_5eee36:
    lahf 
loc_5eee37:
    mov byte ptr [ebp - 1], 1
loc_5eee3b:
    test ah, 044h
loc_5eee3e:
    jnp short loc_5eee44
loc_5eee40:
    mov byte ptr [ebp - 1], 0
loc_5eee44:
    xorps xmm1, xmm1
loc_5eee47:
    movss xmm1, xmm0
loc_5eee4b:
    movaps xmm0, xmm1
loc_5eee4e:
    shufps xmm0, xmm0, 0
loc_5eee52:
    movaps xmmword ptr [ebp - 080h], xmm0
loc_5eee56:
    movaps xmm1, xmmword ptr [ebp - 080h]
loc_5eee5a:
    movss xmm0, dword ptr [esi + 078h]
loc_5eee5f:
    comiss xmm0, xmm4
loc_5eee62:
    movaps xmm2, xmm1
loc_5eee65:
    jb short loc_5eee87
loc_5eee67:
    ucomiss xmm0, xmm3
loc_5eee6a:
    lahf 
loc_5eee6b:
    test ah, 044h
loc_5eee6e:
    jp short loc_5eee77
loc_5eee70:
    mov eax, 1
loc_5eee75:
    jmp short loc_5eee79
loc_5eee77:
    xor eax, eax
loc_5eee79:
    and byte ptr [ebp - 1], al
loc_5eee7c:
    xorps xmm2, xmm2
loc_5eee7f:
    movss xmm2, xmm0
loc_5eee83:
    shufps xmm2, xmm2, 0
loc_5eee87:
    movaps xmm0, xmm1
loc_5eee8a:
    subps xmm0, xmm7
loc_5eee8d:
    movaps xmmword ptr [ebp - 0d0h], xmm0
loc_5eee94:
    movss xmm4, dword ptr [ebp - 044h]
loc_5eee99:
    movaps xmm0, xmm2
loc_5eee9c:
    subps xmm0, xmm1
loc_5eee9f:
    movaps xmmword ptr [ebp - 0110h], xmm0
loc_5eeea6:
    movss xmm0, dword ptr [esi + 06ch]
loc_5eeeab:
    shufps xmm0, xmm0, 0
loc_5eeeaf:
    movaps xmmword ptr [ebp - 0150h], xmm0
loc_5eeeb6:
    movss xmm0, dword ptr [esi + 06ch]
loc_5eeebb:
    mulss xmm0, xmm0
loc_5eeebf:
    movss xmm5, dword ptr [ebp - 040h]
loc_5eeec4:
    maxps xmm1, xmm2
loc_5eeec7:
    xorps xmm3, xmm3
loc_5eeeca:
    movss xmm3, xmm0
loc_5eeece:
    movaps xmm0, xmm3
loc_5eeed1:
    shufps xmm0, xmm0, 0
loc_5eeed5:
    movaps xmmword ptr [ebp - 0210h], xmm0
loc_5eeedc:
    movss xmm3, dword ptr [ebp - 048h]
loc_5eeee1:
    maxps xmm7, xmm1
loc_5eeee4:
    movaps xmm0, xmm7
loc_5eeee7:
    mulps xmm0, xmm7
loc_5eeeea:
    movaps xmmword ptr [ebp - 0c0h], xmm0
loc_5eeef1:
    movss xmm0, dword ptr [ebp - 03ch]
loc_5eeef6:
    shufps xmm0, xmm0, 0
loc_5eeefa:
    movaps xmmword ptr [ebp - 0140h], xmm0
loc_5eef01:
    movss xmm0, dword ptr [ebp - 038h]
loc_5eef06:
    shufps xmm0, xmm0, 0
loc_5eef0a:
    movaps xmmword ptr [ebp - 0130h], xmm0
loc_5eef11:
    movss xmm0, dword ptr [ebp - 034h]
loc_5eef16:
    shufps xmm0, xmm0, 0
loc_5eef1a:
    movaps xmmword ptr [ebp - 0120h], xmm0
loc_5eef21:
    xorps xmm0, xmm0
loc_5eef24:
    movss xmm0, xmm3
loc_5eef28:
    shufps xmm0, xmm0, 0
loc_5eef2c:
    movaps xmmword ptr [ebp - 01c0h], xmm0
loc_5eef33:
    xorps xmm0, xmm0
loc_5eef36:
    movss xmm0, xmm4
loc_5eef3a:
    shufps xmm0, xmm0, 0
loc_5eef3e:
    movaps xmmword ptr [ebp - 01b0h], xmm0
loc_5eef45:
    xorps xmm0, xmm0
loc_5eef48:
    movss xmm0, xmm5
loc_5eef4c:
    shufps xmm0, xmm0, 0
loc_5eef50:
    movaps xmmword ptr [ebp - 01a0h], xmm0
loc_5eef57:
    movaps xmm0, xmm3
loc_5eef5a:
    subss xmm0, dword ptr [ebp - 03ch]
loc_5eef5f:
    xorps xmm6, xmm6
loc_5eef62:
    movss xmm6, xmm0
loc_5eef66:
    movaps xmm0, xmm6
loc_5eef69:
    shufps xmm0, xmm0, 0
loc_5eef6d:
    movaps xmmword ptr [ebp - 0100h], xmm0
loc_5eef74:
    xorps xmm0, xmm0
loc_5eef77:
    movaps xmm1, xmm4
loc_5eef7a:
    subss xmm1, dword ptr [ebp - 038h]
loc_5eef7f:
    movss xmm0, xmm1
loc_5eef83:
    movss xmm1, dword ptr [ebp - 050h]
loc_5eef88:
    shufps xmm0, xmm0, 0
loc_5eef8c:
    movaps xmmword ptr [ebp - 0f0h], xmm0
loc_5eef93:
    xorps xmm0, xmm0
loc_5eef96:
    movaps xmm2, xmm5
loc_5eef99:
    subss xmm2, dword ptr [ebp - 034h]
loc_5eef9e:
    movss xmm0, xmm2
loc_5eefa2:
    movss xmm2, dword ptr [ebp - 04ch]
loc_5eefa7:
    shufps xmm0, xmm0, 0
loc_5eefab:
    movaps xmmword ptr [ebp - 0e0h], xmm0
loc_5eefb2:
    movss xmm0, dword ptr [ebp - 054h]
loc_5eefb7:
    subss xmm0, xmm3
loc_5eefbb:
    xorps xmm3, xmm3
loc_5eefbe:
    movss xmm3, xmm0
loc_5eefc2:
    movaps xmm0, xmm3
loc_5eefc5:
    shufps xmm0, xmm0, 0
loc_5eefc9:
    movaps xmmword ptr [ebp - 0180h], xmm0
loc_5eefd0:
    xorps xmm0, xmm0
loc_5eefd3:
    subss xmm1, xmm4
loc_5eefd7:
    movss xmm0, xmm1
loc_5eefdb:
    shufps xmm0, xmm0, 0
loc_5eefdf:
    movaps xmmword ptr [ebp - 0170h], xmm0
loc_5eefe6:
    mov byte ptr [ebp - 2], 0
loc_5eefea:
    subss xmm2, xmm5
loc_5eefee:
    xorps xmm0, xmm0
loc_5eeff1:
    mov edx, dword ptr [ebp - 01ch]
loc_5eeff4:
    mov ecx, dword ptr [ebp - 0ch]
loc_5eeff7:
    mov eax, dword ptr [ebp - 014h]
loc_5eeffa:
    lea edx, [edx + edx*2]
loc_5eeffd:
    shl ecx, 4
loc_5ef000:
    shl edx, 4
loc_5ef003:
    movss xmm0, xmm2
loc_5ef007:
    shl eax, 4
loc_5ef00a:
    shufps xmm0, xmm0, 0
loc_5ef00e:
    movaps xmmword ptr [ebp - 0160h], xmm0
loc_5ef015:
    mov dword ptr [ebp - 8], ecx
loc_5ef018:
    mov dword ptr [ebp - 01ch], eax
loc_5ef01b:
    cmp dword ptr [esi + 094h], 013h
loc_5ef022:
    mov eax, dword ptr [ebp - 018h]
loc_5ef025:
    jne short loc_5ef02c
loc_5ef027:
    mov eax, OFFSET FourOnes
loc_5ef02c:
    cmp byte ptr [ebp - 1], 0
loc_5ef030:
    movss xmm0, dword ptr [esi + 090h]
loc_5ef038:
    mov ecx, dword ptr [ebp - 010h]
loc_5ef03b:
    movaps xmm3, xmmword ptr [ebp - 01d0h]
loc_5ef042:
    subps xmm3, xmmword ptr [ecx]
loc_5ef045:
    movaps xmm4, xmmword ptr [ebp - 0180h]
loc_5ef04c:
    movaps xmm5, xmmword ptr [ebp - 0170h]
loc_5ef053:
    movaps xmm6, xmmword ptr [ebp - 0160h]
loc_5ef05a:
    shufps xmm0, xmm0, 0
loc_5ef05e:
    mulps xmm0, xmmword ptr [eax]
loc_5ef061:
    maxps xmm0, xmmword ptr [FourEpsilons]
loc_5ef068:
    movaps xmmword ptr [ebp - 070h], xmm0
loc_5ef06c:
    movaps xmm0, xmmword ptr [FourOnes]
loc_5ef073:
    movaps xmm2, xmmword ptr [ebp - 070h]
loc_5ef077:
    movaps xmm1, xmm0
loc_5ef07a:
    divps xmm1, xmm2
loc_5ef07d:
    movaps xmm2, xmmword ptr [ebp - 0f0h]
loc_5ef084:
    mulps xmm1, xmm3
loc_5ef087:
    movaps xmm3, xmmword ptr [ebp - 0e0h]
loc_5ef08e:
    minps xmm0, xmm1
loc_5ef091:
    movaps xmm1, xmmword ptr [ebp - 0100h]
loc_5ef098:
    mulps xmm1, xmm0
loc_5ef09b:
    addps xmm1, xmmword ptr [ebp - 0140h]
loc_5ef0a2:
    mulps xmm2, xmm0
loc_5ef0a5:
    addps xmm2, xmmword ptr [ebp - 0130h]
loc_5ef0ac:
    mulps xmm4, xmm0
loc_5ef0af:
    addps xmm4, xmmword ptr [ebp - 01c0h]
loc_5ef0b6:
    subps xmm4, xmm1
loc_5ef0b9:
    mulps xmm5, xmm0
loc_5ef0bc:
    addps xmm5, xmmword ptr [ebp - 01b0h]
loc_5ef0c3:
    subps xmm5, xmm2
loc_5ef0c6:
    mulps xmm6, xmm0
loc_5ef0c9:
    addps xmm6, xmmword ptr [ebp - 01a0h]
loc_5ef0d0:
    mulps xmm3, xmm0
loc_5ef0d3:
    addps xmm3, xmmword ptr [ebp - 0120h]
loc_5ef0da:
    subps xmm6, xmm3
loc_5ef0dd:
    mulps xmm4, xmm0
loc_5ef0e0:
    addps xmm4, xmm1
loc_5ef0e3:
    movaps xmm1, xmmword ptr [edi + 010h]
loc_5ef0e7:
    mulps xmm5, xmm0
loc_5ef0ea:
    addps xmm5, xmm2
loc_5ef0ed:
    movaps xmm2, xmmword ptr [edi + 020h]
loc_5ef0f1:
    subps xmm1, xmm5
loc_5ef0f4:
    mulps xmm6, xmm0
loc_5ef0f7:
    addps xmm6, xmm3
loc_5ef0fa:
    movaps xmm3, xmmword ptr [edi]
loc_5ef0fd:
    subps xmm2, xmm6
loc_5ef100:
    subps xmm3, xmm4
loc_5ef103:
    movaps xmmword ptr [ebp - 0b0h], xmm4
loc_5ef10a:
    movaps xmm4, xmm1
loc_5ef10d:
    movaps xmmword ptr [ebp - 0a0h], xmm5
loc_5ef114:
    movaps xmm5, xmm2
loc_5ef117:
    movaps xmm2, xmm4
loc_5ef11a:
    mulps xmm2, xmm4
loc_5ef11d:
    movaps xmm1, xmm3
loc_5ef120:
    mulps xmm1, xmm3
loc_5ef123:
    addps xmm2, xmm1
loc_5ef126:
    movaps xmm1, xmm5
loc_5ef129:
    mulps xmm1, xmm5
loc_5ef12c:
    addps xmm2, xmm1
loc_5ef12f:
    movaps xmm1, xmmword ptr [ebp - 0c0h]
loc_5ef136:
    movaps xmmword ptr [ebp - 090h], xmm6
loc_5ef13d:
    cmpltps xmm1, xmm2
loc_5ef141:
    jne short loc_5ef17c
loc_5ef143:
    movmskps eax, xmm1
loc_5ef146:
    test eax, eax
loc_5ef148:
    jne short loc_5ef17c
loc_5ef14a:
    movaps xmm1, xmm0
loc_5ef14d:
    mulps xmm1, xmmword ptr [ebp - 0d0h]
loc_5ef154:
    addps xmm1, xmmword ptr [ebp - 0190h]
loc_5ef15b:
    movaps xmm7, xmm0
loc_5ef15e:
    mulps xmm7, xmmword ptr [ebp - 0110h]
loc_5ef165:
    addps xmm7, xmmword ptr [ebp - 080h]
loc_5ef169:
    subps xmm7, xmm1
loc_5ef16c:
    mulps xmm7, xmm0
loc_5ef16f:
    addps xmm7, xmm1
loc_5ef172:
    movaps xmm1, xmm7
loc_5ef175:
    mulps xmm1, xmm7
loc_5ef178:
    cmpltps xmm1, xmm2
loc_5ef17c:
    movaps xmm0, xmm2
loc_5ef17f:
    cmpltps xmm0, xmmword ptr [ebp - 0210h]
loc_5ef187:
    movaps xmmword ptr [ebp - 030h], xmm0
loc_5ef18b:
    orps xmm0, xmm1
loc_5ef18e:
    movmskps ecx, xmm0
loc_5ef191:
    test ecx, ecx
loc_5ef193:
    je near ptr loc_5ef2c7
loc_5ef199:
    rsqrtps xmm6, xmm2
loc_5ef19c:
    movaps xmm0, xmm6
loc_5ef19f:
    mulps xmm0, xmm6
loc_5ef1a2:
    mulps xmm0, xmm2
loc_5ef1a5:
    movaps xmmword ptr [ebp - 070h], xmm0
loc_5ef1a9:
    movaps xmm0, xmmword ptr [FourThrees]
loc_5ef1b0:
    subps xmm0, xmmword ptr [ebp - 070h]
loc_5ef1b4:
    mulps xmm0, xmm6
loc_5ef1b7:
    mulps xmm0, xmmword ptr [FourPointFives]
loc_5ef1be:
    mulps xmm5, xmm0
loc_5ef1c1:
    mulps xmm3, xmm0
loc_5ef1c4:
    mulps xmm4, xmm0
loc_5ef1c7:
    movaps xmm6, xmm5
loc_5ef1ca:
    movaps xmm0, xmm3
loc_5ef1cd:
    mulps xmm0, xmm7
loc_5ef1d0:
    addps xmm0, xmmword ptr [ebp - 0b0h]
loc_5ef1d7:
    movaps xmmword ptr [ebp - 0240h], xmm0
loc_5ef1de:
    movaps xmm0, xmmword ptr [ebp - 0a0h]
loc_5ef1e5:
    movaps xmm2, xmm4
loc_5ef1e8:
    mulps xmm2, xmm7
loc_5ef1eb:
    addps xmm0, xmm2
loc_5ef1ee:
    movaps xmm2, xmmword ptr [ebp - 090h]
loc_5ef1f5:
    mulps xmm6, xmm7
loc_5ef1f8:
    addps xmm2, xmm6
loc_5ef1fb:
    movaps xmm6, xmmword ptr [ebp - 0150h]
loc_5ef202:
    mulps xmm5, xmm6
loc_5ef205:
    mulps xmm3, xmm6
loc_5ef208:
    addps xmm3, xmmword ptr [ebp - 0b0h]
loc_5ef20f:
    mulps xmm4, xmm6
loc_5ef212:
    movaps xmmword ptr [ebp - 0200h], xmm3
loc_5ef219:
    movaps xmm3, xmmword ptr [ebp - 0a0h]
loc_5ef220:
    addps xmm3, xmm4
loc_5ef223:
    movaps xmmword ptr [ebp - 01f0h], xmm3
loc_5ef22a:
    movaps xmm3, xmmword ptr [ebp - 090h]
loc_5ef231:
    addps xmm3, xmm5
loc_5ef234:
    movaps xmm5, xmmword ptr [ebp - 0240h]
loc_5ef23b:
    andps xmm5, xmm1
loc_5ef23e:
    movaps xmmword ptr [ebp - 01e0h], xmm3
loc_5ef245:
    movaps xmm3, xmmword ptr [ebp - 030h]
loc_5ef249:
    movaps xmmword ptr [ebp - 030h], xmm5
loc_5ef24d:
    movaps xmm5, xmmword ptr [edi]
loc_5ef250:
    movaps xmm6, xmm1
loc_5ef253:
    andnps xmm6, xmm5
loc_5ef256:
    movaps xmm5, xmmword ptr [ebp - 030h]
loc_5ef25a:
    orps xmm5, xmm6
loc_5ef25d:
    movaps xmm6, xmmword ptr [edi + 010h]
loc_5ef261:
    andps xmm0, xmm1
loc_5ef264:
    movaps xmm4, xmm3
loc_5ef267:
    andnps xmm4, xmm5
loc_5ef26a:
    movaps xmm5, xmmword ptr [ebp - 0200h]
loc_5ef271:
    andps xmm5, xmm3
loc_5ef274:
    orps xmm4, xmm5
loc_5ef277:
    movaps xmm5, xmm1
loc_5ef27a:
    andnps xmm5, xmm6
loc_5ef27d:
    movaps xmm6, xmmword ptr [edi + 020h]
loc_5ef281:
    orps xmm0, xmm5
loc_5ef284:
    movaps xmmword ptr [ebp - 030h], xmm3
loc_5ef288:
    movaps xmm5, xmmword ptr [ebp - 030h]
loc_5ef28c:
    andnps xmm5, xmm0
loc_5ef28f:
    movaps xmm0, xmmword ptr [ebp - 01f0h]
loc_5ef296:
    andps xmm2, xmm1
loc_5ef299:
    andps xmm0, xmm3
loc_5ef29c:
    orps xmm5, xmm0
loc_5ef29f:
    andnps xmm1, xmm6
loc_5ef2a2:
    orps xmm2, xmm1
loc_5ef2a5:
    movaps xmm1, xmmword ptr [ebp - 01e0h]
loc_5ef2ac:
    movaps xmm0, xmm3
loc_5ef2af:
    andnps xmm0, xmm2
loc_5ef2b2:
    andps xmm1, xmm3
loc_5ef2b5:
    orps xmm0, xmm1
loc_5ef2b8:
    movaps xmmword ptr [edi], xmm4
loc_5ef2bb:
    movaps xmmword ptr [edi + 010h], xmm5
loc_5ef2bf:
    movaps xmmword ptr [edi + 020h], xmm0
loc_5ef2c3:
    mov byte ptr [ebp - 2], 1
loc_5ef2c7:
    mov eax, dword ptr [ebp - 8]
loc_5ef2ca:
    mov ecx, dword ptr [ebp - 01ch]
loc_5ef2cd:
    add dword ptr [ebp - 010h], eax
loc_5ef2d0:
    add dword ptr [ebp - 018h], ecx
loc_5ef2d3:
    add edi, edx
loc_5ef2d5:
    dec dword ptr [ebx + 0ch]
loc_5ef2d8:
    jne near ptr loc_5ef01b
loc_5ef2de:
    mov al, byte ptr [ebp - 2]
loc_5ef2e1:
    pop edi
loc_5ef2e2:
    pop esi
loc_5ef2e3:
    mov esp, ebp
loc_5ef2e5:
    pop ebp
loc_5ef2e6:
    mov esp, ebx
loc_5ef2e8:
    pop ebx
loc_5ef2e9:
    ret 014h
_IfmConstrainDistanceToPath ENDP
END



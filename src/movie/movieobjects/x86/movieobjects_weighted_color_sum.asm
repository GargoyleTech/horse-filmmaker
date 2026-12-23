.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __real@3f800000:DWORD
EXTERN __real@3f000000:DWORD
.code
PUBLIC movieobjects_weighted_color_sum
movieobjects_weighted_color_sum PROC
L4ffe80:
    push ebp
L4ffe81:
    mov ebp, esp
L4ffe83:
    xorps xmm3, xmm3
L4ffe86:
    mov ecx, dword ptr [ebp + 010h]
L4ffe89:
    push esi
L4ffe8a:
    push edi
L4ffe8b:
    mov edi, dword ptr [ebp + 014h]
L4ffe8e:
    xor edx, edx
L4ffe90:
    movaps xmm4, xmm3
L4ffe93:
    movaps xmm5, xmm3
L4ffe96:
    movaps xmm6, xmm3
L4ffe99:
    cmp edi, 4
L4ffe9c:
    jl near ptr L500013
L4ffea2:
    mov eax, dword ptr [ebp + 0ch]
L4ffea5:
    lea esi, [edi - 4]
L4ffea8:
    shr esi, 2
L4ffeab:
    add ecx, 8
L4ffeae:
    add eax, 2
L4ffeb1:
    inc esi
L4ffeb2:
    lea edx, [esi*4]
L4ffeb9:
    push ebx
L4ffeba:
    db 08dh, 09bh, 000h, 000h, 000h, 000h
L4ffec0:
    movzx ebx, byte ptr [eax - 2]
L4ffec4:
    movss xmm0, dword ptr [ecx - 8]
L4ffec9:
    xorps xmm1, xmm1
L4ffecc:
    cvtsi2ss xmm1, ebx
L4ffed0:
    movzx ebx, byte ptr [eax - 1]
L4ffed4:
    xorps xmm2, xmm2
L4ffed7:
    cvtsi2ss xmm2, ebx
L4ffedb:
    movzx ebx, byte ptr [eax]
L4ffede:
    mulss xmm1, xmm0
L4ffee2:
    addss xmm1, xmm3
L4ffee6:
    xorps xmm3, xmm3
L4ffee9:
    cvtsi2ss xmm3, ebx
L4ffeed:
    movzx ebx, byte ptr [eax + 1]
L4ffef1:
    mulss xmm2, xmm0
L4ffef5:
    addss xmm2, xmm4
L4ffef9:
    xorps xmm4, xmm4
L4ffefc:
    cvtsi2ss xmm4, ebx
L4fff00:
    movzx ebx, byte ptr [eax + 2]
L4fff04:
    mulss xmm3, xmm0
L4fff08:
    addss xmm3, xmm5
L4fff0c:
    mulss xmm4, xmm0
L4fff10:
    movss xmm0, dword ptr [ecx - 4]
L4fff15:
    xorps xmm5, xmm5
L4fff18:
    cvtsi2ss xmm5, ebx
L4fff1c:
    movzx ebx, byte ptr [eax + 3]
L4fff20:
    mulss xmm5, xmm0
L4fff24:
    addss xmm5, xmm1
L4fff28:
    xorps xmm1, xmm1
L4fff2b:
    cvtsi2ss xmm1, ebx
L4fff2f:
    movzx ebx, byte ptr [eax + 4]
L4fff33:
    mulss xmm1, xmm0
L4fff37:
    addss xmm1, xmm2
L4fff3b:
    xorps xmm2, xmm2
L4fff3e:
    cvtsi2ss xmm2, ebx
L4fff42:
    movzx ebx, byte ptr [eax + 5]
L4fff46:
    mulss xmm2, xmm0
L4fff4a:
    addss xmm2, xmm3
L4fff4e:
    addss xmm4, xmm6
L4fff52:
    xorps xmm3, xmm3
L4fff55:
    cvtsi2ss xmm3, ebx
L4fff59:
    movzx ebx, byte ptr [eax + 6]
L4fff5d:
    mulss xmm3, xmm0
L4fff61:
    movss xmm0, dword ptr [ecx]
L4fff65:
    addss xmm3, xmm4
L4fff69:
    xorps xmm4, xmm4
L4fff6c:
    cvtsi2ss xmm4, ebx
L4fff70:
    movzx ebx, byte ptr [eax + 7]
L4fff74:
    mulss xmm4, xmm0
L4fff78:
    addss xmm4, xmm5
L4fff7c:
    xorps xmm5, xmm5
L4fff7f:
    cvtsi2ss xmm5, ebx
L4fff83:
    movzx ebx, byte ptr [eax + 8]
L4fff87:
    mulss xmm5, xmm0
L4fff8b:
    addss xmm5, xmm1
L4fff8f:
    xorps xmm1, xmm1
L4fff92:
    cvtsi2ss xmm1, ebx
L4fff96:
    movzx ebx, byte ptr [eax + 9]
L4fff9a:
    mulss xmm1, xmm0
L4fff9e:
    addss xmm1, xmm2
L4fffa2:
    xorps xmm2, xmm2
L4fffa5:
    cvtsi2ss xmm2, ebx
L4fffa9:
    movzx ebx, byte ptr [eax + 0ah]
L4fffad:
    mulss xmm2, xmm0
L4fffb1:
    movss xmm0, dword ptr [ecx + 4]
L4fffb6:
    addss xmm2, xmm3
L4fffba:
    xorps xmm3, xmm3
L4fffbd:
    cvtsi2ss xmm3, ebx
L4fffc1:
    movzx ebx, byte ptr [eax + 0bh]
L4fffc5:
    mulss xmm3, xmm0
L4fffc9:
    addss xmm3, xmm4
L4fffcd:
    xorps xmm4, xmm4
L4fffd0:
    cvtsi2ss xmm4, ebx
L4fffd4:
    movzx ebx, byte ptr [eax + 0ch]
L4fffd8:
    mulss xmm4, xmm0
L4fffdc:
    addss xmm4, xmm5
L4fffe0:
    xorps xmm5, xmm5
L4fffe3:
    cvtsi2ss xmm5, ebx
L4fffe7:
    movzx ebx, byte ptr [eax + 0dh]
L4fffeb:
    mulss xmm5, xmm0
L4fffef:
    addss xmm5, xmm1
L4ffff3:
    xorps xmm6, xmm6
L4ffff6:
    cvtsi2ss xmm6, ebx
L4ffffa:
    add ecx, 010h
L4ffffd:
    add eax, 010h
L500000:
    dec esi
L500001:
    mulss xmm6, xmm0
L500005:
    addss xmm6, xmm2
L500009:
    jne near ptr L4ffec0
L50000f:
    mov ecx, dword ptr [ebp + 010h]
L500012:
    pop ebx
L500013:
    cmp edx, edi
L500015:
    jge short L500078
L500017:
    mov eax, dword ptr [ebp + 0ch]
L50001a:
    lea eax, [eax + edx*4 + 2]
L50001e:
    mov edi, edi
L500020:
    movzx esi, byte ptr [eax - 2]
L500024:
    movss xmm0, dword ptr [ecx + edx*4]
L500029:
    xorps xmm1, xmm1
L50002c:
    cvtsi2ss xmm1, esi
L500030:
    movzx esi, byte ptr [eax - 1]
L500034:
    mulss xmm1, xmm0
L500038:
    addss xmm3, xmm1
L50003c:
    xorps xmm1, xmm1
L50003f:
    cvtsi2ss xmm1, esi
L500043:
    movzx esi, byte ptr [eax]
L500046:
    mulss xmm1, xmm0
L50004a:
    addss xmm4, xmm1
L50004e:
    xorps xmm1, xmm1
L500051:
    cvtsi2ss xmm1, esi
L500055:
    movzx esi, byte ptr [eax + 1]
L500059:
    mulss xmm1, xmm0
L50005d:
    addss xmm5, xmm1
L500061:
    xorps xmm1, xmm1
L500064:
    inc edx
L500065:
    cvtsi2ss xmm1, esi
L500069:
    add eax, 4
L50006c:
    mulss xmm1, xmm0
L500070:
    addss xmm6, xmm1
L500074:
    cmp edx, edi
L500076:
    jl short L500020
L500078:
    mov eax, dword ptr [ebp + 8]
L50007b:
    cvttss2si ecx, xmm3
L50007f:
    cvttss2si edx, xmm4
L500083:
    mov byte ptr [eax], cl
L500085:
    mov byte ptr [eax + 1], dl
L500088:
    pop edi
L500089:
    cvttss2si ecx, xmm5
L50008d:
    cvttss2si edx, xmm6
L500091:
    mov byte ptr [eax + 2], cl
L500094:
    mov byte ptr [eax + 3], dl
L500097:
    pop esi
L500098:
    pop ebp
L500099:
    ret 
movieobjects_weighted_color_sum ENDP
END

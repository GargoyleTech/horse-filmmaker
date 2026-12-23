.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN FloatOne:DWORD
EXTERN RandomTable:DWORD
.code
PUBLIC ReinitializeScalarEndCap
ReinitializeScalarEndCap PROC
loc_1066bb60:
    push ebp
loc_1066bb61:
    mov ebp, esp
loc_1066bb63:
    push ebx
loc_1066bb64:
    push esi
loc_1066bb65:
    mov esi, dword ptr [ebp + 8]
loc_1066bb68:
    cmp byte ptr [esi + 071h], 0
loc_1066bb6c:
    mov ebx, ecx
loc_1066bb6e:
    je loc_1066bc50
loc_1066bb74:
    mov eax, dword ptr [ebp + 010h]
loc_1066bb77:
    cmp byte ptr [eax], 0
loc_1066bb7a:
    jne loc_1066bc50
loc_1066bb80:
    mov byte ptr [eax], 1
loc_1066bb83:
    mov ecx, dword ptr [ebx + 06ch]
loc_1066bb86:
    movss xmm2, dword ptr [ebx + 074h]
loc_1066bb8b:
    movss xmm1, dword ptr [ebx + 070h]
loc_1066bb90:
    mov eax, 1
loc_1066bb95:
    shl eax, cl
loc_1066bb97:
    movaps xmm0, xmm2
loc_1066bb9a:
    test eax, 010080h
loc_1066bb9f:
    je loc_1066bbd0
loc_1066bba1:
    movss xmm0, dword ptr [FloatOne]
loc_1066bba9:
    comiss xmm1, xmm0
loc_1066bbac:
    xorps xmm3, xmm3
loc_1066bbaf:
    jbe loc_1066bbb6
loc_1066bbb1:
    movaps xmm1, xmm0
loc_1066bbb4:
    jmp loc_1066bbbe
loc_1066bbb6:
    comiss xmm3, xmm1
loc_1066bbb9:
    jbe loc_1066bbbe
loc_1066bbbb:
    movaps xmm1, xmm3
loc_1066bbbe:
    comiss xmm2, xmm0
loc_1066bbc1:
    ja loc_1066bbd0
loc_1066bbc3:
    comiss xmm3, xmm2
loc_1066bbc6:
    jbe loc_1066bbcd
loc_1066bbc8:
    movaps xmm0, xmm3
loc_1066bbcb:
    jmp loc_1066bbd0
loc_1066bbcd:
    movaps xmm0, xmm2
loc_1066bbd0:
    xor ecx, ecx
loc_1066bbd2:
    cmp dword ptr [esi + 044h], ecx
loc_1066bbd5:
    jle loc_1066bc50
loc_1066bbd7:
    movss xmm3, dword ptr [ebp + 0ch]
loc_1066bbdc:
    subss xmm0, xmm1
loc_1066bbe0:
    movaps xmm2, xmm0
loc_1066bbe3:
    push edi
loc_1066bbe4:
    mov edi, dword ptr [ebx + 06ch]
loc_1066bbe7:
    mov eax, ecx
loc_1066bbe9:
    cdq 
loc_1066bbea:
    and edx, 3
loc_1066bbed:
    add eax, edx
loc_1066bbef:
    sar eax, 2
loc_1066bbf2:
    imul eax, dword ptr [esi + edi*4 + 0158h]
loc_1066bbfa:
    mov edx, ecx
loc_1066bbfc:
    and edx, 3
loc_1066bbff:
    add eax, edx
loc_1066bc01:
    mov edx, dword ptr [esi + edi*4 + 0f8h]
loc_1066bc08:
    lea eax, [edx + eax*4]
loc_1066bc0b:
    mov edx, dword ptr [esi + 0364h]
loc_1066bc11:
    lea edi, [edx + 1]
loc_1066bc14:
    mov dword ptr [esi + 0364h], edi
loc_1066bc1a:
    mov edi, dword ptr [esi + 0368h]
loc_1066bc20:
    add edi, edx
loc_1066bc22:
    and edi, 0fffh
loc_1066bc28:
    movss xmm4, dword ptr [edi*4 + RandomTable]
loc_1066bc31:
    mulss xmm4, xmm2
loc_1066bc35:
    addss xmm4, xmm1
loc_1066bc39:
    subss xmm4, dword ptr [eax]
loc_1066bc3d:
    mulss xmm4, xmm3
loc_1066bc41:
    addss xmm4, dword ptr [eax]
loc_1066bc45:
    inc ecx
loc_1066bc46:
    movss dword ptr [eax], xmm4
loc_1066bc4a:
    cmp ecx, dword ptr [esi + 044h]
loc_1066bc4d:
    jl loc_1066bbe4
loc_1066bc4f:
    pop edi
loc_1066bc50:
    pop esi
loc_1066bc51:
    pop ebx
loc_1066bc52:
    pop ebp
loc_1066bc53:
    ret 0ch
ReinitializeScalarEndCap ENDP
END

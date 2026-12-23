.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN FloatOne:DWORD
EXTERN ParticleSystemManager:DWORD
.code
PUBLIC ParticleScreenShakeUpdate
ParticleScreenShakeUpdate PROC
loc_000:
    push ebp
loc_001:
    mov ebp, esp
loc_003:
    mov eax, dword ptr [ebp + 0ch]
loc_006:
    sub esp, 010h
loc_009:
    cmp byte ptr [eax], 0
loc_00c:
    push ebx
loc_00d:
    push esi
loc_00e:
    push edi
loc_00f:
    mov edi, ecx
loc_011:
    je near ptr loc_1ce
loc_017:
    mov esi, dword ptr [ebp + 8]
loc_01a:
    xor ebx, ebx
loc_01c:
    mov dword ptr [ebp - 4], ebx
loc_01f:
    cmp dword ptr [esi + 044h], ebx
loc_022:
    jle near ptr loc_1da
loc_028:
    jmp short loc_030
loc_02a:
    db 08dh, 09bh, 0, 0, 0, 0 ; six-byte alignment nop
loc_030:
    movss xmm0, dword ptr [FloatOne]
loc_038:
    mov eax, ebx
loc_03a:
    cdq 
loc_03b:
    and edx, 3
loc_03e:
    db 08dh, 0ch, 02h ; lea ecx, [edx + eax]
loc_041:
    mov eax, dword ptr [esi + 01a0h]
loc_047:
    sar ecx, 2
loc_04a:
    imul eax, ecx
loc_04d:
    mov edx, ebx
loc_04f:
    mov ebx, dword ptr [esi + 0140h]
loc_055:
    and edx, 3
loc_058:
    add eax, edx
loc_05a:
    movss xmm1, dword ptr [ebx + eax*4]
loc_05f:
    lea ebx, [ebx + eax*4]
loc_062:
    ucomiss xmm1, xmm0
loc_065:
    lahf 
loc_066:
    test ah, 044h
loc_069:
    jnp near ptr loc_1bb
loc_06f:
    movss dword ptr [ebx], xmm0
loc_073:
    mov eax, dword ptr [esi + 0158h]
loc_079:
    mov ebx, dword ptr [esi + 0f8h]
loc_07f:
    imul eax, ecx
loc_082:
    add eax, edx
loc_084:
    movss xmm0, dword ptr [ebx + eax*4]
loc_089:
    lea eax, [ebx + eax*4]
loc_08c:
    movss dword ptr [ebp - 010h], xmm0
loc_091:
    movss xmm0, dword ptr [eax + 010h]
loc_096:
    movss dword ptr [ebp - 0ch], xmm0
loc_09b:
    movss xmm0, dword ptr [eax + 020h]
loc_0a0:
    mov eax, dword ptr [edi + 0bch]
loc_0a6:
    mov ebx, dword ptr [esi + eax*4 + 0158h]
loc_0ad:
    mov eax, dword ptr [esi + eax*4 + 0f8h]
loc_0b4:
    imul ebx, ecx
loc_0b7:
    add ebx, edx
loc_0b9:
    movss dword ptr [ebp - 8], xmm0
loc_0be:
    movss xmm0, dword ptr [eax + ebx*4]
loc_0c3:
    mov eax, dword ptr [edi + 0b8h]
loc_0c9:
    mov ebx, dword ptr [esi + eax*4 + 0158h]
loc_0d0:
    mov eax, dword ptr [esi + eax*4 + 0f8h]
loc_0d7:
    imul ebx, ecx
loc_0da:
    add ebx, edx
loc_0dc:
    movss xmm1, dword ptr [eax + ebx*4]
loc_0e1:
    mov eax, dword ptr [edi + 0b4h]
loc_0e7:
    mov ebx, dword ptr [esi + eax*4 + 0158h]
loc_0ee:
    mov eax, dword ptr [esi + eax*4 + 0f8h]
loc_0f5:
    imul ebx, ecx
loc_0f8:
    mulss xmm0, dword ptr [edi + 0ach]
loc_100:
    mulss xmm1, dword ptr [edi + 0a8h]
loc_108:
    add ebx, edx
loc_10a:
    movss xmm2, dword ptr [eax + ebx*4]
loc_10f:
    mov eax, dword ptr [edi + 0b0h]
loc_115:
    mov ebx, dword ptr [esi + eax*4 + 0158h]
loc_11c:
    mulss xmm2, dword ptr [edi + 0a0h]
loc_124:
    imul ebx, ecx
loc_127:
    mov ecx, dword ptr [esi + eax*4 + 0f8h]
loc_12e:
    mov eax, dword ptr [edi + 0c0h]
loc_134:
    add ebx, edx
loc_136:
    movss xmm3, dword ptr [ecx + ebx*4]
loc_13b:
    mulss xmm3, dword ptr [edi + 0a4h]
loc_143:
    test eax, eax
loc_145:
    js short loc_187
loc_147:
    mov edx, dword ptr [ParticleSystemManager]
loc_14d:
    mov ecx, dword ptr [edx + 013ch]
loc_153:
    mov ebx, dword ptr [ebp - 8]
loc_156:
    mov edx, dword ptr [ecx]
loc_158:
    push eax
loc_159:
    push esi
loc_15a:
    sub esp, 018h
loc_15d:
    movss dword ptr [esp + 014h], xmm2
loc_163:
    movss dword ptr [esp + 010h], xmm1
loc_169:
    movss dword ptr [esp + 0ch], xmm0
loc_16f:
    movq xmm0, qword ptr [ebp - 010h]
loc_174:
    mov eax, esp
loc_176:
    movq qword ptr [eax], xmm0
loc_17a:
    mov dword ptr [eax + 8], ebx
loc_17d:
    mov eax, dword ptr [edx + 0c4h]
loc_183:
    call eax
loc_185:
    jmp short loc_1bb
loc_187:
    mov ecx, dword ptr [ParticleSystemManager]
loc_18d:
    mov ecx, dword ptr [ecx + 013ch]
loc_193:
    mov edx, dword ptr [ecx]
loc_195:
    mov edx, dword ptr [edx + 0c0h]
loc_19b:
    sub esp, 010h
loc_19e:
    movss dword ptr [esp + 0ch], xmm3
loc_1a4:
    movss dword ptr [esp + 8], xmm2
loc_1aa:
    movss dword ptr [esp + 4], xmm1
loc_1b0:
    lea eax, [ebp - 010h]
loc_1b3:
    movss dword ptr [esp], xmm0
loc_1b8:
    push eax
loc_1b9:
    call edx
loc_1bb:
    mov ebx, dword ptr [ebp - 4]
loc_1be:
    inc ebx
loc_1bf:
    mov dword ptr [ebp - 4], ebx
loc_1c2:
    cmp ebx, dword ptr [esi + 044h]
loc_1c5:
    jl near ptr loc_030
loc_1cb:
    mov eax, dword ptr [ebp + 0ch]
loc_1ce:
    mov byte ptr [eax], 0
loc_1d1:
    pop edi
loc_1d2:
    pop esi
loc_1d3:
    pop ebx
loc_1d4:
    mov esp, ebp
loc_1d6:
    pop ebp
loc_1d7:
    ret 8
loc_1da:
    pop edi
loc_1db:
    pop esi
loc_1dc:
    mov byte ptr [eax], bl
loc_1de:
    pop ebx
loc_1df:
    mov esp, ebp
loc_1e1:
    pop ebp
loc_1e2:
    ret 8
ParticleScreenShakeUpdate ENDP
END

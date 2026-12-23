; Reconstructed particle operator at RVA 0x676070.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN vector_vectors:NEAR
EXTERN set_orientation:NEAR
EXTERN basis_quaternion:NEAR
EXTERN quaternion_slerp:NEAR
EXTERN quaternion_matrix:NEAR
EXTERN matrix_vectors:NEAR
EXTERN check_cookie:NEAR
EXTERN security_cookie:DWORD
EXTERN particle_manager:DWORD
EXTERN minus_one:DWORD
EXTERN one:DWORD
.code
PUBLIC particle_676070
particle_676070 PROC
L676070:
    push ebx
L676071:
    mov ebx, esp
L676073:
    sub esp, 8
L676076:
    and esp, 0fffffff0h
L676079:
    add esp, 4
L67607c:
    push ebp
L67607d:
    mov ebp, dword ptr [ebx + 4]
L676080:
    mov dword ptr [esp + 4], ebp
L676084:
    mov ebp, esp
L676086:
    sub esp, 088h
L67608c:
    mov eax, dword ptr [security_cookie]
L676091:
    xor eax, ebp
L676093:
    mov dword ptr [ebp - 4], eax
L676096:
    mov edx, dword ptr [ebx + 8]
L676099:
    push esi
L67609a:
    mov esi, dword ptr [ebx + 010h]
L67609d:
    push edi
L67609e:
    mov edi, ecx
L6760a0:
    mov ecx, dword ptr [edx + 07ch]
L6760a3:
    mov eax, dword ptr [edi + 0104h]
L6760a9:
    dec ecx
L6760aa:
    mov dword ptr [ebp - 04ch], edx
L6760ad:
    cmp eax, ecx
L6760af:
    jl short L6760b3
L6760b1:
    mov eax, ecx
L6760b3:
    xorps xmm4, xmm4
L6760b6:
    lea eax, [eax + eax*4]
L6760b9:
    shl eax, 5
L6760bc:
    add eax, dword ptr [edx + 080h]
L6760c2:
    movq xmm5, qword ptr [eax]
L6760c6:
    mov eax, dword ptr [eax + 8]
L6760c9:
    movq qword ptr [ebp - 048h], xmm5
L6760ce:
    movss xmm7, dword ptr [ebp - 044h]
L6760d3:
    movss xmm6, dword ptr [ebp - 048h]
L6760d8:
    mov dword ptr [ebp - 040h], eax
L6760db:
    movss xmm3, dword ptr [ebp - 040h]
L6760e0:
    movaps xmm0, xmm6
L6760e3:
    subss xmm0, dword ptr [esi]
L6760e7:
    mulss xmm0, xmm0
L6760eb:
    movaps xmm1, xmm7
L6760ee:
    subss xmm1, dword ptr [esi + 4]
L6760f3:
    movaps xmm2, xmm3
L6760f6:
    subss xmm2, dword ptr [esi + 8]
L6760fb:
    mulss xmm1, xmm1
L6760ff:
    mulss xmm2, xmm2
L676103:
    addss xmm1, xmm2
L676107:
    addss xmm1, xmm0
L67610b:
    xorps xmm0, xmm0
L67610e:
    movss xmm0, xmm1
L676112:
    sqrtss xmm0, xmm0
L676116:
    movaps xmmword ptr [ebp - 070h], xmm0
L67611a:
    movss xmm0, dword ptr [ebp - 070h]
L67611f:
    comiss xmm0, dword ptr [edi + 078h]
L676123:
    jbe near ptr L676245
L676129:
    movss dword ptr [esi + 8], xmm3
L67612e:
    mov dword ptr [ebp - 050h], eax
L676131:
    movss dword ptr [esi], xmm6
L676135:
    movss dword ptr [esi + 4], xmm7
L67613a:
    movss xmm2, dword ptr [edi + 07ch]
L67613f:
    mov eax, dword ptr [particle_manager]
L676144:
    movss xmm0, dword ptr [edi + 074h]
L676149:
    addss xmm2, xmm3
L67614d:
    movq qword ptr [ebp - 058h], xmm5
L676152:
    push 1
L676154:
    movss dword ptr [ebp - 050h], xmm2
L676159:
    mov ecx, dword ptr [eax + 013ch]
L67615f:
    lea eax, [ebp - 03ch]
L676162:
    push eax
L676163:
    mov eax, dword ptr [edi + 0100h]
L676169:
    push eax
L67616a:
    mov eax, dword ptr [edi + 010ch]
L676170:
    movaps xmm1, xmm0
L676173:
    mulss xmm0, dword ptr [minus_one]
L67617b:
    mulss xmm1, xmm4
L67617f:
    movss xmm4, dword ptr [ebp - 058h]
L676184:
    push 0
L676186:
    push eax
L676187:
    movaps xmm3, xmm1
L67618a:
    addss xmm4, xmm3
L67618e:
    movss xmm3, dword ptr [ebp - 054h]
L676193:
    lea eax, [ebp - 048h]
L676196:
    addss xmm3, xmm1
L67619a:
    addss xmm0, xmm2
L67619e:
    push eax
L67619f:
    movss dword ptr [ebp - 048h], xmm4
L6761a4:
    movss dword ptr [ebp - 044h], xmm3
L6761a9:
    movss dword ptr [ebp - 040h], xmm0
L6761ae:
    mov edx, dword ptr [ecx]
L6761b0:
    mov edx, dword ptr [edx + 02ch]
L6761b3:
    lea eax, [ebp - 058h]
L6761b6:
    push eax
L6761b7:
    call edx
L6761b9:
    movss xmm0, dword ptr [one]
L6761c1:
    comiss xmm0, dword ptr [ebp - 010h]
L6761c5:
    jbe short L676242
L6761c7:
    movss xmm0, dword ptr [ebp - 024h]
L6761cc:
    lea eax, [ebp - 07ch]
L6761cf:
    push eax
L6761d0:
    movss dword ptr [ebp - 048h], xmm0
L6761d5:
    movss xmm0, dword ptr [ebp - 020h]
L6761da:
    lea ecx, [ebp - 06ch]
L6761dd:
    push ecx
L6761de:
    lea edx, [ebp - 048h]
L6761e1:
    movss dword ptr [ebp - 044h], xmm0
L6761e6:
    movss xmm0, dword ptr [ebp - 01ch]
L6761eb:
    push edx
L6761ec:
    movss dword ptr [ebp - 040h], xmm0
L6761f1:
    call vector_vectors
L6761f6:
    add esp, 0ch
L6761f9:
    lea eax, [ebp - 07ch]
L6761fc:
    push eax
L6761fd:
    mov eax, dword ptr [edi + 0108h]
L676203:
    lea ecx, [ebp - 06ch]
L676206:
    push ecx
L676207:
    mov ecx, dword ptr [ebp - 04ch]
L67620a:
    lea edx, [ebp - 048h]
L67620d:
    push edx
L67620e:
    push eax
L67620f:
    call set_orientation
L676214:
    movss xmm0, dword ptr [edi + 06ch]
L676219:
    xorps xmm4, xmm4
L67621c:
    comiss xmm0, xmm4
L67621f:
    jbe short L676245
L676221:
    lea ecx, [esi + 01ch]
L676224:
    push ecx
L676225:
    lea edx, [ebp - 07ch]
L676228:
    push edx
L676229:
    lea eax, [ebp - 06ch]
L67622c:
    push eax
L67622d:
    lea ecx, [ebp - 048h]
L676230:
    push ecx
L676231:
    call basis_quaternion
L676236:
    mov edx, dword ptr [ebp - 04ch]
L676239:
    fld dword ptr [edx + 034h]
L67623c:
    add esp, 010h
L67623f:
    fstp dword ptr [esi + 02ch]
L676242:
    xorps xmm4, xmm4
L676245:
    movss xmm0, dword ptr [edi + 06ch]
L67624a:
    comiss xmm0, xmm4
L67624d:
    jbe near ptr L676322
L676253:
    movss xmm2, dword ptr [esi + 02ch]
L676258:
    mov eax, dword ptr [ebp - 04ch]
L67625b:
    movaps xmm1, xmm2
L67625e:
    addss xmm1, xmm0
L676262:
    movss xmm0, dword ptr [eax + 034h]
L676267:
    comiss xmm1, xmm0
L67626a:
    jbe near ptr L676322
L676270:
    ucomiss xmm2, xmm1
L676273:
    lahf
L676274:
    test ah, 044h
L676277:
    jp short L67628c
L676279:
    subss xmm0, xmm1
L67627d:
    comiss xmm0, xmm4
L676280:
    jb short L67629d
L676282:
    movss xmm0, dword ptr [one]
L67628a:
    jmp short L6762b2
L67628c:
    subss xmm0, xmm2
L676290:
    subss xmm1, xmm2
L676294:
    divss xmm0, xmm1
L676298:
    comiss xmm4, xmm0
L67629b:
    jbe short L6762a2
L67629d:
    movaps xmm0, xmm4
L6762a0:
    jmp short L6762b2
L6762a2:
    movss xmm1, dword ptr [one]
L6762aa:
    comiss xmm0, xmm1
L6762ad:
    jbe short L6762b2
L6762af:
    movaps xmm0, xmm1
L6762b2:
    lea ecx, [ebp - 05ch]
L6762b5:
    push ecx
L6762b6:
    lea eax, [esi + 0ch]
L6762b9:
    push ecx
L6762ba:
    movss dword ptr [esp], xmm0
L6762bf:
    add esi, 01ch
L6762c2:
    push esi
L6762c3:
    push eax
L6762c4:
    mov dword ptr [ebp - 060h], eax
L6762c7:
    call quaternion_slerp
L6762cc:
    mov eax, dword ptr [ebp - 060h]
L6762cf:
    movq xmm0, qword ptr [ebp - 05ch]
L6762d4:
    movq qword ptr [eax], xmm0
L6762d8:
    movq xmm0, qword ptr [ebp - 054h]
L6762dd:
    movq qword ptr [eax + 8], xmm0
L6762e2:
    mov edi, dword ptr [edi + 0108h]
L6762e8:
    lea edx, [ebp - 034h]
L6762eb:
    push edx
L6762ec:
    lea eax, [ebp - 05ch]
L6762ef:
    push eax
L6762f0:
    call quaternion_matrix
L6762f5:
    lea ecx, [ebp - 06ch]
L6762f8:
    push ecx
L6762f9:
    lea edx, [ebp - 07ch]
L6762fc:
    push edx
L6762fd:
    lea eax, [ebp - 048h]
L676300:
    push eax
L676301:
    lea ecx, [ebp - 034h]
L676304:
    push ecx
L676305:
    call matrix_vectors
L67630a:
    add esp, 028h
L67630d:
    lea edx, [ebp - 06ch]
L676310:
    push edx
L676311:
    lea eax, [ebp - 07ch]
L676314:
    push eax
L676315:
    lea ecx, [ebp - 048h]
L676318:
    push ecx
L676319:
    mov ecx, dword ptr [ebp - 04ch]
L67631c:
    push edi
L67631d:
    call set_orientation
L676322:
    mov ecx, dword ptr [ebp - 4]
L676325:
    pop edi
L676326:
    xor ecx, ebp
L676328:
    pop esi
L676329:
    call check_cookie
L67632e:
    mov esp, ebp
L676330:
    pop ebp
L676331:
    mov esp, ebx
L676333:
    pop ebx
L676334:
    ret 0ch
particle_676070 ENDP
END

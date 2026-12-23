.686p
.xmm
.model flat
OPTION CASEMAP:NONE
.code
PUBLIC movieobjects_weighted_float_sum
movieobjects_weighted_float_sum PROC
L4fc460:
    push ebp
L4fc461:
    mov ebp, esp
L4fc463:
    push ecx
L4fc464:
    xorps xmm0, xmm0
L4fc467:
    mov edx, dword ptr [ebp + 0ch]
L4fc46a:
    push ebx
L4fc46b:
    push esi
L4fc46c:
    mov esi, dword ptr [ebp + 010h]
L4fc46f:
    xor ebx, ebx
L4fc471:
    push edi
L4fc472:
    mov edi, dword ptr [ebp + 8]
L4fc475:
    movss dword ptr [ebp - 4], xmm0
L4fc47a:
    cmp esi, 4
L4fc47d:
    jl short L4fc4ea
L4fc47f:
    lea eax, [edx + 4]
L4fc482:
    lea ecx, [edi + 0ch]
L4fc485:
    sub edi, edx
L4fc487:
    lea edx, [esi - 4]
L4fc48a:
    shr edx, 2
L4fc48d:
    inc edx
L4fc48e:
    lea ebx, [edx*4]
L4fc495:
    jmp short L4fc4a0
L4fc497:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h
L4fc49e:
    mov edi, edi
L4fc4a0:
    movss xmm1, dword ptr [eax - 4]
L4fc4a5:
    mulss xmm1, dword ptr [ecx - 0ch]
L4fc4aa:
    addss xmm1, xmm0
L4fc4ae:
    db 0f3h, 00fh, 010h, 004h, 007h
L4fc4b3:
    mulss xmm0, dword ptr [eax]
L4fc4b7:
    addss xmm1, xmm0
L4fc4bb:
    movss xmm0, dword ptr [eax + 4]
L4fc4c0:
    mulss xmm0, dword ptr [ecx - 4]
L4fc4c5:
    addss xmm1, xmm0
L4fc4c9:
    movss xmm0, dword ptr [eax + 8]
L4fc4ce:
    mulss xmm0, dword ptr [ecx]
L4fc4d2:
    add eax, 010h
L4fc4d5:
    add ecx, 010h
L4fc4d8:
    dec edx
L4fc4d9:
    addss xmm0, xmm1
L4fc4dd:
    jne short L4fc4a0
L4fc4df:
    mov edx, dword ptr [ebp + 0ch]
L4fc4e2:
    mov edi, dword ptr [ebp + 8]
L4fc4e5:
    movss dword ptr [ebp - 4], xmm0
L4fc4ea:
    cmp ebx, esi
L4fc4ec:
    jge short L4fc518
L4fc4ee:
    mov ecx, edi
L4fc4f0:
    sub ecx, edx
L4fc4f2:
    lea eax, [edx + ebx*4]
L4fc4f5:
    sub esi, ebx
L4fc4f7:
    jmp short L4fc500
L4fc4f9:
    db 08dh, 0a4h, 024h, 000h, 000h, 000h, 000h
L4fc500:
    db 0f3h, 00fh, 010h, 00ch, 008h
L4fc505:
    mulss xmm1, dword ptr [eax]
L4fc509:
    add eax, 4
L4fc50c:
    dec esi
L4fc50d:
    addss xmm0, xmm1
L4fc511:
    movss dword ptr [ebp - 4], xmm0
L4fc516:
    jne short L4fc500
L4fc518:
    fld dword ptr [ebp - 4]
L4fc51b:
    pop edi
L4fc51c:
    pop esi
L4fc51d:
    pop ebx
L4fc51e:
    mov esp, ebp
L4fc520:
    pop ebp
L4fc521:
    ret 
movieobjects_weighted_float_sum ENDP
END

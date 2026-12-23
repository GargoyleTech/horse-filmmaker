.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?RoundSecondsToTMS@DmeTime_t@@CAHN@Z:NEAR
EXTERN __real@38d1b717:DWORD
.code
PUBLIC movieobjects_weighted_dmetime_sum
movieobjects_weighted_dmetime_sum PROC
L4fc8f0:
    push ebp
L4fc8f1:
    mov ebp, esp
L4fc8f3:
    xorps xmm1, xmm1
L4fc8f6:
    mov edx, dword ptr [ebp + 010h]
L4fc8f9:
    movss xmm0, dword ptr [__real@38d1b717]
L4fc901:
    push ebx
L4fc902:
    push esi
L4fc903:
    mov esi, dword ptr [ebp + 014h]
L4fc906:
    xor ebx, ebx
L4fc908:
    push edi
L4fc909:
    mov edi, dword ptr [ebp + 0ch]
L4fc90c:
    cmp esi, 4
L4fc90f:
    jl near ptr L4fc9a1
L4fc915:
    lea eax, [edx + 4]
L4fc918:
    lea ecx, [edi + 0ch]
L4fc91b:
    sub edi, edx
L4fc91d:
    lea edx, [esi - 4]
L4fc920:
    shr edx, 2
L4fc923:
    inc edx
L4fc924:
    lea ebx, [edx*4]
L4fc92b:
    jmp short L4fc930
L4fc92d:
    db 08dh, 049h, 000h
L4fc930:
    movd xmm2, dword ptr [ecx - 0ch]
L4fc935:
    cvtdq2ps xmm2, xmm2
L4fc938:
    mulss xmm2, xmm0
L4fc93c:
    mulss xmm2, dword ptr [eax - 4]
L4fc941:
    cvtss2sd xmm2, xmm2
L4fc945:
    addsd xmm2, xmm1
L4fc949:
    db 066h, 00fh, 06eh, 00ch, 007h
L4fc94e:
    cvtdq2ps xmm1, xmm1
L4fc951:
    mulss xmm1, xmm0
L4fc955:
    mulss xmm1, dword ptr [eax]
L4fc959:
    cvtss2sd xmm1, xmm1
L4fc95d:
    addsd xmm2, xmm1
L4fc961:
    movd xmm1, dword ptr [ecx - 4]
L4fc966:
    cvtdq2ps xmm1, xmm1
L4fc969:
    mulss xmm1, xmm0
L4fc96d:
    mulss xmm1, dword ptr [eax + 4]
L4fc972:
    cvtss2sd xmm1, xmm1
L4fc976:
    addsd xmm2, xmm1
L4fc97a:
    movd xmm1, dword ptr [ecx]
L4fc97e:
    cvtdq2ps xmm1, xmm1
L4fc981:
    mulss xmm1, xmm0
L4fc985:
    mulss xmm1, dword ptr [eax + 8]
L4fc98a:
    add eax, 010h
L4fc98d:
    add ecx, 010h
L4fc990:
    dec edx
L4fc991:
    cvtss2sd xmm1, xmm1
L4fc995:
    addsd xmm1, xmm2
L4fc999:
    jne short L4fc930
L4fc99b:
    mov edx, dword ptr [ebp + 010h]
L4fc99e:
    mov edi, dword ptr [ebp + 0ch]
L4fc9a1:
    cmp ebx, esi
L4fc9a3:
    jge short L4fc9ce
L4fc9a5:
    mov ecx, edi
L4fc9a7:
    sub ecx, edx
L4fc9a9:
    lea eax, [edx + ebx*4]
L4fc9ac:
    sub esi, ebx
L4fc9ae:
    mov edi, edi
L4fc9b0:
    db 066h, 00fh, 06eh, 014h, 008h
L4fc9b5:
    cvtdq2ps xmm2, xmm2
L4fc9b8:
    mulss xmm2, xmm0
L4fc9bc:
    mulss xmm2, dword ptr [eax]
L4fc9c0:
    add eax, 4
L4fc9c3:
    dec esi
L4fc9c4:
    cvtss2sd xmm2, xmm2
L4fc9c8:
    addsd xmm1, xmm2
L4fc9cc:
    jne short L4fc9b0
L4fc9ce:
    sub esp, 8
L4fc9d1:
    movsd qword ptr [esp], xmm1
L4fc9d6:
    call ?RoundSecondsToTMS@DmeTime_t@@CAHN@Z
L4fc9db:
    mov ecx, dword ptr [ebp + 8]
L4fc9de:
    add esp, 8
L4fc9e1:
    pop edi
L4fc9e2:
    pop esi
L4fc9e3:
    mov dword ptr [ecx], eax
L4fc9e5:
    mov eax, ecx
L4fc9e7:
    pop ebx
L4fc9e8:
    pop ebp
L4fc9e9:
    ret 
movieobjects_weighted_dmetime_sum ENDP
END

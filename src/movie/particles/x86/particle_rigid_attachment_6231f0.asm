; C_INIT_SetRigidAttachment initializer, SFM x86.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN GetControlPointTransform:NEAR
EXTERN MatrixInvert:NEAR
EXTERN VectorTransform:NEAR
EXTERN CheckCookie:NEAR
EXTERN SecurityCookie:DWORD
.code
PUBLIC RigidAttachmentInit
RigidAttachmentInit PROC
    push ebp
    mov ebp, esp
    sub esp, 07ch
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push ebx
    push esi
    mov esi, dword ptr [ebp + 8]
    mov eax, ecx
    cmp byte ptr [eax + 074h], 0
    push edi
    mov edi, dword ptr [ebp + 0ch]
    je NEAR PTR L_106232e8
    mov edx, dword ptr [eax + 070h]
    lea ecx, [ebp - 034h]
    push ecx
    push edx
    mov ecx, esi
    call GetControlPointTransform
    lea eax, [ebp - 064h]
    push eax
    lea ecx, [ebp - 034h]
    push ecx
    call MatrixInvert
    add esp, 8
    cmp dword ptr [ebp + 010h], 0
    je NEAR PTR L_1062338c
    mov edi, edi
L_10623240:
    mov ebx, dword ptr [esi + 0f8h]
    mov eax, edi
    cdq 
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 0158h]
    sar eax, 2
    imul edx, eax
    dec dword ptr [ebp + 010h]
    mov ecx, edi
    and ecx, 3
    add edx, ecx
    movss xmm0, dword ptr [ebx + edx*4]
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 0160h]
    imul ebx, eax
    mov eax, dword ptr [esi + 0100h]
    movss dword ptr [ebp - 070h], xmm0
    movss xmm0, dword ptr [edx + 010h]
    add ebx, ecx
    movss dword ptr [ebp - 06ch], xmm0
    movss xmm0, dword ptr [edx + 020h]
    lea ecx, [ebp - 07ch]
    push ecx
    lea edx, [ebp - 064h]
    lea ebx, [eax + ebx*4]
    push edx
    lea eax, [ebp - 070h]
    push eax
    movss dword ptr [ebp - 068h], xmm0
    call VectorTransform
    movss xmm0, dword ptr [ebp - 07ch]
    movss dword ptr [ebx], xmm0
    movss xmm0, dword ptr [ebp - 078h]
    add esp, 0ch
    movss dword ptr [ebx + 010h], xmm0
    movss xmm0, dword ptr [ebp - 074h]
    inc edi
    cmp dword ptr [ebp + 010h], 0
    movss dword ptr [ebx + 020h], xmm0
    jne NEAR PTR L_10623240
    pop edi
    pop esi
    pop ebx
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 014h
L_106232e8:
    mov ecx, dword ptr [esi + 07ch]
    mov eax, dword ptr [eax + 070h]
    dec ecx
    cmp eax, ecx
    jl SHORT L_106232f5
    mov eax, ecx
L_106232f5:
    lea eax, [eax + eax*4]
    shl eax, 5
    add eax, dword ptr [esi + 080h]
    cmp dword ptr [ebp + 010h], 0
    mov ecx, dword ptr [eax + 8]
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 070h], xmm0
    mov dword ptr [ebp - 068h], ecx
    je SHORT L_1062338c
    movss xmm4, dword ptr [ebp - 068h]
    movss xmm5, dword ptr [ebp - 06ch]
    movss xmm6, dword ptr [ebp - 070h]
L_10623325:
    mov ebx, dword ptr [esi + 0f8h]
    mov eax, edi
    cdq 
    and edx, 3
    add eax, edx
    mov edx, dword ptr [esi + 0158h]
    sar eax, 2
    dec dword ptr [ebp + 010h]
    imul edx, eax
    mov ecx, edi
    and ecx, 3
    add edx, ecx
    lea edx, [ebx + edx*4]
    mov ebx, dword ptr [esi + 0160h]
    imul ebx, eax
    mov eax, dword ptr [esi + 0100h]
    add ebx, ecx
    lea eax, [eax + ebx*4]
    movaps xmm0, xmm6
    addss xmm0, dword ptr [edx]
    movaps xmm1, xmm5
    addss xmm1, dword ptr [edx + 010h]
    movaps xmm2, xmm4
    addss xmm2, dword ptr [edx + 020h]
    inc edi
    cmp dword ptr [ebp + 010h], 0
    movss dword ptr [eax], xmm0
    movss dword ptr [eax + 010h], xmm1
    movss dword ptr [eax + 020h], xmm2
    jne SHORT L_10623325
L_1062338c:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 014h
RigidAttachmentInit ENDP
END

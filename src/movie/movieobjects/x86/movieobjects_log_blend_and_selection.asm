; Cross-fade interpolation and clip-stack conversion of selected log times.
.686p
.xmm
.model flat
option casemap:none

EXTERN ClipTimeToChild:PROC
EXTERN GetFloatSample:PROC
EXTERN GetQuaternionSample:PROC
EXTERN QuaternionSlerp:PROC
EXTERN SetQuaternionKey:PROC
EXTERN SetFloatKey:PROC
EXTERN StackTimeToChild:PROC

.code

PUBLIC BlendQuaternionLog
BlendQuaternionLog PROC
    push     ebx
    mov      ebx, esp
    sub      esp, 8
    and      esp, 0fffffff0h
    add      esp, 4
    push     ebp
    mov      ebp, dword ptr [ebx + 4]
    mov      dword ptr [esp + 4], ebp
    mov      ebp, esp
    mov      ecx, dword ptr [ebx + 8]
    sub      esp, 28h
    push     esi
    push     edi
    test     ecx, ecx
    je       near ptr BlendQuaternionLog_branch_f5
    cmp      dword ptr [ebx + 0ch], 0
    je       near ptr BlendQuaternionLog_branch_f5
    cmp      dword ptr [ebx + 10h], 0
    je       near ptr BlendQuaternionLog_branch_f5
    cmp      dword ptr [ebx + 14h], 0
    je       near ptr BlendQuaternionLog_branch_f5
    cmp      dword ptr [ebx + 18h], 0
    je       near ptr BlendQuaternionLog_branch_f5
    cmp      dword ptr [ebx + 1ch], 0
    je       near ptr BlendQuaternionLog_branch_f5
    mov      eax, dword ptr [ecx]
    mov      edx, dword ptr [eax + 0b8h]
    call     edx
    mov      eax, dword ptr [ebx + 20h]
    xor      edi, edi
    cmp      dword ptr [eax + 0ch], edi
    jle      near ptr BlendQuaternionLog_branch_f5
BlendQuaternionLog_branch_70:
    mov      ecx, dword ptr [ebx + 20h]
    mov      edx, dword ptr [ecx]
    mov      esi, dword ptr [edx + edi*4]
    mov      ecx, dword ptr [ebx + 0ch]
    push     0
    push     esi
    lea      eax, [ebp - 0ch]
    push     eax
    call     ClipTimeToChild
    mov      ecx, dword ptr [eax]
    push     0
    push     esi
    lea      edx, [ebp - 10h]
    mov      dword ptr [ebp - 8], ecx
    mov      ecx, dword ptr [ebx + 14h]
    push     edx
    call     ClipTimeToChild
    mov      eax, dword ptr [eax]
    mov      ecx, dword ptr [ebx + 1ch]
    push     esi
    mov      dword ptr [ebp - 4], eax
    call     GetFloatSample
    movss    xmm0, dword ptr [eax]
    mov      edx, dword ptr [ebp - 4]
    lea      ecx, [ebp - 20h]
    push     ecx
    push     ecx
    mov      ecx, dword ptr [ebx + 18h]
    movss    dword ptr [esp], xmm0
    push     edx
    call     GetQuaternionSample
    mov      ecx, dword ptr [ebx + 10h]
    push     eax
    mov      eax, dword ptr [ebp - 8]
    push     eax
    call     GetQuaternionSample
    push     eax
    call     QuaternionSlerp
    add      esp, 10h
    push     0
    lea      ecx, [ebp - 20h]
    push     ecx
    mov      ecx, dword ptr [ebx + 8]
    push     esi
    call     SetQuaternionKey
    mov      edx, dword ptr [ebx + 20h]
    inc      edi
    cmp      edi, dword ptr [edx + 0ch]
    jl       near ptr BlendQuaternionLog_branch_70
BlendQuaternionLog_branch_f5:
    pop      edi
    pop      esi
    mov      esp, ebp
    pop      ebp
    mov      esp, ebx
    pop      ebx
    ret
BlendQuaternionLog ENDP

PUBLIC BlendFloatLog
BlendFloatLog PROC
    push     ebp
    mov      ebp, esp
    mov      ecx, dword ptr [ebp + 8]
    sub      esp, 1ch
    test     ecx, ecx
    je       near ptr BlendFloatLog_branch_f4
    cmp      dword ptr [ebp + 0ch], 0
    je       near ptr BlendFloatLog_branch_f4
    cmp      dword ptr [ebp + 10h], 0
    je       near ptr BlendFloatLog_branch_f4
    cmp      dword ptr [ebp + 14h], 0
    je       near ptr BlendFloatLog_branch_f4
    cmp      dword ptr [ebp + 18h], 0
    je       near ptr BlendFloatLog_branch_f4
    cmp      dword ptr [ebp + 1ch], 0
    je       near ptr BlendFloatLog_branch_f4
    mov      eax, dword ptr [ecx]
    mov      edx, dword ptr [eax + 0b8h]
    push     ebx
    push     edi
    call     edx
    mov      ebx, dword ptr [ebp + 20h]
    xor      edi, edi
    cmp      dword ptr [ebx + 0ch], edi
    jle      near ptr BlendFloatLog_branch_f2
    push     esi
    mov      edi, edi
BlendFloatLog_branch_60:
    mov      eax, dword ptr [ebx]
    mov      esi, dword ptr [eax + edi*4]
    push     0
    push     esi
    lea      ecx, [ebp - 18h]
    push     ecx
    mov      ecx, dword ptr [ebp + 0ch]
    call     ClipTimeToChild
    mov      edx, dword ptr [eax]
    mov      ecx, dword ptr [ebp + 14h]
    push     0
    push     esi
    lea      eax, [ebp - 1ch]
    push     eax
    mov      dword ptr [ebp - 4], edx
    call     ClipTimeToChild
    mov      ecx, dword ptr [eax]
    mov      edx, dword ptr [ebp - 4]
    mov      dword ptr [ebp - 8], ecx
    mov      ecx, dword ptr [ebp + 10h]
    push     edx
    call     GetFloatSample
    movss    xmm0, dword ptr [eax]
    mov      eax, dword ptr [ebp - 8]
    mov      ecx, dword ptr [ebp + 18h]
    push     eax
    movss    dword ptr [ebp - 10h], xmm0
    call     GetFloatSample
    movss    xmm0, dword ptr [eax]
    mov      ecx, dword ptr [ebp + 1ch]
    push     esi
    movss    dword ptr [ebp - 0ch], xmm0
    call     GetFloatSample
    movss    xmm0, dword ptr [ebp - 0ch]
    subss    xmm0, dword ptr [ebp - 10h]
    mulss    xmm0, dword ptr [eax]
    addss    xmm0, dword ptr [ebp - 10h]
    push     0
    lea      ecx, [ebp - 14h]
    push     ecx
    mov      ecx, dword ptr [ebp + 8]
    push     esi
    movss    dword ptr [ebp - 14h], xmm0
    call     SetFloatKey
    inc      edi
    cmp      edi, dword ptr [ebx + 0ch]
    jl       near ptr BlendFloatLog_branch_60
    pop      esi
BlendFloatLog_branch_f2:
    pop      edi
    pop      ebx
BlendFloatLog_branch_f4:
    mov      esp, ebp
    pop      ebp
    ret
BlendFloatLog ENDP

PUBLIC ClipStackSelectionToChild
ClipStackSelectionToChild PROC
    push     ebp
    mov      ebp, esp
    push     ebx
    mov      bl, byte ptr [ebp + 0ch]
    push     esi
    mov      esi, dword ptr [ebp + 8]
    mov      eax, 80000001h
    push     edi
    mov      edi, ecx
    cmp      dword ptr [esi], eax
    je       short ClipStackSelectionToChild_branch_55
    cmp      dword ptr [esi + 4], eax
    je       short ClipStackSelectionToChild_branch_55
    mov      eax, dword ptr [esi]
    push     0
    push     eax
    lea      ecx, [ebp + 0ch]
    push     ecx
    mov      ecx, edi
    call     StackTimeToChild
    mov      edx, dword ptr [eax]
    mov      eax, dword ptr [esi + 4]
    push     0
    push     eax
    lea      ecx, [ebp + 0ch]
    push     ecx
    mov      ecx, edi
    mov      dword ptr [esi], edx
    call     StackTimeToChild
    mov      eax, dword ptr [eax]
    mov      dword ptr [esi + 4], eax
    test     bl, bl
    je       short ClipStackSelectionToChild_branch_5a
    mov      ecx, dword ptr [esi]
    cmp      ecx, eax
    jne      short ClipStackSelectionToChild_branch_5a
    dec      ecx
    mov      dword ptr [esi], ecx
    jmp      short ClipStackSelectionToChild_branch_5a
ClipStackSelectionToChild_branch_55:
    mov      dword ptr [esi + 4], eax
    mov      dword ptr [esi], eax
ClipStackSelectionToChild_branch_5a:
    mov      eax, 7fffffffh
    cmp      dword ptr [esi + 0ch], eax
    je       short ClipStackSelectionToChild_branch_a8
    cmp      dword ptr [esi + 8], eax
    je       short ClipStackSelectionToChild_branch_a8
    mov      edx, dword ptr [esi + 0ch]
    push     0
    push     edx
    lea      eax, [ebp + 0ch]
    push     eax
    mov      ecx, edi
    call     StackTimeToChild
    mov      ecx, dword ptr [eax]
    mov      edx, dword ptr [esi + 8]
    push     0
    push     edx
    lea      eax, [ebp + 0ch]
    mov      dword ptr [esi + 0ch], ecx
    push     eax
    mov      ecx, edi
    call     StackTimeToChild
    mov      eax, dword ptr [eax]
    mov      dword ptr [esi + 8], eax
    test     bl, bl
    je       short ClipStackSelectionToChild_branch_ae
    cmp      dword ptr [esi + 0ch], eax
    jne      short ClipStackSelectionToChild_branch_ae
    dec      dword ptr [esi + 8]
    pop      edi
    pop      esi
    pop      ebx
    pop      ebp
    ret      8
ClipStackSelectionToChild_branch_a8:
    mov      dword ptr [esi + 8], eax
    mov      dword ptr [esi + 0ch], eax
ClipStackSelectionToChild_branch_ae:
    pop      edi
    pop      esi
    pop      ebx
    pop      ebp
    ret      8
ClipStackSelectionToChild ENDP

END

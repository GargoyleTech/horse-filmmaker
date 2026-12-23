; CDmeTimeFrame conversions for all four boundaries of TimeSelection_t.
.686p
.xmm
.model flat
option casemap:none

EXTERN MultiplyTime:PROC
EXTERN DivideTime:PROC

.code

PUBLIC SelectionToChild
SelectionToChild PROC
    push     ebp
    mov      ebp, esp
    push     ecx
    push     ebx
    mov      bl, byte ptr [ebp + 0ch]
    push     esi
    push     edi
    mov      edi, dword ptr [ebp + 8]
    mov      eax, dword ptr [edi]
    mov      esi, ecx
    mov      ecx, 80000001h
    cmp      eax, ecx
    je       short SelectionToChild_infinite_left
    cmp      dword ptr [edi + 4], ecx
    je       short SelectionToChild_infinite_left
    sub      eax, dword ptr [esi + 5ch]
    mov      ecx, dword ptr [esi + 6ch]
    movss    xmm0, dword ptr [esi + 74h]
    add      ecx, eax
    push     ecx
    mov      dword ptr [ebp + 8], eax
    lea      eax, [ebp - 4]
    mov      dword ptr [ebp + 0ch], ecx
    movss    dword ptr [esp], xmm0
    push     eax
    lea      ecx, [ebp + 0ch]
    call     MultiplyTime
    mov      ecx, dword ptr [ebp + 0ch]
    mov      eax, dword ptr [edi + 4]
    mov      dword ptr [edi], ecx
    sub      eax, dword ptr [esi + 5ch]
    mov      ecx, dword ptr [esi + 6ch]
    movss    xmm0, dword ptr [esi + 74h]
    add      ecx, eax
    push     ecx
    lea      edx, [ebp - 4]
    mov      dword ptr [ebp + 0ch], ecx
    movss    dword ptr [esp], xmm0
    push     edx
    lea      ecx, [ebp + 0ch]
    mov      dword ptr [ebp + 8], eax
    call     MultiplyTime
    mov      eax, dword ptr [ebp + 0ch]
    mov      dword ptr [edi + 4], eax
    test     bl, bl
    je       short SelectionToChild_convert_right
    mov      ecx, dword ptr [edi]
    cmp      ecx, eax
    jne      short SelectionToChild_convert_right
    dec      ecx
    jmp      short SelectionToChild_store_left
SelectionToChild_infinite_left:
    mov      dword ptr [edi + 4], ecx
SelectionToChild_store_left:
    mov      dword ptr [edi], ecx
SelectionToChild_convert_right:
    mov      eax, dword ptr [edi + 0ch]
    mov      ecx, 7fffffffh
    cmp      eax, ecx
    je       short SelectionToChild_infinite_right
    cmp      dword ptr [edi + 8], ecx
    je       short SelectionToChild_infinite_right
    sub      eax, dword ptr [esi + 5ch]
    mov      ecx, dword ptr [esi + 6ch]
    movss    xmm0, dword ptr [esi + 74h]
    add      ecx, eax
    push     ecx
    mov      dword ptr [ebp + 8], eax
    lea      eax, [ebp - 4]
    mov      dword ptr [ebp + 0ch], ecx
    movss    dword ptr [esp], xmm0
    push     eax
    lea      ecx, [ebp + 0ch]
    call     MultiplyTime
    mov      ecx, dword ptr [ebp + 0ch]
    mov      eax, dword ptr [edi + 8]
    mov      dword ptr [edi + 0ch], ecx
    sub      eax, dword ptr [esi + 5ch]
    mov      ecx, dword ptr [esi + 6ch]
    movss    xmm0, dword ptr [esi + 74h]
    add      ecx, eax
    push     ecx
    lea      edx, [ebp - 4]
    mov      dword ptr [ebp + 0ch], ecx
    movss    dword ptr [esp], xmm0
    push     edx
    lea      ecx, [ebp + 0ch]
    mov      dword ptr [ebp + 8], eax
    call     MultiplyTime
    mov      eax, dword ptr [ebp + 0ch]
    mov      dword ptr [edi + 8], eax
    test     bl, bl
    je       short SelectionToChild_done
    cmp      dword ptr [edi + 0ch], eax
    jne      short SelectionToChild_done
    dec      dword ptr [edi + 8]
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
SelectionToChild_infinite_right:
    mov      dword ptr [edi + 8], ecx
    mov      dword ptr [edi + 0ch], ecx
SelectionToChild_done:
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
SelectionToChild ENDP

PUBLIC SelectionFromChild
SelectionFromChild PROC
    push     ebp
    mov      ebp, esp
    push     ecx
    push     ebx
    mov      bl, byte ptr [ebp + 0ch]
    push     esi
    push     edi
    mov      edi, dword ptr [ebp + 8]
    mov      eax, dword ptr [edi]
    mov      esi, ecx
    mov      ecx, 80000001h
    cmp      eax, ecx
    je       short SelectionFromChild_infinite_left
    cmp      dword ptr [edi + 4], ecx
    je       short SelectionFromChild_infinite_left
    movss    xmm0, dword ptr [esi + 74h]
    push     ecx
    mov      dword ptr [ebp + 8], eax
    mov      dword ptr [ebp + 0ch], eax
    lea      eax, [ebp - 4]
    movss    dword ptr [esp], xmm0
    push     eax
    lea      ecx, [ebp + 0ch]
    call     DivideTime
    mov      eax, dword ptr [ebp + 0ch]
    sub      eax, dword ptr [esi + 6ch]
    mov      ecx, dword ptr [esi + 5ch]
    add      ecx, eax
    mov      eax, dword ptr [edi + 4]
    push     ecx
    mov      dword ptr [edi], ecx
    movss    xmm0, dword ptr [esi + 74h]
    lea      ecx, [ebp - 4]
    movss    dword ptr [esp], xmm0
    push     ecx
    lea      ecx, [ebp + 0ch]
    mov      dword ptr [ebp + 8], eax
    mov      dword ptr [ebp + 0ch], eax
    call     DivideTime
    mov      eax, dword ptr [ebp + 0ch]
    sub      eax, dword ptr [esi + 6ch]
    add      eax, dword ptr [esi + 5ch]
    mov      dword ptr [edi + 4], eax
    test     bl, bl
    je       short SelectionFromChild_convert_right
    mov      ecx, dword ptr [edi]
    cmp      ecx, eax
    jne      short SelectionFromChild_convert_right
    dec      ecx
    jmp      short SelectionFromChild_store_left
SelectionFromChild_infinite_left:
    mov      dword ptr [edi + 4], ecx
SelectionFromChild_store_left:
    mov      dword ptr [edi], ecx
SelectionFromChild_convert_right:
    mov      eax, dword ptr [edi + 0ch]
    mov      ecx, 7fffffffh
    cmp      eax, ecx
    je       short SelectionFromChild_infinite_right
    cmp      dword ptr [edi + 8], ecx
    je       short SelectionFromChild_infinite_right
    movss    xmm0, dword ptr [esi + 74h]
    push     ecx
    lea      edx, [ebp - 4]
    movss    dword ptr [esp], xmm0
    push     edx
    lea      ecx, [ebp + 0ch]
    mov      dword ptr [ebp + 8], eax
    mov      dword ptr [ebp + 0ch], eax
    call     DivideTime
    mov      eax, dword ptr [ebp + 0ch]
    sub      eax, dword ptr [esi + 6ch]
    mov      ecx, dword ptr [esi + 5ch]
    add      ecx, eax
    mov      eax, dword ptr [edi + 8]
    push     ecx
    mov      dword ptr [edi + 0ch], ecx
    movss    xmm0, dword ptr [esi + 74h]
    mov      dword ptr [ebp + 8], eax
    mov      dword ptr [ebp + 0ch], eax
    lea      eax, [ebp - 4]
    movss    dword ptr [esp], xmm0
    push     eax
    lea      ecx, [ebp + 0ch]
    call     DivideTime
    mov      eax, dword ptr [ebp + 0ch]
    sub      eax, dword ptr [esi + 6ch]
    mov      esi, dword ptr [esi + 5ch]
    add      eax, esi
    mov      dword ptr [edi + 8], eax
    test     bl, bl
    je       short SelectionFromChild_done
    cmp      dword ptr [edi + 0ch], eax
    jne      short SelectionFromChild_done
    dec      dword ptr [edi + 8]
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
SelectionFromChild_infinite_right:
    mov      dword ptr [edi + 8], ecx
    mov      dword ptr [edi + 0ch], ecx
SelectionFromChild_done:
    pop      edi
    pop      esi
    pop      ebx
    mov      esp, ebp
    pop      ebp
    ret      8
SelectionFromChild ENDP

END

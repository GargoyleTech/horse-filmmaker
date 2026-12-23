.686p
.model flat
OPTION CASEMAP:NONE
EXTERN BuildClipStack:NEAR, ToChildMediaTime:NEAR, SetCurrentTime:NEAR, PurgeVector:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC operate_channels
operate_channels PROC
    push ebp
    mov ebp, esp
    sub esp, 038h
    mov eax, dword ptr [ebp + 8]
    mov eax, dword ptr [eax + 0ch]
    push ebx
    push edi
    xor ebx, ebx
    xor edi, edi
    mov dword ptr [ebp - 8], eax
    cmp eax, ebx
    jle L103f82ae
    push esi
    mov edi, edi
L103f8210:
    mov ecx, dword ptr [ebp + 8]
    mov edx, dword ptr [ecx]
    mov esi, dword ptr [edx + edi*4]
    cmp esi, ebx
    je L103f82a3
    mov ecx, dword ptr [ebp + 014h]
    mov eax, 080000000h
    mov dword ptr [ebp - 024h], eax
    mov dword ptr [ebp - 020h], eax
    mov dword ptr [ebp - 01ch], eax
    mov eax, dword ptr [ebp + 010h]
    push eax
    push ecx
    lea edx, [ebp - 038h]
    push edx
    mov ecx, esi
    mov dword ptr [ebp - 038h], ebx
    mov dword ptr [ebp - 034h], ebx
    mov dword ptr [ebp - 030h], ebx
    mov dword ptr [ebp - 02ch], ebx
    mov dword ptr [ebp - 028h], ebx
    mov word ptr [ebp - 010h], 0100h
    call BuildClipStack
    mov eax, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [eax + 034h]
    push 1
    push ecx
    lea edx, [ebp - 4]
    push edx
    lea ecx, [ebp - 038h]
    call ToChildMediaTime
    mov eax, dword ptr [ebp - 4]
    push eax
    mov ecx, esi
    call SetCurrentTime
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 8]
    mov ecx, esi
    call eax
    lea ecx, [ebp - 038h]
    call PurgeVector
    cmp dword ptr [ebp - 030h], ebx
    jl L103f82a3
    mov eax, dword ptr [ebp - 038h]
    cmp eax, ebx
    je L103f82a3
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L103f82a3:
    inc edi
    cmp edi, dword ptr [ebp - 8]
    jl L103f8210
    pop esi
L103f82ae:
    pop edi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 
operate_channels ENDP
END

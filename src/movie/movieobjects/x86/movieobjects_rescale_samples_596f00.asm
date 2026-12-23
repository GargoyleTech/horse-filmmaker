.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ref_17ee80:NEAR
EXTERN ref_262f50:NEAR
EXTERN ref_38cd00:NEAR
EXTERN ref_5167b0:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC RescaleSamples
RescaleSamples PROC
    push ebp
    mov ebp, esp
    sub esp, 01ch
    push ebx
    push esi
    push edi
    mov ebx, ecx
    mov edi, dword ptr [ebx + 074h]
    xor esi, esi
    push edi
    push esi
    lea ecx, [ebp - 01ch]
    mov dword ptr [ebp - 4], edi
    mov dword ptr [ebp - 01ch], esi
    mov dword ptr [ebp - 018h], esi
    mov dword ptr [ebp - 014h], esi
    mov dword ptr [ebp - 0ch], esi
    mov dword ptr [ebp - 010h], esi
    call ref_17ee80
    cmp edi, esi
    jle SHORT L_596f62
L_596f30:
    mov ecx, dword ptr [ebp + 0ch]
    mov eax, dword ptr [ebx + 068h]
    mov edx, dword ptr [ebp + 8]
    mov eax, dword ptr [eax + esi*4]
    push ecx
    lea edi, [esi*4]
    push edx
    push eax
    lea ecx, [ebp - 8]
    push ecx
    call ref_262f50
    mov edx, dword ptr [eax]
    mov eax, dword ptr [ebp - 01ch]
    inc esi
    add esp, 010h
    db 089h, 014h, 007h
    cmp esi, dword ptr [ebp - 4]
    jl SHORT L_596f30
    xor esi, esi
L_596f62:
    mov ecx, dword ptr [ebp - 010h]
    mov edi, dword ptr [ebp - 01ch]
    push ecx
    push edi
    lea ecx, [ebx + 068h]
    call ref_38cd00
    push -1
    push esi
    mov ecx, ebx
    call ref_5167b0
    cmp dword ptr [ebp - 014h], esi
    jl SHORT L_596f95
    cmp edi, esi
    je SHORT L_596f95
    mov edx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [edx]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 014h]
    push edi
    call edx
L_596f95:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 8
RescaleSamples ENDP
END


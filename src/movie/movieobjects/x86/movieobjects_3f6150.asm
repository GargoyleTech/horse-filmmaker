.686p
.model flat
OPTION CASEMAP:NONE
EXTERN ref_f21548:DWORD
EXTERN ref_4c5870:NEAR
EXTERN ref_802a0:NEAR
EXTERN ref_aa55f8:DWORD
EXTERN ref_35dd50:NEAR
EXTERN ref_3614f0:NEAR
EXTERN ref_372db0:NEAR
EXTERN ref_aa55e4:DWORD
EXTERN ref_36d270:NEAR
EXTERN ref_a0e353:NEAR
.code
PUBLIC set_control_from_world_dag
set_control_from_world_dag PROC
    push ebp
    mov ebp, esp
    sub esp, 054h
    mov eax, dword ptr [ref_f21548]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov ecx, dword ptr [ebp + 0ch]
    push esi
    mov esi, dword ptr [ebp + 8]
    lea eax, [ebp - 034h]
    push eax
    call ref_4c5870
    lea ecx, [ebp - 038h]
    push ecx
    lea edx, [ebp - 044h]
    push edx
    lea eax, [ebp - 054h]
    push eax
    lea ecx, [ebp - 034h]
    push ecx
    call ref_802a0
    add esp, 010h
    push OFFSET ref_aa55f8
    mov ecx, esi
    call ref_35dd50
    test eax, eax
    jne L103f61aa
    push 0ah
    push OFFSET ref_aa55f8
    mov ecx, esi
    call ref_3614f0
    test eax, eax
    je L103f61b5
L103f61aa:
    lea edx, [ebp - 044h]
    push edx
    mov ecx, eax
    call ref_372db0
L103f61b5:
    push OFFSET ref_aa55e4
    mov ecx, esi
    call ref_35dd50
    test eax, eax
    jne L103f61d7
    push 0dh
    push OFFSET ref_aa55e4
    mov ecx, esi
    call ref_3614f0
    test eax, eax
    je L103f61e2
L103f61d7:
    lea ecx, [ebp - 054h]
    push ecx
    mov ecx, eax
    call ref_36d270
L103f61e2:
    mov ecx, dword ptr [ebp - 4]
    xor ecx, ebp
    pop esi
    call ref_a0e353
    mov esp, ebp
    pop ebp
    ret 
set_control_from_world_dag ENDP
END

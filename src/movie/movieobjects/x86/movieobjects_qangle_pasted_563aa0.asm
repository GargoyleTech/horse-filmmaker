; CDmeTypedLogLayer<QAngle>::BlendTowardsPastedSamples (typed vector overload)
; Resample and blend matching keys in quaternion space, then splice the result.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN qangle_vector_insert:NEAR
EXTERN time_vector_grow:NEAR
EXTERN angle_quaternion:NEAR
EXTERN quaternion_slerp:NEAR
EXTERN quaternion_angles:NEAR
EXTERN splice_key_times:NEAR
EXTERN splice_qangle_values:NEAR
EXTERN resample_qangle:NEAR
EXTERN log_find_key:NEAR
EXTERN qangle_get_value:NEAR
EXTERN v_memmove:NEAR
EXTERN fraction_of_time_between:NEAR
EXTERN qangle_vector_destruct:NEAR
EXTERN time_vector_destruct:NEAR
EXTERN __imp__g_pMemAlloc:BYTE
.code
PUBLIC qangle_blend_pasted
qangle_blend_pasted PROC
    push ebp
    mov ebp, esp
    sub esp, 0b8h
    push esi
    mov esi, ecx
    mov eax, dword ptr [esi + 074h]
    push edi
    xor edi, edi
    mov dword ptr [ebp - 8], esi
    mov dword ptr [ebp - 058h], eax
    cmp eax, edi
    je near ptr loc_563d9f
    mov eax, dword ptr [ebp + 0ch]
    push ebx
    mov ebx, dword ptr [eax + 0ch]
    cmp ebx, edi
    je near ptr loc_563d9e
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    lea eax, [ebx*4]
    push eax
    mov dword ptr [ebp - 030h], ebx
    mov dword ptr [ebp - 02ch], edi
    call edx
    mov dword ptr [ebp - 034h], eax
    mov dword ptr [ebp - 024h], eax
    mov eax, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 4]
    lea eax, [ebx + ebx*2]
    add eax, eax
    add eax, eax
    push eax
    mov dword ptr [ebp - 028h], edi
    mov dword ptr [ebp - 050h], ebx
    mov dword ptr [ebp - 04ch], edi
    call edx
    mov dword ptr [ebp - 054h], eax
    mov dword ptr [ebp - 044h], eax
    mov eax, dword ptr [ebp + 8]
    mov ecx, dword ptr [eax]
    push ecx
    mov ecx, esi
    mov dword ptr [ebp - 048h], edi
    call log_find_key
    mov ecx, dword ptr [ebp + 8]
    mov edi, eax
    mov dword ptr [ebp - 014h], eax
    test edi, edi
    js short loc_563b3d
    mov edx, dword ptr [esi + 068h]
    mov eax, dword ptr [edx + edi*4]
    cmp eax, dword ptr [ecx]
    jge short loc_563b41
loc_563b3d:
    inc edi
    mov dword ptr [ebp - 014h], edi
loc_563b41:
    lea eax, [edi + edi*2]
    xor edx, edx
    add eax, eax
    add eax, eax
    mov dword ptr [ebp - 0ch], edi
    mov dword ptr [ebp - 4], edx
    mov dword ptr [ebp - 01ch], edx
    mov dword ptr [ebp - 018h], eax
    jmp short loc_563b66
    jmp short loc_563b60
    ALIGN 16
loc_563b60:
    mov esi, dword ptr [ebp - 8]
    mov edi, dword ptr [ebp - 014h]
loc_563b66:
    mov eax, dword ptr [ebp - 0ch]
    cmp eax, dword ptr [ebp - 058h]
    jl short loc_563b93
    cmp edx, ebx
    jge near ptr loc_563d4c
    mov dword ptr [ebp - 03ch], 07fffffffh
    lea eax, [ebp - 03ch]
loc_563b80:
    mov edi, dword ptr [eax]
    mov dword ptr [ebp - 010h], edi
    cmp edx, ebx
    jge short loc_563b9b
    mov eax, dword ptr [ebp + 0ch]
    mov eax, dword ptr [eax]
    lea eax, [eax + edx*4]
    jmp short loc_563ba5
loc_563b93:
    mov esi, dword ptr [esi + 068h]
    lea eax, [esi + eax*4]
    jmp short loc_563b80
loc_563b9b:
    mov dword ptr [ebp - 040h], 07fffffffh
    lea eax, [ebp - 040h]
loc_563ba5:
    mov esi, dword ptr [eax]
    mov dword ptr [ebp - 038h], esi
    lea eax, [ebp - 010h]
    cmp edi, esi
    jl short loc_563bb4
    lea eax, [ebp - 038h]
loc_563bb4:
    mov edi, dword ptr [eax]
    cmp edi, dword ptr [ecx]
    jl near ptr loc_563d26
    cmp edi, dword ptr [ecx + 0ch]
    jg near ptr loc_563d49
    movss xmm0, dword ptr [ebp + 014h]
    movss dword ptr [ebp - 020h], xmm0
    cmp edi, dword ptr [ecx + 4]
    jge short loc_563bdd
    mov edx, dword ptr [ecx + 4]
    mov eax, dword ptr [ecx]
    jmp short loc_563be8
loc_563bdd:
    cmp edi, dword ptr [ecx + 8]
    jle short loc_563bfe
    mov edx, dword ptr [ecx + 8]
    mov eax, dword ptr [ecx + 0ch]
loc_563be8:
    push 0
    push edx
    push eax
    push edi
    call fraction_of_time_between
    fmul dword ptr [ebp + 014h]
    mov edx, dword ptr [ebp - 4]
    add esp, 010h
    fstp dword ptr [ebp - 020h]
loc_563bfe:
    mov ecx, dword ptr [ebp - 8]
    cmp dword ptr [ebp - 010h], esi
    jg short loc_563c11
    mov eax, dword ptr [ecx + 098h]
    add eax, dword ptr [ebp - 018h]
    jmp short loc_563c1a
loc_563c11:
    push edi
    call qangle_get_value
    mov edx, dword ptr [ebp - 4]
loc_563c1a:
    movq xmm0, qword ptr [eax]
    movq qword ptr [ebp - 070h], xmm0
    mov eax, dword ptr [eax + 8]
    mov dword ptr [ebp - 068h], eax
    cmp esi, dword ptr [ebp - 010h]
    jg short loc_563c38
    mov ecx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ecx]
    add eax, dword ptr [ebp - 01ch]
    jmp short loc_563c53
loc_563c38:
    mov eax, dword ptr [ebp + 010h]
    mov ecx, dword ptr [ebp + 0ch]
    push eax
    push ecx
    push edx
    dec edx
    push edx
    lea edx, [ebp - 0b8h]
    push edi
    push edx
    call resample_qangle
    add esp, 018h
loc_563c53:
    movq xmm0, qword ptr [eax]
    lea ecx, [ebp - 0ach]
    movq qword ptr [ebp - 064h], xmm0
    mov eax, dword ptr [eax + 8]
    push ecx
    lea edx, [ebp - 070h]
    push edx
    mov dword ptr [ebp - 05ch], eax
    call angle_quaternion
    lea eax, [ebp - 08ch]
    push eax
    lea ecx, [ebp - 064h]
    push ecx
    call angle_quaternion
    movss xmm0, dword ptr [ebp - 020h]
    add esp, 010h
    lea edx, [ebp - 09ch]
    push edx
    push ecx
    movss dword ptr [esp], xmm0
    lea eax, [ebp - 08ch]
    push eax
    lea ecx, [ebp - 0ach]
    push ecx
    call quaternion_slerp
    lea edx, [ebp - 07ch]
    push edx
    lea eax, [ebp - 09ch]
    push eax
    call quaternion_angles
    mov eax, dword ptr [ebp - 028h]
    mov ecx, dword ptr [ebp - 030h]
    lea edx, [eax + 1]
    add esp, 018h
    mov esi, eax
    cmp edx, ecx
    jle short loc_563cdb
    sub eax, ecx
    inc eax
    push eax
    lea ecx, [ebp - 034h]
    call time_vector_grow
    mov eax, dword ptr [ebp - 028h]
loc_563cdb:
    mov ecx, dword ptr [ebp - 034h]
    inc eax
    mov dword ptr [ebp - 028h], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 024h], ecx
    test eax, eax
    jle short loc_563d04
    add eax, eax
    add eax, eax
    lea ecx, [ecx + esi*4]
    push eax
    push ecx
    add ecx, 4
    push ecx
    call v_memmove
    mov ecx, dword ptr [ebp - 034h]
    add esp, 0ch
loc_563d04:
    lea eax, [ecx + esi*4]
    test eax, eax
    je short loc_563d0d
    mov dword ptr [eax], edi
loc_563d0d:
    mov edx, dword ptr [ebp - 048h]
    lea ecx, [ebp - 07ch]
    push ecx
    push edx
    lea ecx, [ebp - 054h]
    call qangle_vector_insert
    mov esi, dword ptr [ebp - 038h]
    mov edx, dword ptr [ebp - 4]
    mov ecx, dword ptr [ebp + 8]
loc_563d26:
    mov eax, dword ptr [ebp - 010h]
    cmp esi, eax
    jl short loc_563d3c
    inc dword ptr [ebp - 0ch]
    add dword ptr [ebp - 018h], 0ch
    cmp esi, eax
    jg near ptr loc_563b60
loc_563d3c:
    inc edx
    add dword ptr [ebp - 01ch], 0ch
    mov dword ptr [ebp - 4], edx
    jmp near ptr loc_563b60
loc_563d49:
    mov edi, dword ptr [ebp - 014h]
loc_563d4c:
    mov eax, dword ptr [ebp - 0ch]
    mov edx, dword ptr [ebp - 028h]
    mov ebx, dword ptr [ebp - 8]
    dec eax
    xor ecx, ecx
    test eax, eax
    setle cl
    push edx
    lea esi, [ecx - 1]
    and esi, eax
    mov eax, dword ptr [ebp - 034h]
    push eax
    sub esi, edi
    inc esi
    push esi
    lea ecx, [ebx + 068h]
    push edi
    push ecx
    call splice_key_times
    mov edx, dword ptr [ebp - 048h]
    mov eax, dword ptr [ebp - 054h]
    push edx
    push eax
    push esi
    push edi
    add ebx, 098h
    push ebx
    call splice_qangle_values
    add esp, 028h
    lea ecx, [ebp - 054h]
    call qangle_vector_destruct
    lea ecx, [ebp - 034h]
    call qangle_vector_destruct
loc_563d9e:
    pop ebx
loc_563d9f:
    pop edi
    pop esi
    mov esp, ebp
    pop ebp
    ret 014h
qangle_blend_pasted ENDP
END

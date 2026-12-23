; CDmeTypedLog<Vector>::BlendLayersUsingTimeSelection.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN vector_interpolate :NEAR
EXTERN vector_key_guard :DWORD
EXTERN extract_anim_value :NEAR
EXTERN vector_find_or_add_key :NEAR
EXTERN amount_for_time :NEAR
EXTERN vector_get_key_value :NEAR
EXTERN vector_get_value :NEAR
EXTERN vector_insert_key :NEAR
EXTERN vector_mask_against_layer :NEAR
EXTERN int_array_set :NEAR
EXTERN time_array_set :NEAR
EXTERN vector_array_set :NEAR
EXTERN vector_set_key :NEAR
EXTERN data_model :DWORD
EXTERN element_framework :DWORD
EXTERN loglayer_class_type :DWORD
EXTERN vector_key_default :DWORD
EXTERN float_one :DWORD
.code
PUBLIC vector_blend_layers
vector_blend_layers PROC
    push ebp
    mov ebp, esp
    sub esp, 054h
    mov eax, dword ptr [ebp + 8]
    push ebx
    push esi
    push edi
    mov dword ptr [ebp - 010h], ecx
    test eax, eax
    je near ptr L1059CE7B
    cmp dword ptr [ebp + 0ch], 0
    je near ptr L1059CE7B
    cmp dword ptr [ebp + 010h], 0
    je near ptr L1059CE7B
    cmp dword ptr [ebp + 014h], 0
    je near ptr L1059CE7B
    cmp byte ptr [ebp + 01ch], 0
    mov esi, dword ptr [ebp + 018h]
    mov ecx, dword ptr [esi + 040h]
    mov dword ptr [ebp - 4], ecx
    mov ecx, dword ptr [eax + 074h]
    mov dword ptr [ebp + 018h], ecx
    je near ptr L1059C9AE
    xor ebx, ebx
    test ecx, ecx
    jle near ptr L1059C9AE
L1059C898:
    mov edx, dword ptr [eax + 068h]
    mov edi, dword ptr [edx + ebx*4]
    cmp edi, dword ptr [esi]
    jl near ptr L1059C9A5
    cmp edi, dword ptr [esi + 0ch]
    jg near ptr L1059C9AE
    lea eax, [esi + 010h]
    push eax
    push esi
    push edi
    call amount_for_time
    fstp dword ptr [ebp + 01ch]
    mov ecx, dword ptr [ebp + 8]
    add esp, 0ch
    push ebx
    call vector_get_key_value
    mov ecx, dword ptr [eax + 8]
    movq xmm0, qword ptr [eax]
    mov dword ptr [ebp - 034h], ecx
    mov ecx, dword ptr [ebp + 0ch]
    push edi
    movq qword ptr [ebp - 03ch], xmm0
    call vector_get_value
    mov edx, dword ptr [eax + 8]
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [ebp + 010h]
    push edi
    movq qword ptr [ebp - 030h], xmm0
    mov dword ptr [ebp - 028h], edx
    call vector_get_value
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [ebp - 4]
    mov eax, dword ptr [eax + 8]
    movss xmm4, dword ptr [esi + 01ch]
    movss xmm6, dword ptr [ebp - 02ch]
    movq qword ptr [ebp - 024h], xmm0
    movss xmm0, dword ptr [float_one]
    movss xmm1, dword ptr [ebp - 024h]
    movss xmm2, dword ptr [ebp - 020h]
    push ecx
    mov dword ptr [ebp - 01ch], eax
    movss xmm3, dword ptr [ebp - 01ch]
    subss xmm0, xmm4
    lea edx, [ebp - 048h]
    push edx
    movaps xmm5, xmm0
    mulss xmm5, dword ptr [ebp - 030h]
    mulss xmm6, xmm0
    mulss xmm0, dword ptr [ebp - 028h]
    lea eax, [ebp - 03ch]
    push eax
    push ecx
    mulss xmm3, xmm4
    addss xmm3, xmm0
    movss xmm0, dword ptr [ebp + 01ch]
    lea ecx, [ebp - 054h]
    mulss xmm1, xmm4
    mulss xmm2, xmm4
    movss dword ptr [esp], xmm0
    addss xmm1, xmm5
    addss xmm2, xmm6
    push ecx
    movss dword ptr [ebp - 048h], xmm1
    movss dword ptr [ebp - 044h], xmm2
    movss dword ptr [ebp - 040h], xmm3
    call vector_interpolate
    mov edx, dword ptr [ebp + 020h]
    add esp, 014h
    push 0
    push 0
    lea ecx, [ebp - 054h]
    push ecx
    mov ecx, dword ptr [ebp + 014h]
    lea eax, [edi + edx*1]
    push eax
    call vector_set_key
    mov eax, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 018h]
L1059C9A5:
    inc ebx
    cmp ebx, ecx
    jl near ptr L1059C898
L1059C9AE:
    mov edx, dword ptr [ebp + 0ch]
    mov ecx, dword ptr [edx + 074h]
    xor eax, eax
    mov dword ptr [ebp + 018h], ecx
    mov dword ptr [ebp + 01ch], eax
    test ecx, ecx
    jle near ptr L1059CB39
L1059C9C4:
    mov edx, dword ptr [ebp + 0ch]
    mov edx, dword ptr [edx + 068h]
    mov edi, dword ptr [edx + eax*4]
    mov edx, dword ptr [ebp + 020h]
    lea ebx, [edi + edx*1]
    cmp ebx, dword ptr [esi]
    jl near ptr L1059CB2D
    cmp ebx, dword ptr [esi + 0ch]
    jg near ptr L1059CB39
    lea eax, [esi + 010h]
    push eax
    push esi
    push ebx
    call amount_for_time
    fstp dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp + 8]
    add esp, 0ch
    push edi
    call vector_get_value
    mov ecx, dword ptr [eax + 8]
    mov edx, dword ptr [ebp + 01ch]
    movq xmm0, qword ptr [eax]
    mov dword ptr [ebp - 01ch], ecx
    mov ecx, dword ptr [ebp + 0ch]
    push edx
    movq qword ptr [ebp - 024h], xmm0
    call vector_get_key_value
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    mov ecx, dword ptr [ebp + 010h]
    push edi
    movq qword ptr [ebp - 03ch], xmm0
    mov dword ptr [ebp - 034h], eax
    call vector_get_value
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [eax + 8]
    movss xmm4, dword ptr [esi + 01ch]
    movss xmm3, dword ptr [float_one]
    movss xmm6, dword ptr [ebp - 038h]
    movss xmm7, dword ptr [ebp - 034h]
    mov eax, dword ptr [ebp - 4]
    movq qword ptr [ebp - 048h], xmm0
    movss xmm1, dword ptr [ebp - 044h]
    movaps xmm0, xmm3
    subss xmm0, xmm4
    mulss xmm6, xmm0
    mulss xmm7, xmm0
    movaps xmm5, xmm0
    mulss xmm5, dword ptr [ebp - 03ch]
    movss xmm0, dword ptr [ebp - 048h]
    mulss xmm0, xmm4
    mulss xmm1, xmm4
    mov dword ptr [ebp - 040h], ecx
    movss xmm2, dword ptr [ebp - 040h]
    mulss xmm2, xmm4
    movss xmm4, dword ptr [ebp - 0ch]
    addss xmm0, xmm5
    addss xmm1, xmm6
    movss xmm6, dword ptr [ebp - 020h]
    addss xmm2, xmm7
    movss xmm7, dword ptr [ebp - 01ch]
    subss xmm3, xmm4
    mov edx, eax
    movaps xmm5, xmm3
    mulss xmm5, dword ptr [ebp - 024h]
    and edx, 7
    mulss xmm6, xmm3
    mulss xmm7, xmm3
    mulss xmm0, xmm4
    mulss xmm1, xmm4
    mulss xmm2, xmm4
    addss xmm0, xmm5
    addss xmm1, xmm6
    addss xmm2, xmm7
    movss dword ptr [ebp - 030h], xmm0
    movss dword ptr [ebp - 02ch], xmm1
    movss dword ptr [ebp - 028h], xmm2
    cmp dl, 7
    je short L1059CB16
    test al, 1
    jne short L1059CAFA
    movss xmm0, dword ptr [ebp - 024h]
    movss dword ptr [ebp - 030h], xmm0
L1059CAFA:
    test al, 2
    jne short L1059CB08
    movss xmm0, dword ptr [ebp - 020h]
    movss dword ptr [ebp - 02ch], xmm0
L1059CB08:
    test al, 4
    jne short L1059CB16
    movss xmm0, dword ptr [ebp - 01ch]
    movss dword ptr [ebp - 028h], xmm0
L1059CB16:
    mov ecx, dword ptr [ebp + 014h]
    push 0
    push 0
    lea eax, [ebp - 030h]
    push eax
    push ebx
    call vector_insert_key
    mov eax, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [ebp + 018h]
L1059CB2D:
    inc eax
    mov dword ptr [ebp + 01ch], eax
    cmp eax, ecx
    jl near ptr L1059C9C4
L1059CB39:
    mov ecx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ecx + 074h]
    xor ebx, ebx
    mov dword ptr [ebp + 018h], eax
    mov dword ptr [ebp + 01ch], ebx
    cmp eax, ebx
    jle near ptr L1059CE03
    mov dword ptr [ebp - 8], ebx
L1059CB52:
    mov edx, dword ptr [ebp + 010h]
    mov eax, dword ptr [edx + 068h]
    mov edi, dword ptr [eax + ebx*4]
    mov ecx, dword ptr [ebp + 020h]
    lea eax, [edi + ecx*1]
    mov dword ptr [ebp - 014h], eax
    cmp eax, dword ptr [esi]
    jl near ptr L1059CDF2
    cmp eax, dword ptr [esi + 0ch]
    jg near ptr L1059CE03
    lea edx, [esi + 010h]
    push edx
    push esi
    push eax
    call amount_for_time
    fstp dword ptr [ebp - 0ch]
    mov ecx, dword ptr [ebp + 8]
    add esp, 0ch
    push edi
    call vector_get_value
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    mov ecx, dword ptr [ebp + 0ch]
    push edi
    movq qword ptr [ebp - 024h], xmm0
    mov dword ptr [ebp - 01ch], eax
    call vector_get_value
    mov ecx, dword ptr [eax + 8]
    mov edi, dword ptr [ebp + 010h]
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 0d0h]
    mov dword ptr [ebp - 040h], ecx
    mov ecx, edi
    movq qword ptr [ebp - 048h], xmm0
    call eax
    test al, al
    jne short L1059CBD7
    mov eax, dword ptr [edi + 098h]
    add eax, dword ptr [ebp - 8]
    jmp near ptr L1059CC8B
L1059CBD7:
    test byte ptr [vector_key_guard], 1
    jne short L1059CBE7
    or dword ptr [vector_key_guard], 1
L1059CBE7:
    mov edi, dword ptr [edi + 0b0h]
    movss xmm0, dword ptr [edi]
    push OFFSET vector_key_default
    push ecx
    movss dword ptr [esp], xmm0
    lea ecx, [edi + 020h]
    push ecx
    push ebx
    call extract_anim_value
    mov edx, dword ptr [edi + 018h]
    movss xmm0, dword ptr [edi + 4]
    add esp, 010h
    push OFFSET vector_key_default + 4
    push ecx
    movss dword ptr [esp], xmm0
    add edx, edi
    push edx
    push ebx
    call extract_anim_value
    mov eax, dword ptr [edi + 01ch]
    movss xmm0, dword ptr [edi + 8]
    add esp, 010h
    push OFFSET vector_key_default + 8
    push ecx
    movss dword ptr [esp], xmm0
    add eax, edi
    push eax
    push ebx
    call extract_anim_value
    movss xmm0, dword ptr [vector_key_default]
    addss xmm0, dword ptr [edi + 0ch]
    movss dword ptr [vector_key_default], xmm0
    movss xmm0, dword ptr [edi + 010h]
    addss xmm0, dword ptr [vector_key_default + 4]
    movss dword ptr [vector_key_default + 4], xmm0
    movss xmm0, dword ptr [edi + 014h]
    addss xmm0, dword ptr [vector_key_default + 8]
    add esp, 010h
    movss dword ptr [vector_key_default + 8], xmm0
    mov eax, OFFSET vector_key_default
L1059CC8B:
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [eax + 8]
    movss xmm4, dword ptr [esi + 01ch]
    movss xmm3, dword ptr [float_one]
    movss xmm6, dword ptr [ebp - 044h]
    movss xmm7, dword ptr [ebp - 040h]
    mov eax, dword ptr [ebp - 4]
    movq qword ptr [ebp - 03ch], xmm0
    movss xmm1, dword ptr [ebp - 038h]
    movaps xmm0, xmm3
    subss xmm0, xmm4
    mulss xmm6, xmm0
    mulss xmm7, xmm0
    movaps xmm5, xmm0
    mulss xmm5, dword ptr [ebp - 048h]
    movss xmm0, dword ptr [ebp - 03ch]
    mulss xmm0, xmm4
    mulss xmm1, xmm4
    mov dword ptr [ebp - 034h], ecx
    movss xmm2, dword ptr [ebp - 034h]
    mulss xmm2, xmm4
    movss xmm4, dword ptr [ebp - 0ch]
    addss xmm0, xmm5
    addss xmm1, xmm6
    movss xmm6, dword ptr [ebp - 020h]
    addss xmm2, xmm7
    movss xmm7, dword ptr [ebp - 01ch]
    subss xmm3, xmm4
    mov edx, eax
    movaps xmm5, xmm3
    mulss xmm5, dword ptr [ebp - 024h]
    and edx, 7
    mulss xmm6, xmm3
    mulss xmm7, xmm3
    mulss xmm0, xmm4
    mulss xmm1, xmm4
    mulss xmm2, xmm4
    addss xmm0, xmm5
    addss xmm1, xmm6
    addss xmm2, xmm7
    movss dword ptr [ebp - 030h], xmm0
    movss dword ptr [ebp - 02ch], xmm1
    movss dword ptr [ebp - 028h], xmm2
    cmp dl, 7
    je short L1059CD70
    test al, 1
    jne short L1059CD54
    movss xmm0, dword ptr [ebp - 024h]
    movss dword ptr [ebp - 030h], xmm0
L1059CD54:
    test al, 2
    jne short L1059CD62
    movss xmm0, dword ptr [ebp - 020h]
    movss dword ptr [ebp - 02ch], xmm0
L1059CD62:
    test al, 4
    jne short L1059CD70
    movss xmm0, dword ptr [ebp - 01ch]
    movss dword ptr [ebp - 028h], xmm0
L1059CD70:
    mov edi, dword ptr [ebp + 014h]
    mov eax, dword ptr [ebp - 014h]
    mov edx, dword ptr [edi]
    mov dword ptr [ebp - 0ch], eax
    mov eax, dword ptr [edx + 0cch]
    mov ecx, edi
    mov dword ptr [ebp - 018h], 0
    call eax
    mov edx, dword ptr [ebp - 0ch]
    xor eax, eax
    push eax
    lea ecx, [ebp - 030h]
    push ecx
    push eax
    push edx
    mov ecx, edi
    call vector_find_or_add_key
    mov ebx, eax
    lea eax, [ebp - 0ch]
    push eax
    push ebx
    lea ecx, [edi + 068h]
    call time_array_set
    lea ecx, [ebp - 030h]
    push ecx
    push ebx
    lea ecx, [edi + 098h]
    call vector_array_set
    mov eax, dword ptr [edi + 05ch]
    test eax, eax
    je short L1059CDEF
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L1059CDEF
    lea eax, [ebp - 018h]
    push eax
    push ebx
    lea ecx, [edi + 080h]
    call int_array_set
L1059CDEF:
    mov ebx, dword ptr [ebp + 01ch]
L1059CDF2:
    add dword ptr [ebp - 8], 0ch
    inc ebx
    mov dword ptr [ebp + 01ch], ebx
    cmp ebx, dword ptr [ebp + 018h]
    jl near ptr L1059CB52
L1059CE03:
    cmp dword ptr [ebp - 4], 7
    je short L1059CE50
    mov ecx, dword ptr [ebp - 010h]
    mov edx, dword ptr [ecx + 05ch]
    mov eax, dword ptr [edx]
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov edi, eax
    test edi, edi
    je short L1059CE3D
    push ecx
    mov ecx, dword ptr [loglayer_class_type]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, edi
    call eax
    test al, al
    jne short L1059CE3F
L1059CE3D:
    xor edi, edi
L1059CE3F:
    mov ecx, dword ptr [ebp - 4]
    mov edx, dword ptr [ebp + 014h]
    push ecx
    mov ecx, dword ptr [ebp - 010h]
    push edi
    push edx
    call vector_mask_against_layer
L1059CE50:
    mov ecx, dword ptr [element_framework]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 020h]
    call edx
    test eax, eax
    jne short L1059CE7B
    mov ecx, dword ptr [ebp + 014h]
    mov eax, dword ptr [ecx]
    movss xmm0, dword ptr [esi + 020h]
    mov edx, dword ptr [eax + 098h]
    push 0
    push ecx
    movss dword ptr [esp], xmm0
    call edx
L1059CE7B:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 01ch
vector_blend_layers ENDP
END

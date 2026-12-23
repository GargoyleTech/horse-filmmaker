; Color BlendLayersUsingTimeSelection; references validated by paired recipe.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN amount_for_time:NEAR
EXTERN color_get_key_value:NEAR
EXTERN color_get_value:NEAR
EXTERN color_interpolate:NEAR
EXTERN color_set_key:NEAR
EXTERN float_one:DWORD
EXTERN color_insert_key:NEAR
EXTERN color_key_guard:DWORD
EXTERN color_key_default:DWORD
EXTERN color_find_or_add_key:NEAR
EXTERN time_array_set:NEAR
EXTERN color_array_set:NEAR
EXTERN data_model:DWORD
EXTERN int_array_set:NEAR
EXTERN loglayer_class_type:DWORD
EXTERN color_mask_against_layer:NEAR
EXTERN element_framework:DWORD
.code
PUBLIC color_blend_layers
color_blend_layers PROC
    push ebp
    mov ebp, esp
    sub esp, 020h
    push ebx
    mov dword ptr [ebp - 014h], ecx
    mov ecx, dword ptr [ebp + 8]
    push esi
    push edi
    test ecx, ecx
    je near ptr L0647
    cmp dword ptr [ebp + 0ch], 0
    je near ptr L0647
    cmp dword ptr [ebp + 010h], 0
    je near ptr L0647
    mov edi, dword ptr [ebp + 014h]
    test edi, edi
    je near ptr L0647
    cmp byte ptr [ebp + 01ch], 0
    mov esi, dword ptr [ebp + 018h]
    mov eax, dword ptr [esi + 040h]
    mov edx, dword ptr [ecx + 074h]
    mov dword ptr [ebp - 010h], eax
    mov dword ptr [ebp - 4], edx
    je near ptr L0121
    xor eax, eax
    mov dword ptr [ebp + 01ch], eax
    test edx, edx
    jle near ptr L0121
    db 08dh, 064h, 024h, 000h ; lea esp, [esp] (four-byte padding)
L0060:
    mov ebx, dword ptr [ecx + 068h]
    mov ebx, dword ptr [ebx + eax*4]
    cmp ebx, dword ptr [esi]
    jl near ptr L0115
    cmp ebx, dword ptr [esi + 0ch]
    jg near ptr L0121
    lea ecx, [esi + 010h]
    push ecx
    push esi
    push ebx
    call amount_for_time
    fstp dword ptr [ebp - 018h]
    mov edx, dword ptr [ebp + 01ch]
    mov ecx, dword ptr [ebp + 8]
    add esp, 0ch
    push edx
    call color_get_key_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp + 0ch]
    push ebx
    mov dword ptr [ebp - 8], eax
    call color_get_value
    mov ecx, dword ptr [eax]
    mov dword ptr [ebp + 018h], ecx
    mov ecx, dword ptr [ebp + 010h]
    push ebx
    call color_get_value
    mov edx, dword ptr [eax]
    movss xmm0, dword ptr [esi + 01ch]
    push 7
    lea eax, [ebp + 014h]
    push eax
    lea ecx, [ebp + 018h]
    push ecx
    push ecx
    mov dword ptr [ebp + 014h], edx
    lea edx, [ebp - 0ch]
    movss dword ptr [esp], xmm0
    push edx
    call color_interpolate
    mov eax, dword ptr [ebp - 010h]
    movss xmm0, dword ptr [ebp - 018h]
    add esp, 014h
    push eax
    lea ecx, [ebp - 0ch]
    push ecx
    lea edx, [ebp - 8]
    push edx
    push ecx
    lea eax, [ebp - 01ch]
    movss dword ptr [esp], xmm0
    push eax
    call color_interpolate
    add ebx, dword ptr [ebp + 020h]
    add esp, 014h
    push 0
    push 0
    lea edx, [ebp - 01ch]
    push edx
    push ebx
    mov ecx, edi
    call color_set_key
    mov ecx, dword ptr [ebp + 8]
    mov edx, dword ptr [ebp - 4]
    mov eax, dword ptr [ebp + 01ch]
L0115:
    inc eax
    mov dword ptr [ebp + 01ch], eax
    cmp eax, edx
    jl near ptr L0060
L0121:
    mov eax, dword ptr [ebp + 0ch]
    mov edx, dword ptr [eax + 074h]
    xor ecx, ecx
    mov dword ptr [ebp - 4], edx
    mov dword ptr [ebp + 01ch], ecx
    test edx, edx
    jle near ptr L0326
L0137:
    mov eax, dword ptr [ebp + 0ch]
    mov eax, dword ptr [eax + 068h]
    mov ebx, dword ptr [eax + ecx*4]
    mov eax, dword ptr [ebp + 020h]
    add eax, ebx
    mov dword ptr [ebp - 01ch], ebx
    mov dword ptr [ebp - 020h], eax
    cmp eax, dword ptr [esi]
    jl near ptr L031A
    cmp eax, dword ptr [esi + 0ch]
    jg near ptr L0326
    lea ecx, [esi + 010h]
    push ecx
    push esi
    push eax
    call amount_for_time
    fstp dword ptr [ebp - 018h]
    mov ecx, dword ptr [ebp + 8]
    add esp, 0ch
    push ebx
    call color_get_value
    mov edx, dword ptr [ebp + 01ch]
    mov ebx, dword ptr [eax]
    mov ecx, dword ptr [ebp + 0ch]
    push edx
    mov dword ptr [ebp - 0ch], ebx
    call color_get_key_value
    mov ecx, dword ptr [ebp - 01ch]
    mov eax, dword ptr [eax]
    push ecx
    mov ecx, dword ptr [ebp + 010h]
    mov dword ptr [ebp + 018h], eax
    call color_get_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp + 018h]
    movss xmm1, dword ptr [esi + 01ch]
    movss xmm0, dword ptr [float_one]
    xorps xmm3, xmm3
    movzx edx, al
    cvtsi2ss xmm3, edx
    mulss xmm3, xmm1
    subss xmm0, xmm1
    xorps xmm4, xmm4
    movzx edx, cl
    cvtsi2ss xmm4, edx
    mulss xmm4, xmm0
    addss xmm3, xmm4
    cvttss2si edx, xmm3
    mov byte ptr [ebp - 8], dl
    mov edx, eax
    shr edx, 8
    xorps xmm3, xmm3
    movzx edx, dl
    cvtsi2ss xmm3, edx
    mulss xmm3, xmm1
    mov edx, eax
    movzx ecx, ch
    xorps xmm4, xmm4
    cvtsi2ss xmm4, ecx
    mulss xmm4, xmm0
    addss xmm3, xmm4
    cvttss2si ecx, xmm3
    shr edx, 010h
    xorps xmm3, xmm3
    movzx edx, dl
    cvtsi2ss xmm3, edx
    movzx edx, byte ptr [ebp + 01ah]
    mulss xmm3, xmm1
    xorps xmm4, xmm4
    cvtsi2ss xmm4, edx
    mulss xmm4, xmm0
    addss xmm3, xmm4
    shr eax, 018h
    cvttss2si edx, xmm3
    xorps xmm3, xmm3
    cvtsi2ss xmm3, eax
    movzx eax, byte ptr [ebp + 01bh]
    mulss xmm3, xmm1
    xorps xmm1, xmm1
    cvtsi2ss xmm1, eax
    mulss xmm1, xmm0
    movss xmm0, dword ptr [float_one]
    addss xmm3, xmm1
    movss xmm1, dword ptr [ebp - 018h]
    cvttss2si eax, xmm3
    mov byte ptr [ebp - 5], al
    movzx eax, bl
    xorps xmm2, xmm2
    cvtsi2ss xmm2, eax
    movzx eax, byte ptr [ebp - 8]
    subss xmm0, xmm1
    mulss xmm2, xmm0
    xorps xmm3, xmm3
    cvtsi2ss xmm3, eax
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si eax, xmm2
    xorps xmm2, xmm2
    mov byte ptr [ebp + 014h], al
    movzx ecx, cl
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    movzx ecx, byte ptr [ebp - 0ah]
    movzx eax, bh
    cvtsi2ss xmm2, eax
    mulss xmm2, xmm0
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si eax, xmm2
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ecx
    movzx ecx, byte ptr [ebp - 9]
    mulss xmm2, xmm0
    movzx edx, dl
    xorps xmm3, xmm3
    cvtsi2ss xmm3, edx
    movzx edx, byte ptr [ebp - 5]
    mov byte ptr [ebp + 015h], al
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si eax, xmm2
    xorps xmm2, xmm2
    cvtsi2ss xmm2, ecx
    mulss xmm2, xmm0
    push 0
    xorps xmm0, xmm0
    push 0
    cvtsi2ss xmm0, edx
    mov edx, dword ptr [ebp - 020h]
    lea ecx, [ebp + 014h]
    push ecx
    mulss xmm0, xmm1
    mov byte ptr [ebp + 016h], al
    addss xmm2, xmm0
    cvttss2si eax, xmm2
    push edx
    mov ecx, edi
    mov byte ptr [ebp + 017h], al
    call color_insert_key
    mov ecx, dword ptr [ebp + 01ch]
    mov edx, dword ptr [ebp - 4]
L031A:
    inc ecx
    mov dword ptr [ebp + 01ch], ecx
    cmp ecx, edx
    jl near ptr L0137
L0326:
    mov eax, dword ptr [ebp + 010h]
    mov ecx, dword ptr [eax + 074h]
    xor eax, eax
    mov dword ptr [ebp - 4], ecx
    mov dword ptr [ebp + 01ch], eax
    test ecx, ecx
    jle near ptr L05D4
    db 08dh, 064h, 024h, 000h ; lea esp, [esp] (four-byte padding)
L0340:
    mov ecx, dword ptr [ebp + 010h]
    mov edx, dword ptr [ecx + 068h]
    mov ecx, dword ptr [ebp + 020h]
    add eax, eax
    add eax, eax
    mov dword ptr [ebp - 020h], eax
    mov eax, dword ptr [eax + edx*1]
    lea ebx, [eax + ecx*1]
    mov dword ptr [ebp - 8], eax
    cmp ebx, dword ptr [esi]
    jl near ptr L05C4
    cmp ebx, dword ptr [esi + 0ch]
    jg near ptr L05D4
    lea edx, [esi + 010h]
    push edx
    push esi
    push ebx
    call amount_for_time
    fstp dword ptr [ebp - 01ch]
    mov eax, dword ptr [ebp - 8]
    mov ecx, dword ptr [ebp + 8]
    add esp, 0ch
    push eax
    call color_get_value
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ebp - 8]
    mov dword ptr [ebp - 0ch], ecx
    mov ecx, dword ptr [ebp + 0ch]
    push edx
    call color_get_value
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp + 010h]
    mov edx, dword ptr [ecx]
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [edx + 0d0h]
    call eax
    test al, al
    jne short L03BC
    mov ecx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ecx + 098h]
    add eax, dword ptr [ebp - 020h]
    jmp short L03DB
L03BC:
    test byte ptr [color_key_guard], 1
    jne short L03D6
    or dword ptr [color_key_guard], 1
    mov dword ptr [color_key_default], 0
L03D6:
    mov eax, OFFSET color_key_default
L03DB:
    mov eax, dword ptr [eax]
    mov ecx, dword ptr [ebp - 8]
    movss xmm1, dword ptr [esi + 01ch]
    movss xmm0, dword ptr [float_one]
    xorps xmm3, xmm3
    movzx edx, al
    cvtsi2ss xmm3, edx
    mulss xmm3, xmm1
    subss xmm0, xmm1
    movzx edx, cl
    xorps xmm4, xmm4
    cvtsi2ss xmm4, edx
    mulss xmm4, xmm0
    addss xmm3, xmm4
    cvttss2si edx, xmm3
    mov byte ptr [ebp + 014h], dl
    xorps xmm3, xmm3
    mov edx, eax
    shr edx, 8
    movzx edx, dl
    cvtsi2ss xmm3, edx
    mulss xmm3, xmm1
    mov edx, eax
    shr edx, 010h
    movzx ecx, ch
    movzx edx, dl
    xorps xmm4, xmm4
    cvtsi2ss xmm4, ecx
    mulss xmm4, xmm0
    addss xmm3, xmm4
    cvttss2si ecx, xmm3
    xorps xmm3, xmm3
    cvtsi2ss xmm3, edx
    movzx edx, byte ptr [ebp - 6]
    mulss xmm3, xmm1
    xorps xmm4, xmm4
    cvtsi2ss xmm4, edx
    mulss xmm4, xmm0
    addss xmm3, xmm4
    cvttss2si edx, xmm3
    xorps xmm3, xmm3
    shr eax, 018h
    cvtsi2ss xmm3, eax
    movzx eax, byte ptr [ebp - 5]
    mulss xmm3, xmm1
    xorps xmm1, xmm1
    cvtsi2ss xmm1, eax
    mov eax, dword ptr [ebp - 0ch]
    mov byte ptr [ebp + 016h], dl
    mulss xmm1, xmm0
    movss xmm0, dword ptr [float_one]
    addss xmm3, xmm1
    movss xmm1, dword ptr [ebp - 01ch]
    cvttss2si edx, xmm3
    xorps xmm2, xmm2
    mov byte ptr [ebp + 017h], dl
    movzx edx, al
    cvtsi2ss xmm2, edx
    movzx edx, byte ptr [ebp + 014h]
    xorps xmm3, xmm3
    cvtsi2ss xmm3, edx
    mulss xmm3, xmm1
    subss xmm0, xmm1
    mulss xmm2, xmm0
    addss xmm2, xmm3
    cvttss2si edx, xmm2
    movzx eax, ah
    xorps xmm2, xmm2
    cvtsi2ss xmm2, eax
    movzx eax, byte ptr [ebp - 0ah]
    movzx ecx, cl
    xorps xmm3, xmm3
    mulss xmm2, xmm0
    cvtsi2ss xmm3, ecx
    mulss xmm3, xmm1
    addss xmm2, xmm3
    mov byte ptr [ebp + 018h], dl
    cvttss2si edx, xmm2
    xorps xmm2, xmm2
    mov byte ptr [ebp + 019h], dl
    cvtsi2ss xmm2, eax
    movzx ecx, byte ptr [ebp + 016h]
    movzx eax, byte ptr [ebp - 9]
    mulss xmm2, xmm0
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    movzx ecx, byte ptr [ebp + 017h]
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si edx, xmm2
    xorps xmm2, xmm2
    cvtsi2ss xmm2, eax
    mov eax, dword ptr [edi]
    mulss xmm2, xmm0
    xorps xmm0, xmm0
    cvtsi2ss xmm0, ecx
    mov byte ptr [ebp + 01ah], dl
    mulss xmm0, xmm1
    addss xmm2, xmm0
    cvttss2si edx, xmm2
    mov byte ptr [ebp + 01bh], dl
    mov edx, dword ptr [eax + 0cch]
    mov ecx, edi
    mov dword ptr [ebp - 020h], 0
    mov dword ptr [ebp - 0ch], ebx
    call edx
    mov edx, dword ptr [ebp - 0ch]
    xor eax, eax
    push eax
    lea ecx, [ebp + 018h]
    push ecx
    push eax
    push edx
    mov ecx, edi
    call color_find_or_add_key
    mov ebx, eax
    lea eax, [ebp - 0ch]
    push eax
    push ebx
    lea ecx, [edi + 068h]
    call time_array_set
    lea ecx, [ebp + 018h]
    push ecx
    push ebx
    lea ecx, [edi + 098h]
    call color_array_set
    mov eax, dword ptr [edi + 05ch]
    test eax, eax
    je short L05C4
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L05C4
    lea eax, [ebp - 020h]
    push eax
    push ebx
    lea ecx, [edi + 080h]
    call int_array_set
L05C4:
    mov eax, dword ptr [ebp + 01ch]
    inc eax
    mov dword ptr [ebp + 01ch], eax
    cmp eax, dword ptr [ebp - 4]
    jl near ptr L0340
L05D4:
    cmp dword ptr [ebp - 010h], 7
    je short L061E
    mov ecx, dword ptr [ebp - 014h]
    mov edx, dword ptr [ecx + 05ch]
    mov eax, dword ptr [edx]
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov ebx, eax
    test ebx, ebx
    je short L060E
    push ecx
    mov ecx, dword ptr [loglayer_class_type]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [ebx]
    mov eax, dword ptr [edx + 010h]
    mov ecx, ebx
    call eax
    test al, al
    jne short L0610
L060E:
    xor ebx, ebx
L0610:
    mov ecx, dword ptr [ebp - 010h]
    push ecx
    mov ecx, dword ptr [ebp - 014h]
    push ebx
    push edi
    call color_mask_against_layer
L061E:
    mov ecx, dword ptr [element_framework]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 020h]
    call eax
    test eax, eax
    jne short L0647
    mov edx, dword ptr [edi]
    movss xmm0, dword ptr [esi + 020h]
    push eax
    mov eax, dword ptr [edx + 098h]
    push ecx
    mov ecx, edi
    movss dword ptr [esp], xmm0
    call eax
L0647:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret 01ch
color_blend_layers ENDP
END


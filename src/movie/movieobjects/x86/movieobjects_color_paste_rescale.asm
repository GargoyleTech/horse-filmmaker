; CDmeTypedLog<Color>::PasteAndRescaleSamples, verified against stock.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN color_get_value :NEAR
EXTERN remap_time_selection :NEAR
EXTERN time_array_set :NEAR
EXTERN color_insert_key :NEAR
EXTERN color_find_or_add_key :NEAR
EXTERN color_array_set :NEAR
EXTERN int_array_set :NEAR
EXTERN iterator_add_layer :NEAR
EXTERN iterator_add_key_time :NEAR
EXTERN tree_last :NEAR
EXTERN tree_first :NEAR
EXTERN time_scale :NEAR
EXTERN interpolation_factor :NEAR
EXTERN tree_prev :NEAR
EXTERN tree_next :NEAR
EXTERN tree_remove_all :NEAR
EXTERN check_cookie :NEAR
EXTERN data_model :DWORD
EXTERN color_class_type :DWORD
EXTERN float_one :DWORD
EXTERN float_epsilon :DWORD
EXTERN __imp__g_pMemAlloc :DWORD
EXTERN time_less :NEAR
EXTERN security_cookie :DWORD
.code
PUBLIC color_paste_rescale
color_paste_rescale PROC
    push ebp
    mov ebp, esp
    sub esp, 074h
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov edx, dword ptr [ebp + 014h]
    push ebx
    mov ebx, dword ptr [ebp + 010h]
    mov eax, ecx
    cmp dword ptr [eax + 068h], 2
    mov ecx, dword ptr [ebp + 0ch]
    push esi
    mov esi, dword ptr [ebp + 018h]
    mov dword ptr [ebp - 048h], edx
    mov dl, byte ptr [ebp + 020h]
    push edi
    mov edi, dword ptr [ebp + 8]
    mov dword ptr [ebp - 038h], eax
    mov dword ptr [ebp - 028h], ecx
    mov dword ptr [ebp - 020h], esi
    mov byte ptr [ebp - 015h], dl
    jl near ptr L105BBC08
    test ecx, ecx
    je near ptr L105BBC08
    mov edx, dword ptr [color_class_type]
    push ecx
    mov eax, esp
    mov dword ptr [eax], edx
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 010h]
    call edx
    test al, al
    je near ptr L105BBC08
    test edi, edi
    je short L105BB5EE
    push ecx
    mov ecx, dword ptr [color_class_type]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [edi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, edi
    call eax
    test al, al
    jne short L105BB5F0
L105BB5EE:
    xor edi, edi
L105BB5F0:
    mov dword ptr [ebp - 02ch], edi
    test ebx, ebx
    je short L105BB60F
    push ecx
    mov ecx, dword ptr [color_class_type]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [ebx]
    mov eax, dword ptr [edx + 010h]
    mov ecx, ebx
    call eax
    test al, al
    jne short L105BB611
L105BB60F:
    xor ebx, ebx
L105BB611:
    mov ecx, dword ptr [ebp - 048h]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [ecx + 4]
    sub edx, eax
    mov dword ptr [ebp - 010h], edx
    mov edx, dword ptr [ecx + 8]
    mov ecx, dword ptr [ecx + 0ch]
    sub edx, eax
    sub ecx, eax
    mov eax, dword ptr [esi]
    mov dword ptr [ebp - 014h], 0
    mov dword ptr [ebp - 0ch], edx
    mov dword ptr [ebp - 8], ecx
    cmp eax, dword ptr [esi + 4]
    je short L105BB640
    mov eax, esi
    jmp short L105BB647
L105BB640:
    dec eax
    mov dword ptr [ebp - 01ch], eax
    lea eax, [ebp - 01ch]
L105BB647:
    mov eax, dword ptr [eax]
    push 0
    push 0
    push eax
    mov ecx, edi
    mov dword ptr [ebp - 030h], eax
    call color_get_value
    mov ecx, dword ptr [ebp - 030h]
    push eax
    push ecx
    mov ecx, ebx
    call color_insert_key
    mov ecx, dword ptr [esi + 0ch]
    lea eax, [esi + 0ch]
    cmp ecx, dword ptr [esi + 8]
    jne short L105BB676
    inc ecx
    mov dword ptr [ebp - 01ch], ecx
    lea eax, [ebp - 01ch]
L105BB676:
    mov esi, dword ptr [eax]
    push 0
    push 0
    push esi
    mov ecx, edi
    call color_get_value
    push eax
    push esi
    mov ecx, ebx
    call color_insert_key
    mov eax, dword ptr [ebp - 020h]
    mov ecx, dword ptr [eax + 040h]
    mov edx, dword ptr [ebp - 030h]
    mov dword ptr [ebp - 03ch], ecx
    mov ecx, dword ptr [ebp - 028h]
    xor eax, eax
    xor esi, esi
    push eax
    mov dword ptr [ebp - 01ch], edx
    mov dl, byte ptr [ebp - 015h]
    mov dword ptr [ebp - 068h], ecx
    push ecx
    lea ecx, [ebp - 06ch]
    mov byte ptr [ebp - 06ch], dl
    mov dword ptr [ebp - 064h], OFFSET time_less
    mov dword ptr [ebp - 060h], esi
    mov dword ptr [ebp - 05ch], esi
    mov dword ptr [ebp - 058h], esi
    mov dword ptr [ebp - 054h], 0ffffh
    mov dword ptr [ebp - 050h], 0ffffffffh
    mov dword ptr [ebp - 04ch], esi
    call iterator_add_layer
    cmp dword ptr [edi + 074h], esi
    jle short L105BB716
    db 08dh, 064h, 024h, 000h ; alignment lea esp, [esp]
L105BB6E0:
    mov eax, dword ptr [edi + 068h]
    mov edx, dword ptr [ebp - 020h]
    mov eax, dword ptr [eax + esi*4]
    lea ecx, [ebp - 014h]
    push ecx
    push edx
    push eax
    lea eax, [ebp - 028h]
    push eax
    call remap_time_selection
    mov eax, dword ptr [ebp - 028h]
    add esp, 010h
    test eax, eax
    js short L105BB710
    cmp eax, dword ptr [ebp - 8]
    jg short L105BB710
    push eax
    lea ecx, [ebp - 06ch]
    call iterator_add_key_time
L105BB710:
    inc esi
    cmp esi, dword ptr [edi + 074h]
    jl short L105BB6E0
L105BB716:
    cmp word ptr [ebp - 052h], 0
    jbe near ptr L105BBA53
    cmp byte ptr [ebp - 06ch], 0
    lea ecx, [ebp - 064h]
    je short L105BB731
    call tree_last
    jmp short L105BB736
L105BB731:
    call tree_first
L105BB736:
    movzx eax, ax
    movzx eax, ax
    mov dword ptr [ebp - 030h], eax
    cmp eax, 0ffffh
    je near ptr L105BBA53
    db 08dh, 09bh, 000h, 000h, 000h, 000h ; alignment lea ebx, [ebx]
L105BB750:
    mov edx, dword ptr [ebp - 060h]
    movzx eax, ax
    lea ecx, [eax + eax*2]
    mov esi, dword ptr [edx + ecx*4 + 8]
    mov ecx, dword ptr [ebp - 068h]
    push esi
    call color_get_value
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 040h], eax
    mov eax, 1
    cmp esi, dword ptr [ebp - 010h]
    jge short L105BB781
    test esi, esi
    jle near ptr L105BBA1F
    xor eax, eax
    jmp short L105BB794
L105BB781:
    cmp esi, dword ptr [ebp - 0ch]
    jle short L105BB794
    cmp esi, dword ptr [ebp - 8]
    jge near ptr L105BBA1F
    mov eax, 2
L105BB794:
    cmp byte ptr [ebp - 015h], 0
    je short L105BB7A3
    mov edi, 2
    sub edi, eax
    jmp short L105BB7A5
L105BB7A3:
    mov edi, eax
L105BB7A5:
    mov ecx, dword ptr [ebp + eax*4 - 014h]
    mov edx, dword ptr [ebp - 020h]
    cmp eax, 1
    mov eax, dword ptr [ebp + eax*4 - 010h]
    sete byte ptr [ebp - 016h]
    sub eax, ecx
    mov dword ptr [ebp - 024h], ecx
    mov ecx, dword ptr [edx + edi*4 + 4]
    sub ecx, dword ptr [edx + edi*4]
    cmp byte ptr [ebp - 016h], 0
    jne short L105BB7D1
    test ecx, ecx
    je near ptr L105BBA1F
L105BB7D1:
    cmp esi, dword ptr [ebp - 010h]
    jne short L105BB7E9
    cmp byte ptr [ebp - 015h], 0
    lea eax, [edx + 8]
    jne short L105BB7E2
    lea eax, [edx + 4]
L105BB7E2:
    mov esi, dword ptr [eax]
    jmp near ptr L105BB99D
L105BB7E9:
    cmp esi, dword ptr [ebp - 0ch]
    jne short L105BB801
    cmp byte ptr [ebp - 015h], 0
    lea eax, [edx + 4]
    jne short L105BB7FA
    lea eax, [edx + 8]
L105BB7FA:
    mov esi, dword ptr [eax]
    jmp near ptr L105BB99D
L105BB801:
    sub esi, dword ptr [ebp - 024h]
    movss xmm1, dword ptr [float_one]
    xorps xmm0, xmm0
    xorps xmm2, xmm2
    cvtsi2ss xmm0, esi
    mulss xmm0, dword ptr [float_epsilon]
    cvtsi2ss xmm2, eax
    mulss xmm2, dword ptr [float_epsilon]
    divss xmm0, xmm2
    comiss xmm0, xmm1
    jbe short L105BB836
    movaps xmm0, xmm1
L105BB836:
    cmp byte ptr [ebp - 015h], 0
    movss dword ptr [ebp - 034h], xmm0
    je short L105BB84D
    subss xmm1, xmm0
    movaps xmm0, xmm1
    movss dword ptr [ebp - 034h], xmm0
L105BB84D:
    push ecx
    mov dword ptr [ebp - 024h], ecx
    lea ecx, [ebp - 070h]
    movss dword ptr [esp], xmm0
    push ecx
    lea ecx, [ebp - 024h]
    call time_scale
    mov edx, dword ptr [ebp - 020h]
    mov esi, dword ptr [edx + edi*4]
    add esi, dword ptr [ebp - 024h]
    mov eax, dword ptr [ebp - 01ch]
    inc eax
    cmp esi, eax
    cmovl esi, eax
    mov eax, edx
    mov eax, dword ptr [eax + edi*4 + 4]
    lea ecx, [eax - 1]
    cmp esi, ecx
    jle short L105BB884
    lea esi, [eax - 1]
L105BB884:
    cmp byte ptr [ebp + 01ch], 0
    je near ptr L105BB99D
    cmp byte ptr [ebp - 016h], 0
    jne near ptr L105BB99D
    mov eax, dword ptr [ebp - 020h]
    movss xmm0, dword ptr [ebp - 034h]
    xor edx, edx
    test edi, edi
    setne dl
    mov ecx, dword ptr [eax + edx*4 + 010h]
    push ecx
    push ecx
    movss dword ptr [esp], xmm0
    call interpolation_factor
    fstp dword ptr [ebp - 034h]
    mov ecx, dword ptr [ebp - 02ch]
    add esp, 8
    push esi
    call color_get_value
    mov eax, dword ptr [eax]
    test edi, edi
    jne short L105BB8D3
    movss xmm0, dword ptr [ebp - 034h]
    jmp short L105BB8E0
L105BB8D3:
    movss xmm0, dword ptr [float_one]
    subss xmm0, dword ptr [ebp - 034h]
L105BB8E0:
    mov ecx, dword ptr [ebp - 040h]
    movss xmm1, dword ptr [float_one]
    xorps xmm2, xmm2
    movzx edx, cl
    cvtsi2ss xmm2, edx
    mulss xmm2, xmm0
    xorps xmm3, xmm3
    movzx edx, al
    cvtsi2ss xmm3, edx
    subss xmm1, xmm0
    mulss xmm3, xmm1
    addss xmm2, xmm3
    cvttss2si edx, xmm2
    mov byte ptr [ebp - 044h], dl
    xorps xmm2, xmm2
    mov edx, eax
    shr edx, 8
    movzx edx, dl
    cvtsi2ss xmm2, edx
    mulss xmm2, xmm1
    movzx ecx, ch
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    mulss xmm3, xmm0
    addss xmm2, xmm3
    cvttss2si edx, xmm2
    mov ecx, eax
    shr ecx, 010h
    mov byte ptr [ebp - 043h], dl
    movzx edx, cl
    movzx ecx, byte ptr [ebp - 03eh]
    xorps xmm2, xmm2
    cvtsi2ss xmm2, edx
    mulss xmm2, xmm1
    xorps xmm3, xmm3
    cvtsi2ss xmm3, ecx
    mulss xmm3, xmm0
    addss xmm2, xmm3
    cvttss2si edx, xmm2
    shr eax, 018h
    xorps xmm2, xmm2
    cvtsi2ss xmm2, eax
    movzx eax, byte ptr [ebp - 03dh]
    mulss xmm2, xmm1
    xorps xmm1, xmm1
    cvtsi2ss xmm1, eax
    mulss xmm1, xmm0
    addss xmm2, xmm1
    cvttss2si ecx, xmm2
    mov byte ptr [ebp - 042h], dl
    mov byte ptr [ebp - 041h], cl
    mov edx, dword ptr [ebp - 044h]
    mov dword ptr [ebp - 040h], edx
L105BB99D:
    mov eax, dword ptr [ebp - 040h]
    mov edx, dword ptr [ebx]
    mov dword ptr [ebp - 028h], eax
    mov eax, dword ptr [edx + 0cch]
    mov ecx, ebx
    mov dword ptr [ebp - 01ch], 0
    mov dword ptr [ebp - 024h], esi
    call eax
    mov edx, dword ptr [ebp - 024h]
    xor eax, eax
    push eax
    lea ecx, [ebp - 028h]
    push ecx
    push eax
    push edx
    mov ecx, ebx
    call color_find_or_add_key
    mov edi, eax
    lea eax, [ebp - 024h]
    push eax
    push edi
    lea ecx, [ebx + 068h]
    call time_array_set
    lea ecx, [ebp - 028h]
    push ecx
    push edi
    lea ecx, [ebx + 098h]
    call color_array_set
    mov eax, dword ptr [ebx + 05ch]
    test eax, eax
    je short L105BBA1C
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L105BBA1C
    lea eax, [ebp - 01ch]
    push eax
    push edi
    lea ecx, [ebx + 080h]
    call int_array_set
L105BBA1C:
    mov dword ptr [ebp - 01ch], esi
L105BBA1F:
    cmp byte ptr [ebp - 06ch], 0
    je short L105BBA33
    mov ecx, dword ptr [ebp - 030h]
    push ecx
    lea ecx, [ebp - 064h]
    call tree_prev
    jmp short L105BBA3F
L105BBA33:
    mov edx, dword ptr [ebp - 030h]
    push edx
    lea ecx, [ebp - 064h]
    call tree_next
L105BBA3F:
    movzx eax, ax
    mov dword ptr [ebp - 030h], eax
    cmp eax, 0ffffh
    jne near ptr L105BB750
    mov edi, dword ptr [ebp - 02ch]
L105BBA53:
    cmp dword ptr [ebp - 03ch], 7
    je near ptr L105BBB33
    cmp dword ptr [edi + 074h], 0
    mov dword ptr [ebp - 02ch], 0
    jle near ptr L105BBB33
    mov edi, edi
L105BBA70:
    mov eax, dword ptr [edi + 068h]
    mov ecx, dword ptr [ebp - 02ch]
    mov esi, dword ptr [eax + ecx*4]
    mov eax, dword ptr [ebp - 020h]
    lea edx, [ebp - 014h]
    push edx
    push eax
    lea ecx, [ebp - 03ch]
    push esi
    push ecx
    call remap_time_selection
    mov eax, dword ptr [ebp - 03ch]
    add esp, 010h
    test eax, eax
    jle short L105BBA9C
    mov ecx, ebx
    cmp eax, dword ptr [ebp - 8]
    jl short L105BBA9E
L105BBA9C:
    mov ecx, edi
L105BBA9E:
    push esi
    call color_get_value
    mov eax, dword ptr [eax]
    mov edx, dword ptr [ebx]
    mov dword ptr [ebp - 028h], eax
    mov eax, dword ptr [edx + 0cch]
    mov ecx, ebx
    mov dword ptr [ebp - 024h], 0
    mov dword ptr [ebp - 01ch], esi
    call eax
    mov edx, dword ptr [ebp - 01ch]
    push 0
    lea ecx, [ebp - 028h]
    push ecx
    xor eax, eax
    push eax
    push edx
    mov ecx, ebx
    call color_find_or_add_key
    mov esi, eax
    lea eax, [ebp - 01ch]
    push eax
    push esi
    lea ecx, [ebx + 068h]
    call time_array_set
    lea ecx, [ebp - 028h]
    push ecx
    push esi
    lea ecx, [ebx + 098h]
    call color_array_set
    mov eax, dword ptr [ebx + 05ch]
    test eax, eax
    je short L105BBB23
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L105BBB23
    lea eax, [ebp - 024h]
    push eax
    push esi
    lea ecx, [ebx + 080h]
    call int_array_set
L105BBB23:
    mov eax, dword ptr [ebp - 02ch]
    inc eax
    mov dword ptr [ebp - 02ch], eax
    cmp eax, dword ptr [edi + 074h]
    jl near ptr L105BBA70
L105BBB33:
    mov ecx, dword ptr [ebp - 038h]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 0f8h]
    call eax
    test eax, eax
    jle near ptr L105BBBCD
    mov edi, dword ptr [ebp - 038h]
    add edi, 084h
    mov dword ptr [ebp - 038h], eax
L105BBB54:
    mov ebx, dword ptr [edi + 0ch]
    test ebx, ebx
    jle short L105BBBC5
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 0f4h]
    call eax
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov byte ptr [ebp - 070h], al
    mov eax, dword ptr [edx + 0f0h]
    push 1
    call eax
    xor esi, esi
    test ebx, ebx
    jle short L105BBBB1
L105BBB86:
    mov ecx, dword ptr [edi]
    mov eax, dword ptr [ecx + esi*4]
    mov edx, dword ptr [ebp - 020h]
    mov ecx, dword ptr [ebp - 048h]
    push edx
    push ecx
    push eax
    lea edx, [ebp - 03ch]
    push edx
    call remap_time_selection
    add esp, 010h
    lea eax, [ebp - 03ch]
    push eax
    push esi
    mov ecx, edi
    call time_array_set
    inc esi
    cmp esi, ebx
    jl short L105BBB86
L105BBBB1:
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [ebp - 070h]
    mov edx, dword ptr [edx + 0f0h]
    push eax
    call edx
L105BBBC5:
    add edi, 018h
    dec dword ptr [ebp - 038h]
    jne short L105BBB54
L105BBBCD:
    lea ecx, [ebp - 064h]
    call tree_remove_all
    cmp dword ptr [ebp - 058h], 0
    jl short L105BBC08
    mov eax, dword ptr [ebp - 060h]
    test eax, eax
    je short L105BBC08
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
    xor eax, eax
    test eax, eax
    je short L105BBC08
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
L105BBC08:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call check_cookie
    mov esp, ebp
    pop ebp
    ret 01ch
color_paste_rescale ENDP
END


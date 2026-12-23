.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN amount_for_time :NEAR
EXTERN float_one :DWORD
EXTERN color_get_key_value :NEAR
EXTERN color_get_value :NEAR
EXTERN color_interpolate :NEAR
EXTERN color_set_key :NEAR
EXTERN color_key_guard :DWORD
EXTERN color_key_default :DWORD
EXTERN color_find_or_add_key :NEAR
EXTERN time_array_set :NEAR
EXTERN color_array_set :NEAR
EXTERN data_model :DWORD
EXTERN int_array_set :NEAR
EXTERN element_framework :DWORD
EXTERN loglayer_class_type :DWORD
EXTERN color_mask_against_layer :NEAR
.code
PUBLIC color_blend_two_layers
color_blend_two_layers PROC
L1058E0F0:
    push ebp
L1058E0F1:
    mov ebp, esp
L1058E0F3:
    sub esp, 020h
L1058E0F6:
    cmp dword ptr [ebp + 0ch], 0
L1058E0FA:
    push ebx
L1058E0FB:
    push esi
L1058E0FC:
    push edi
L1058E0FD:
    mov dword ptr [ebp - 014h], ecx
L1058E100:
    je near ptr L1058E628
L1058E106:
    mov eax, dword ptr [ebp + 8]
L1058E109:
    test eax, eax
L1058E10B:
    je near ptr L1058E628
L1058E111:
    mov esi, dword ptr [ebp + 010h]
L1058E114:
    test esi, esi
L1058E116:
    je near ptr L1058E628
L1058E11C:
    cmp byte ptr [ebp + 018h], 0
L1058E120:
    mov ebx, dword ptr [ebp + 014h]
L1058E123:
    mov ecx, dword ptr [ebx + 040h]
L1058E126:
    mov dword ptr [ebp - 0ch], ecx
L1058E129:
    mov ecx, dword ptr [eax + 074h]
L1058E12C:
    mov dword ptr [ebp - 8], ecx
L1058E12F:
    je near ptr L1058E1F8
L1058E135:
    xor eax, eax
L1058E137:
    mov dword ptr [ebp + 018h], eax
L1058E13A:
    test ecx, ecx
L1058E13C:
    jle near ptr L1058E1F8
L1058E142:
    mov edx, dword ptr [ebp + 8]
L1058E145:
    mov edx, dword ptr [edx + 068h]
L1058E148:
    mov edi, dword ptr [edx + eax*4]
L1058E14B:
    cmp edi, dword ptr [ebx]
L1058E14D:
    jl near ptr L1058E1EC
L1058E153:
    cmp edi, dword ptr [ebx + 0ch]
L1058E156:
    jg near ptr L1058E1F8
L1058E15C:
    cmp byte ptr [ebp + 01ch], 0
L1058E160:
    je short L1058E178
L1058E162:
    lea eax, [ebx + 010h]
L1058E165:
    push eax
L1058E166:
    push ebx
L1058E167:
    push edi
L1058E168:
    call amount_for_time
L1058E16D:
    fstp dword ptr [ebp + 010h]
L1058E170:
    mov eax, dword ptr [ebp + 018h]
L1058E173:
    add esp, 0ch
L1058E176:
    jmp short L1058E185
L1058E178:
    movss xmm0, dword ptr [float_one]
L1058E180:
    movss dword ptr [ebp + 010h], xmm0
L1058E185:
    movss xmm0, dword ptr [ebx + 01ch]
L1058E18A:
    mov ecx, dword ptr [ebp + 8]
L1058E18D:
    push eax
L1058E18E:
    movss dword ptr [ebp - 018h], xmm0
L1058E193:
    call color_get_key_value
L1058E198:
    mov ecx, dword ptr [eax]
L1058E19A:
    mov dword ptr [ebp - 4], ecx
L1058E19D:
    mov ecx, dword ptr [ebp + 0ch]
L1058E1A0:
    push edi
L1058E1A1:
    call color_get_value
L1058E1A6:
    mov edx, dword ptr [eax]
L1058E1A8:
    mov eax, dword ptr [ebp - 0ch]
L1058E1AB:
    movss xmm0, dword ptr [ebp - 018h]
L1058E1B0:
    mulss xmm0, dword ptr [ebp + 010h]
L1058E1B5:
    push eax
L1058E1B6:
    lea ecx, [ebp - 010h]
L1058E1B9:
    push ecx
L1058E1BA:
    mov dword ptr [ebp - 010h], edx
L1058E1BD:
    lea edx, [ebp - 4]
L1058E1C0:
    push edx
L1058E1C1:
    push ecx
L1058E1C2:
    lea eax, [ebp - 01ch]
L1058E1C5:
    movss dword ptr [esp], xmm0
L1058E1CA:
    push eax
L1058E1CB:
    call color_interpolate
L1058E1D0:
    add edi, dword ptr [ebp + 024h]
L1058E1D3:
    add esp, 014h
L1058E1D6:
    push 0
L1058E1D8:
    push 0
L1058E1DA:
    lea edx, [ebp - 01ch]
L1058E1DD:
    push edx
L1058E1DE:
    push edi
L1058E1DF:
    mov ecx, esi
L1058E1E1:
    call color_set_key
L1058E1E6:
    mov eax, dword ptr [ebp + 018h]
L1058E1E9:
    mov ecx, dword ptr [ebp - 8]
L1058E1EC:
    inc eax
L1058E1ED:
    mov dword ptr [ebp + 018h], eax
L1058E1F0:
    cmp eax, ecx
L1058E1F2:
    jl near ptr L1058E142
L1058E1F8:
    mov eax, dword ptr [ebp + 0ch]
L1058E1FB:
    mov ecx, dword ptr [eax + 074h]
L1058E1FE:
    xor eax, eax
L1058E200:
    mov dword ptr [ebp - 8], ecx
L1058E203:
    mov dword ptr [ebp + 018h], eax
L1058E206:
    test ecx, ecx
L1058E208:
    jle near ptr L1058E405
L1058E20E:
    mov edi, edi
L1058E210:
    mov ecx, dword ptr [ebp + 0ch]
L1058E213:
    mov edx, dword ptr [ecx + 068h]
L1058E216:
    mov ecx, dword ptr [ebp + 024h]
L1058E219:
    add eax, eax
L1058E21B:
    add eax, eax
L1058E21D:
    mov dword ptr [ebp - 018h], eax
L1058E220:
    mov eax, dword ptr [edx + eax]
L1058E223:
    lea edi, [ecx + eax]
L1058E226:
    mov dword ptr [ebp - 01ch], eax
L1058E229:
    cmp edi, dword ptr [ebx]
L1058E22B:
    jl near ptr L1058E3F5
L1058E231:
    cmp edi, dword ptr [ebx + 0ch]
L1058E234:
    jg near ptr L1058E405
L1058E23A:
    cmp byte ptr [ebp + 01ch], 0
L1058E23E:
    je short L1058E256
L1058E240:
    lea edx, [ebx + 010h]
L1058E243:
    push edx
L1058E244:
    push ebx
L1058E245:
    push edi
L1058E246:
    call amount_for_time
L1058E24B:
    fstp dword ptr [ebp - 010h]
L1058E24E:
    mov eax, dword ptr [ebp - 01ch]
L1058E251:
    add esp, 0ch
L1058E254:
    jmp short L1058E263
L1058E256:
    movss xmm0, dword ptr [float_one]
L1058E25E:
    movss dword ptr [ebp - 010h], xmm0
L1058E263:
    movss xmm0, dword ptr [ebx + 01ch]
L1058E268:
    mov ecx, dword ptr [ebp + 8]
L1058E26B:
    push eax
L1058E26C:
    movss dword ptr [ebp - 020h], xmm0
L1058E271:
    call color_get_value
L1058E276:
    mov eax, dword ptr [eax]
L1058E278:
    mov ecx, dword ptr [ebp + 0ch]
L1058E27B:
    mov edx, dword ptr [ecx]
L1058E27D:
    mov dword ptr [ebp - 4], eax
L1058E280:
    mov eax, dword ptr [edx + 0d0h]
L1058E286:
    call eax
L1058E288:
    test al, al
L1058E28A:
    jne short L1058E29A
L1058E28C:
    mov ecx, dword ptr [ebp + 0ch]
L1058E28F:
    mov eax, dword ptr [ecx + 098h]
L1058E295:
    add eax, dword ptr [ebp - 018h]
L1058E298:
    jmp short L1058E2B9
L1058E29A:
    test byte ptr [color_key_guard], 1
L1058E2A1:
    jne short L1058E2B4
L1058E2A3:
    or dword ptr [color_key_guard], 1
L1058E2AA:
    mov dword ptr [color_key_default], 0
L1058E2B4:
    mov eax, OFFSET color_key_default
L1058E2B9:
    mov eax, dword ptr [eax]
L1058E2BB:
    mov ecx, dword ptr [ebp - 4]
L1058E2BE:
    movss xmm1, dword ptr [ebp - 020h]
L1058E2C3:
    mulss xmm1, dword ptr [ebp - 010h]
L1058E2C8:
    movss xmm0, dword ptr [float_one]
L1058E2D0:
    xorps xmm2, xmm2
L1058E2D3:
    movzx edx, cl
L1058E2D6:
    cvtsi2ss xmm2, edx
L1058E2DA:
    movzx edx, al
L1058E2DD:
    xorps xmm3, xmm3
L1058E2E0:
    cvtsi2ss xmm3, edx
L1058E2E4:
    mulss xmm3, xmm1
L1058E2E8:
    subss xmm0, xmm1
L1058E2EC:
    mulss xmm2, xmm0
L1058E2F0:
    addss xmm2, xmm3
L1058E2F4:
    cvttss2si edx, xmm2
L1058E2F8:
    mov byte ptr [ebp + 010h], dl
L1058E2FB:
    mov edx, eax
L1058E2FD:
    xorps xmm2, xmm2
L1058E300:
    shr edx, 8
L1058E303:
    movzx ecx, ch
L1058E306:
    movzx edx, dl
L1058E309:
    cvtsi2ss xmm2, edx
L1058E30D:
    mulss xmm2, xmm1
L1058E311:
    xorps xmm3, xmm3
L1058E314:
    cvtsi2ss xmm3, ecx
L1058E318:
    mulss xmm3, xmm0
L1058E31C:
    addss xmm2, xmm3
L1058E320:
    cvttss2si edx, xmm2
L1058E324:
    mov ecx, eax
L1058E326:
    shr ecx, 010h
L1058E329:
    mov byte ptr [ebp + 011h], dl
L1058E32C:
    movzx edx, cl
L1058E32F:
    movzx ecx, byte ptr [ebp - 2]
L1058E333:
    xorps xmm2, xmm2
L1058E336:
    cvtsi2ss xmm2, edx
L1058E33A:
    mulss xmm2, xmm1
L1058E33E:
    xorps xmm3, xmm3
L1058E341:
    cvtsi2ss xmm3, ecx
L1058E345:
    mulss xmm3, xmm0
L1058E349:
    addss xmm2, xmm3
L1058E34D:
    cvttss2si edx, xmm2
L1058E351:
    shr eax, 018h
L1058E354:
    xorps xmm2, xmm2
L1058E357:
    cvtsi2ss xmm2, eax
L1058E35B:
    movzx eax, byte ptr [ebp - 1]
L1058E35F:
    mulss xmm2, xmm1
L1058E363:
    xorps xmm1, xmm1
L1058E366:
    cvtsi2ss xmm1, eax
L1058E36A:
    mulss xmm1, xmm0
L1058E36E:
    mov byte ptr [ebp + 012h], dl
L1058E371:
    mov edx, dword ptr [esi]
L1058E373:
    mov eax, dword ptr [edx + 0cch]
L1058E379:
    addss xmm2, xmm1
L1058E37D:
    cvttss2si ecx, xmm2
L1058E381:
    mov byte ptr [ebp + 013h], cl
L1058E384:
    mov ecx, esi
L1058E386:
    mov dword ptr [ebp - 01ch], 0
L1058E38D:
    mov dword ptr [ebp - 4], edi
L1058E390:
    call eax
L1058E392:
    mov edx, dword ptr [ebp - 4]
L1058E395:
    xor eax, eax
L1058E397:
    push eax
L1058E398:
    lea ecx, [ebp + 010h]
L1058E39B:
    push ecx
L1058E39C:
    push eax
L1058E39D:
    push edx
L1058E39E:
    mov ecx, esi
L1058E3A0:
    call color_find_or_add_key
L1058E3A5:
    mov edi, eax
L1058E3A7:
    lea eax, [ebp - 4]
L1058E3AA:
    push eax
L1058E3AB:
    push edi
L1058E3AC:
    lea ecx, [esi + 068h]
L1058E3AF:
    call time_array_set
L1058E3B4:
    lea ecx, [ebp + 010h]
L1058E3B7:
    push ecx
L1058E3B8:
    push edi
L1058E3B9:
    lea ecx, [esi + 098h]
L1058E3BF:
    call color_array_set
L1058E3C4:
    mov eax, dword ptr [esi + 05ch]
L1058E3C7:
    test eax, eax
L1058E3C9:
    je short L1058E3F5
L1058E3CB:
    mov ecx, dword ptr [data_model]
L1058E3D1:
    mov edx, dword ptr [ecx]
L1058E3D3:
    mov eax, dword ptr [eax + 078h]
L1058E3D6:
    mov edx, dword ptr [edx + 048h]
L1058E3D9:
    push eax
L1058E3DA:
    call edx
L1058E3DC:
    test eax, eax
L1058E3DE:
    setne al
L1058E3E1:
    test al, al
L1058E3E3:
    je short L1058E3F5
L1058E3E5:
    lea eax, [ebp - 01ch]
L1058E3E8:
    push eax
L1058E3E9:
    push edi
L1058E3EA:
    lea ecx, [esi + 080h]
L1058E3F0:
    call int_array_set
L1058E3F5:
    mov eax, dword ptr [ebp + 018h]
L1058E3F8:
    inc eax
L1058E3F9:
    mov dword ptr [ebp + 018h], eax
L1058E3FC:
    cmp eax, dword ptr [ebp - 8]
L1058E3FF:
    jl near ptr L1058E210
L1058E405:
    mov ecx, dword ptr [element_framework]
L1058E40B:
    mov edx, dword ptr [ecx]
L1058E40D:
    mov eax, dword ptr [edx + 020h]
L1058E410:
    call eax
L1058E412:
    test eax, eax
L1058E414:
    jne short L1058E42E
L1058E416:
    mov edx, dword ptr [esi]
L1058E418:
    movss xmm0, dword ptr [ebx + 020h]
L1058E41D:
    push eax
L1058E41E:
    mov eax, dword ptr [edx + 098h]
L1058E424:
    push ecx
L1058E425:
    mov ecx, esi
L1058E427:
    movss dword ptr [esp], xmm0
L1058E42C:
    call eax
L1058E42E:
    cmp byte ptr [ebp + 020h], 0
L1058E432:
    je near ptr L1058E5DE
L1058E438:
    mov dword ptr [ebp + 020h], 0
L1058E43F:
    jmp short L1058E444
L1058E441:
    mov ebx, dword ptr [ebp + 014h]
L1058E444:
    cmp byte ptr [ebp + 01ch], 0
L1058E448:
    mov ecx, dword ptr [ebp + 020h]
L1058E44B:
    mov edi, dword ptr [ebx + ecx*4]
L1058E44E:
    je short L1058E463
L1058E450:
    lea edx, [ebx + 010h]
L1058E453:
    push edx
L1058E454:
    push ebx
L1058E455:
    push edi
L1058E456:
    call amount_for_time
L1058E45B:
    fstp dword ptr [ebp + 010h]
L1058E45E:
    add esp, 0ch
L1058E461:
    jmp short L1058E470
L1058E463:
    movss xmm0, dword ptr [float_one]
L1058E46B:
    movss dword ptr [ebp + 010h], xmm0
L1058E470:
    mov ecx, dword ptr [ebp + 8]
L1058E473:
    mov eax, edi
L1058E475:
    sub eax, dword ptr [ebp + 024h]
L1058E478:
    push eax
L1058E479:
    call color_get_value
L1058E47E:
    mov ebx, dword ptr [eax]
L1058E480:
    mov ecx, dword ptr [ebp + 0ch]
L1058E483:
    mov eax, edi
L1058E485:
    sub eax, dword ptr [ebp + 024h]
L1058E488:
    mov dword ptr [ebp - 010h], ebx
L1058E48B:
    push eax
L1058E48C:
    call color_get_value
L1058E491:
    mov eax, dword ptr [eax]
L1058E493:
    mov ecx, dword ptr [ebp + 014h]
L1058E496:
    movss xmm0, dword ptr [ecx + 01ch]
L1058E49B:
    mulss xmm0, dword ptr [ebp + 010h]
L1058E4A0:
    movss xmm1, dword ptr [float_one]
L1058E4A8:
    xorps xmm2, xmm2
L1058E4AB:
    movzx edx, al
L1058E4AE:
    cvtsi2ss xmm2, edx
L1058E4B2:
    mulss xmm2, xmm0
L1058E4B6:
    xorps xmm3, xmm3
L1058E4B9:
    subss xmm1, xmm0
L1058E4BD:
    movzx ecx, bl
L1058E4C0:
    cvtsi2ss xmm3, ecx
L1058E4C4:
    mulss xmm3, xmm1
L1058E4C8:
    addss xmm2, xmm3
L1058E4CC:
    cvttss2si edx, xmm2
L1058E4D0:
    mov ecx, eax
L1058E4D2:
    shr ecx, 8
L1058E4D5:
    xorps xmm2, xmm2
L1058E4D8:
    mov byte ptr [ebp + 018h], dl
L1058E4DB:
    movzx edx, cl
L1058E4DE:
    cvtsi2ss xmm2, edx
L1058E4E2:
    mulss xmm2, xmm0
L1058E4E6:
    xorps xmm3, xmm3
L1058E4E9:
    movzx ecx, bh
L1058E4EC:
    cvtsi2ss xmm3, ecx
L1058E4F0:
    mulss xmm3, xmm1
L1058E4F4:
    addss xmm2, xmm3
L1058E4F8:
    cvttss2si edx, xmm2
L1058E4FC:
    mov ecx, eax
L1058E4FE:
    shr ecx, 010h
L1058E501:
    mov byte ptr [ebp + 019h], dl
L1058E504:
    movzx edx, cl
L1058E507:
    movzx ecx, byte ptr [ebp - 0eh]
L1058E50B:
    xorps xmm2, xmm2
L1058E50E:
    cvtsi2ss xmm2, edx
L1058E512:
    mulss xmm2, xmm0
L1058E516:
    xorps xmm3, xmm3
L1058E519:
    cvtsi2ss xmm3, ecx
L1058E51D:
    mulss xmm3, xmm1
L1058E521:
    addss xmm2, xmm3
L1058E525:
    cvttss2si edx, xmm2
L1058E529:
    shr eax, 018h
L1058E52C:
    xorps xmm2, xmm2
L1058E52F:
    cvtsi2ss xmm2, eax
L1058E533:
    movzx eax, byte ptr [ebp - 0dh]
L1058E537:
    mulss xmm2, xmm0
L1058E53B:
    xorps xmm0, xmm0
L1058E53E:
    cvtsi2ss xmm0, eax
L1058E542:
    mulss xmm0, xmm1
L1058E546:
    mov byte ptr [ebp + 01ah], dl
L1058E549:
    mov edx, dword ptr [esi]
L1058E54B:
    mov eax, dword ptr [edx + 0cch]
L1058E551:
    addss xmm2, xmm0
L1058E555:
    cvttss2si ecx, xmm2
L1058E559:
    mov byte ptr [ebp + 01bh], cl
L1058E55C:
    mov ecx, esi
L1058E55E:
    mov dword ptr [ebp - 020h], 0
L1058E565:
    mov dword ptr [ebp - 010h], edi
L1058E568:
    call eax
L1058E56A:
    mov edx, dword ptr [ebp - 010h]
L1058E56D:
    push 0
L1058E56F:
    lea ecx, [ebp + 018h]
L1058E572:
    push ecx
L1058E573:
    xor eax, eax
L1058E575:
    push eax
L1058E576:
    push edx
L1058E577:
    mov ecx, esi
L1058E579:
    call color_find_or_add_key
L1058E57E:
    mov edi, eax
L1058E580:
    lea eax, [ebp - 010h]
L1058E583:
    push eax
L1058E584:
    push edi
L1058E585:
    lea ecx, [esi + 068h]
L1058E588:
    call time_array_set
L1058E58D:
    lea ecx, [ebp + 018h]
L1058E590:
    push ecx
L1058E591:
    push edi
L1058E592:
    lea ecx, [esi + 098h]
L1058E598:
    call color_array_set
L1058E59D:
    mov eax, dword ptr [esi + 05ch]
L1058E5A0:
    test eax, eax
L1058E5A2:
    je short L1058E5CE
L1058E5A4:
    mov ecx, dword ptr [data_model]
L1058E5AA:
    mov edx, dword ptr [ecx]
L1058E5AC:
    mov eax, dword ptr [eax + 078h]
L1058E5AF:
    mov edx, dword ptr [edx + 048h]
L1058E5B2:
    push eax
L1058E5B3:
    call edx
L1058E5B5:
    test eax, eax
L1058E5B7:
    setne al
L1058E5BA:
    test al, al
L1058E5BC:
    je short L1058E5CE
L1058E5BE:
    lea eax, [ebp - 020h]
L1058E5C1:
    push eax
L1058E5C2:
    push edi
L1058E5C3:
    lea ecx, [esi + 080h]
L1058E5C9:
    call int_array_set
L1058E5CE:
    mov eax, dword ptr [ebp + 020h]
L1058E5D1:
    inc eax
L1058E5D2:
    mov dword ptr [ebp + 020h], eax
L1058E5D5:
    cmp eax, 4
L1058E5D8:
    jl near ptr L1058E441
L1058E5DE:
    cmp dword ptr [ebp - 0ch], 7
L1058E5E2:
    je short L1058E628
L1058E5E4:
    mov ecx, dword ptr [ebp - 014h]
L1058E5E7:
    mov edx, dword ptr [ecx + 05ch]
L1058E5EA:
    mov eax, dword ptr [edx]
L1058E5EC:
    mov ecx, dword ptr [data_model]
L1058E5F2:
    mov edx, dword ptr [ecx]
L1058E5F4:
    push eax
L1058E5F5:
    mov eax, dword ptr [edx + 048h]
L1058E5F8:
    call eax
L1058E5FA:
    mov edi, eax
L1058E5FC:
    test edi, edi
L1058E5FE:
    je short L1058E618
L1058E600:
    push ecx
L1058E601:
    mov ecx, dword ptr [loglayer_class_type]
L1058E607:
    mov eax, esp
L1058E609:
    mov dword ptr [eax], ecx
L1058E60B:
    mov edx, dword ptr [edi]
L1058E60D:
    mov eax, dword ptr [edx + 010h]
L1058E610:
    mov ecx, edi
L1058E612:
    call eax
L1058E614:
    test al, al
L1058E616:
    jne short L1058E61A
L1058E618:
    xor edi, edi
L1058E61A:
    mov ecx, dword ptr [ebp - 0ch]
L1058E61D:
    push ecx
L1058E61E:
    mov ecx, dword ptr [ebp - 014h]
L1058E621:
    push edi
L1058E622:
    push esi
L1058E623:
    call color_mask_against_layer
L1058E628:
    pop edi
L1058E629:
    pop esi
L1058E62A:
    pop ebx
L1058E62B:
    mov esp, ebp
L1058E62D:
    pop ebp
L1058E62E:
    ret 020h
color_blend_two_layers ENDP
END

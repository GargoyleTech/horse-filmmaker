; Vector layer blend across a time selection, matching SFM VC10 code.
.686p
.xmm
.model flat
EXTERN ??0?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAE@HH@Z:NEAR
EXTERN ??0?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAE@HH@Z:NEAR
EXTERN ??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@54:BYTE
EXTERN ??_C@_05OENKALAF@Tools?$AA@:BYTE
EXTERN ??_C@_0DB@HKJGAIF@CDmeTypedLog?$DM?5T?5?$DO?3?3BlendLayersUs@:BYTE
EXTERN ?ExtractAnimValue@@YAXHPBTcompressed_value_t@@MAAM@Z:NEAR
EXTERN ?FindKey@CDmeLogLayer@@IBEHVDmeTime_t@@@Z:NEAR
EXTERN ?FindOrAddKey@?$CDmeTypedLogLayer@VVector@@@@QAEHVDmeTime_t@@0ABVVector@@H@Z:NEAR
EXTERN ?GetAmountForTime@@YAMVDmeTime_t@@ABUTimeSelection_t@@QBH@Z:NEAR
EXTERN ?GetValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@VDmeTime_t@@@Z:NEAR
EXTERN ?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z:NEAR
EXTERN ?Grow@?$CUtlMemory@VVector@@H@@QAEXH@Z:NEAR
EXTERN ?InsertBefore@?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAEHHABVVector@@@Z:NEAR
EXTERN ?InterleaveSampleTimes@@YAXAAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@HVDmeTime_t@@11@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@HV?$CDmaDataInternal@V?$CUtlVector@HV?$CUtlMemory@HH@@@@@@@@QAEXHABH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VVector@@V?$CDmaDataInternal@V?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@@@@QAEXHABVVector@@@Z:NEAR
EXTERN ?SetAllKeys@?$CDmeTypedLogLayer@VVector@@@@QAEXABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN ?g_pDataModel@@3PAVIDataModel@@A:BYTE
EXTERN ?g_pDmElementFramework@@3PAVIDmElementFramework@@A:BYTE
EXTERN ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A:BYTE
EXTERN @__security_check_cookie@4:NEAR
EXTERN ___security_cookie:BYTE
EXTERN __imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z:BYTE
EXTERN __imp_?ExitScope@CVProfile@@QAEXXZ:BYTE
EXTERN __imp__g_VProfCurrentProfile:BYTE
EXTERN __imp__g_pMemAlloc:BYTE
EXTERN __real@3f800000:BYTE
.code
PUBLIC _vector_blend_private
_vector_blend_private PROC
    push ebp
    mov ebp, esp
    sub esp, 09ch
    mov eax, dword ptr [___security_cookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 010h]
    mov ecx, dword ptr [__imp__g_VProfCurrentProfile]
    push ebx
    mov ebx, dword ptr [ebp + 014h]
    push esi
    mov esi, dword ptr [ebp + 8]
    push edi
    mov edi, dword ptr [ebp + 0ch]
    push 4
    push 0
    push OFFSET ??_C@_05OENKALAF@Tools?$AA@
    push 0
    push OFFSET ??_C@_0DB@HKJGAIF@CDmeTypedLog?$DM?5T?5?$DO?3?3BlendLayersUs@
    mov dword ptr [ebp - 040h], esi
    mov dword ptr [ebp - 028h], edi
    mov dword ptr [ebp - 060h], eax
    mov dword ptr [ebp - 05ch], ebx
    call dword ptr [__imp_?EnterScope@CVProfile@@QAEXPBDH0_NH@Z]
    test edi, edi
    je near ptr LA29
    mov edx, dword ptr [ebp - 060h]
    test edx, edx
    je near ptr LA29
    test ebx, ebx
    je near ptr LA29
    mov ecx, dword ptr [esi + 4]
    lea eax, [ecx - 1]
    cmp dword ptr [esi], eax
    jge short L073
    mov eax, esi
    jmp short L079
L073:
    mov dword ptr [ebp - 048h], eax
    lea eax, [ebp - 048h]
L079:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 014h], eax
    mov eax, dword ptr [esi + 8]
    mov dword ptr [ebp - 010h], ecx
    mov dword ptr [ebp - 0ch], eax
    inc eax
    cmp dword ptr [esi + 0ch], eax
    lea ecx, [esi + 0ch]
    jg short L096
    mov dword ptr [ebp - 048h], eax
    lea ecx, [ebp - 048h]
L096:
    mov ecx, dword ptr [ecx]
    mov esi, dword ptr [edx + 074h]
    mov edi, dword ptr [edi + 074h]
    mov dword ptr [ebp - 048h], esi
    add esi, edi
    push esi
    mov dword ptr [ebp - 8], ecx
    push 0
    lea ecx, [ebp - 03ch]
    mov dword ptr [ebp - 024h], edi
    call ??0?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAE@HH@Z
    push esi
    xor esi, esi
    push esi
    lea ecx, [ebp - 098h]
    call ??0?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAE@HH@Z
    mov ebx, dword ptr [ebp - 03ch]
    cmp edi, esi
    mov edi, dword ptr [ebp - 030h]
    mov dword ptr [ebp - 01ch], esi
    jle near ptr L257
    mov dword ptr [ebp - 018h], esi
L0D7:
    mov edx, dword ptr [ebp - 028h]
    mov eax, dword ptr [edx + 068h]
    mov ecx, dword ptr [ebp - 01ch]
    mov eax, dword ptr [eax + ecx*4]
    mov dword ptr [ebp - 020h], eax
    cmp eax, dword ptr [ebp - 014h]
    jg near ptr L257
    mov esi, edx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 0d0h]
    mov ecx, esi
    call eax
    test al, al
    jne short L10F
    mov eax, dword ptr [esi + 098h]
    add eax, dword ptr [ebp - 018h]
    jmp near ptr L1CE
L10F:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@54], 1
    jne short L11F
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@54], 1
L11F:
    mov eax, dword ptr [ebp - 01ch]
    mov ecx, esi
    mov esi, dword ptr [ecx + 0b0h]
    movss xmm0, dword ptr [esi]
    push OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A
    push ecx
    movss dword ptr [esp], xmm0
    lea edx, [esi + 020h]
    push edx
    push eax
    call ?ExtractAnimValue@@YAXHPBTcompressed_value_t@@MAAM@Z
    movss xmm0, dword ptr [esi + 4]
    mov edx, dword ptr [ebp - 01ch]
    add esp, 010h
    push OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 4
    push ecx
    mov ecx, dword ptr [esi + 018h]
    movss dword ptr [esp], xmm0
    add ecx, esi
    push ecx
    push edx
    call ?ExtractAnimValue@@YAXHPBTcompressed_value_t@@MAAM@Z
    mov eax, dword ptr [esi + 01ch]
    movss xmm0, dword ptr [esi + 8]
    add esp, 010h
    push OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 8
    push ecx
    mov ecx, dword ptr [ebp - 01ch]
    movss dword ptr [esp], xmm0
    add eax, esi
    push eax
    push ecx
    call ?ExtractAnimValue@@YAXHPBTcompressed_value_t@@MAAM@Z
    movss xmm0, dword ptr [esi + 0ch]
    addss xmm0, dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A]
    movss dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A], xmm0
    movss xmm0, dword ptr [esi + 010h]
    addss xmm0, dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 4]
    movss dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 4], xmm0
    movss xmm0, dword ptr [esi + 014h]
    addss xmm0, dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 8]
    add esp, 010h
    movss dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 8], xmm0
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A
L1CE:
    movq xmm0, qword ptr [eax]
    mov edx, dword ptr [eax + 8]
    inc dword ptr [ebp - 01ch]
    add dword ptr [ebp - 018h], 0ch
    lea eax, [edi + 1]
    movq qword ptr [ebp - 054h], xmm0
    mov dword ptr [ebp - 04ch], edx
    mov esi, edi
    cmp eax, dword ptr [ebp - 038h]
    jle short L201
    sub edi, dword ptr [ebp - 038h]
    lea ecx, [ebp - 03ch]
    inc edi
    push edi
    call ?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z
    mov edi, dword ptr [ebp - 030h]
    mov ebx, dword ptr [ebp - 03ch]
L201:
    inc edi
    mov eax, edi
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 030h], edi
    mov dword ptr [ebp - 02ch], ebx
    test eax, eax
    jle short L229
    lea edx, [eax*4]
    push edx
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call ?_V_memmove@@YAXPAXPBXH@Z
    add esp, 0ch
L229:
    lea esi, [ebx + esi*4]
    test esi, esi
    je short L235
    mov eax, dword ptr [ebp - 020h]
    mov dword ptr [esi], eax
L235:
    mov edx, dword ptr [ebp - 08ch]
    lea ecx, [ebp - 054h]
    push ecx
    push edx
    lea ecx, [ebp - 098h]
    call ?InsertBefore@?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAEHHABVVector@@@Z
    mov eax, dword ptr [ebp - 024h]
    cmp dword ptr [ebp - 01ch], eax
    jl near ptr L0D7
L257:
    mov ecx, dword ptr [ebp - 014h]
    push ecx
    mov ecx, dword ptr [ebp - 060h]
    mov dword ptr [ebp - 044h], edi
    call ?FindKey@CDmeLogLayer@@IBEHVDmeTime_t@@@Z
    mov edx, dword ptr [ebp - 01ch]
    inc eax
    mov dword ptr [ebp - 09ch], eax
    cmp edx, dword ptr [ebp - 024h]
    jge short L283
    mov esi, dword ptr [ebp - 028h]
    mov esi, dword ptr [esi + 068h]
    mov edx, dword ptr [esi + edx*4]
    mov dword ptr [ebp - 018h], edx
    jmp short L28A
L283:
    mov dword ptr [ebp - 018h], 07fffffffh
L28A:
    lea edx, [ebp - 018h]
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 018h], edx
    cmp eax, dword ptr [ebp - 048h]
    jge short L2A2
    mov ecx, dword ptr [ecx + 068h]
    mov edx, dword ptr [ecx + eax*4]
    mov dword ptr [ebp - 020h], edx
    jmp short L2A9
L2A2:
    mov dword ptr [ebp - 020h], 07fffffffh
L2A9:
    lea eax, [ebp - 020h]
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 020h], eax
L2B1:
    mov ecx, dword ptr [ebp - 018h]
    mov eax, dword ptr [ebp - 8]
    cmp ecx, eax
    jl short L2C4
    cmp dword ptr [ebp - 020h], eax
    jge near ptr L40B
L2C4:
    cmp ecx, dword ptr [ebp - 020h]
    jg near ptr L365
    ALIGN 16
L2D0:
    mov ecx, dword ptr [ebp - 018h]
    cmp ecx, dword ptr [ebp - 8]
    jge near ptr L365
    lea edx, [edi + 1]
    mov esi, edi
    cmp edx, dword ptr [ebp - 038h]
    jle short L2F9
    sub edi, dword ptr [ebp - 038h]
    lea ecx, [ebp - 03ch]
    inc edi
    push edi
    call ?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z
    mov edi, dword ptr [ebp - 030h]
    mov ebx, dword ptr [ebp - 03ch]
L2F9:
    inc edi
    mov eax, edi
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 030h], edi
    mov dword ptr [ebp - 02ch], ebx
    test eax, eax
    jle short L31E
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call ?_V_memmove@@YAXPAXPBXH@Z
    add esp, 0ch
L31E:
    lea esi, [ebx + esi*4]
    test esi, esi
    je short L32A
    mov ecx, dword ptr [ebp - 018h]
    mov dword ptr [esi], ecx
L32A:
    mov eax, dword ptr [ebp - 01ch]
    inc eax
    mov dword ptr [ebp - 01ch], eax
    cmp eax, dword ptr [ebp - 024h]
    jge short L347
    mov edx, dword ptr [ebp - 028h]
    mov ecx, dword ptr [edx + 068h]
    mov edx, dword ptr [ecx + eax*4]
    mov dword ptr [ebp - 07ch], edx
    lea eax, [ebp - 07ch]
    jmp short L357
L347:
    mov dword ptr [ebp - 084h], 07fffffffh
    lea eax, [ebp - 084h]
L357:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 018h], eax
    cmp eax, dword ptr [ebp - 020h]
    jle near ptr L2D0
L365:
    mov eax, dword ptr [ebp - 018h]
    cmp dword ptr [ebp - 020h], eax
    jg near ptr L2B1
L371:
    mov ecx, dword ptr [ebp - 020h]
    cmp ecx, dword ptr [ebp - 8]
    jge near ptr L2B1
    lea edx, [edi + 1]
    mov esi, edi
    cmp edx, dword ptr [ebp - 038h]
    jle short L39A
    sub edi, dword ptr [ebp - 038h]
    lea ecx, [ebp - 03ch]
    inc edi
    push edi
    call ?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z
    mov edi, dword ptr [ebp - 030h]
    mov ebx, dword ptr [ebp - 03ch]
L39A:
    inc edi
    mov eax, edi
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 030h], edi
    mov dword ptr [ebp - 02ch], ebx
    test eax, eax
    jle short L3BF
    add eax, eax
    add eax, eax
    push eax
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call ?_V_memmove@@YAXPAXPBXH@Z
    add esp, 0ch
L3BF:
    lea esi, [ebx + esi*4]
    test esi, esi
    je short L3CB
    mov ecx, dword ptr [ebp - 020h]
    mov dword ptr [esi], ecx
L3CB:
    mov eax, dword ptr [ebp - 09ch]
    inc eax
    mov dword ptr [ebp - 09ch], eax
    cmp eax, dword ptr [ebp - 048h]
    jge short L3EE
    mov edx, dword ptr [ebp - 060h]
    mov ecx, dword ptr [edx + 068h]
    mov edx, dword ptr [ecx + eax*4]
    mov dword ptr [ebp - 080h], edx
    lea eax, [ebp - 080h]
    jmp short L3F8
L3EE:
    mov dword ptr [ebp - 058h], 07fffffffh
    lea eax, [ebp - 058h]
L3F8:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 020h], eax
    cmp eax, dword ptr [ebp - 018h]
    jle near ptr L371
    jmp near ptr L2B1
L40B:
    mov esi, dword ptr [ebp - 040h]
    cmp dword ptr [esi + 010h], 6
    je short L436
    mov eax, dword ptr [esi + 018h]
    mov ecx, dword ptr [ebp - 010h]
    mov edx, dword ptr [ebp - 014h]
    push eax
    mov eax, dword ptr [ebp - 044h]
    push ecx
    push edx
    push eax
    lea ecx, [ebp - 03ch]
    push ecx
    call ?InterleaveSampleTimes@@YAXAAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@HVDmeTime_t@@11@Z
    mov edi, dword ptr [ebp - 030h]
    mov ebx, dword ptr [ebp - 03ch]
    add esp, 014h
L436:
    cmp dword ptr [esi + 014h], 6
    je short L475
    mov ecx, dword ptr [ebp - 0ch]
    mov eax, edi
    test edi, edi
    jle short L45C
    lea edi, [ebx + edi*4 - 4]
    ALIGN 16
L450:
    cmp dword ptr [edi], ecx
    jle short L45C
    dec eax
    sub edi, 4
    test eax, eax
    jg short L450
L45C:
    mov edx, dword ptr [esi + 018h]
    push edx
    mov edx, dword ptr [ebp - 8]
    push edx
    push ecx
    push eax
    lea eax, [ebp - 03ch]
    push eax
    call ?InterleaveSampleTimes@@YAXAAV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@HVDmeTime_t@@11@Z
    mov edi, dword ptr [ebp - 030h]
    add esp, 014h
L475:
    mov ebx, dword ptr [ebp - 08ch]
    cmp ebx, edi
    jge near ptr L5CD
L483:
    mov ecx, dword ptr [ebp - 03ch]
    mov esi, dword ptr [ecx + ebx*4]
    mov ecx, dword ptr [ebp - 040h]
    lea eax, [ecx + 010h]
    push eax
    push ecx
    push esi
    call ?GetAmountForTime@@YAMVDmeTime_t@@ABUTimeSelection_t@@QBH@Z
    fstp dword ptr [ebp - 044h]
    mov edx, dword ptr [ebp - 040h]
    movss xmm0, dword ptr [edx + 01ch]
    mulss xmm0, dword ptr [ebp - 044h]
    mov ecx, dword ptr [ebp - 060h]
    add esp, 0ch
    push esi
    movss dword ptr [ebp - 058h], xmm0
    call ?GetValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@VDmeTime_t@@@Z
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    mov ecx, dword ptr [ebp - 028h]
    push esi
    movq qword ptr [ebp - 06ch], xmm0
    mov dword ptr [ebp - 064h], eax
    call ?GetValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@VDmeTime_t@@@Z
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [eax + 8]
    movss xmm3, dword ptr [ebp - 058h]
    mov edx, dword ptr [ebp - 040h]
    mov eax, dword ptr [edx + 040h]
    movq qword ptr [ebp - 078h], xmm0
    movss xmm0, dword ptr [__real@3f800000]
    comiss xmm0, xmm3
    mov dword ptr [ebp - 070h], ecx
    jbe short L56F
    movss xmm5, dword ptr [ebp - 074h]
    movss xmm6, dword ptr [ebp - 070h]
    movss xmm7, dword ptr [ebp - 078h]
    movss xmm1, dword ptr [ebp - 068h]
    movss xmm2, dword ptr [ebp - 064h]
    subss xmm0, xmm3
    movaps xmm4, xmm0
    mulss xmm5, xmm0
    mulss xmm6, xmm0
    movss xmm0, dword ptr [ebp - 06ch]
    mov ecx, eax
    and ecx, 7
    mulss xmm4, xmm7
    mulss xmm0, xmm3
    mulss xmm1, xmm3
    mulss xmm2, xmm3
    addss xmm0, xmm4
    addss xmm1, xmm5
    addss xmm2, xmm6
    cmp cl, 7
    je short L563
    test al, 1
    jne short L551
    movaps xmm0, xmm7
L551:
    test al, 2
    jne short L55A
    movss xmm1, dword ptr [ebp - 074h]
L55A:
    test al, 4
    jne short L563
    movss xmm2, dword ptr [ebp - 070h]
L563:
    movss dword ptr [ebp - 054h], xmm0
    movss dword ptr [ebp - 04ch], xmm2
    jmp short L5A9
L56F:
    test al, 1
    je short L57A
    movss xmm2, dword ptr [ebp - 06ch]
    jmp short L57F
L57A:
    movss xmm2, dword ptr [ebp - 078h]
L57F:
    test al, 2
    je short L58A
    movss xmm1, dword ptr [ebp - 068h]
    jmp short L58F
L58A:
    movss xmm1, dword ptr [ebp - 074h]
L58F:
    test al, 4
    je short L59A
    movss xmm0, dword ptr [ebp - 064h]
    jmp short L59F
L59A:
    movss xmm0, dword ptr [ebp - 070h]
L59F:
    movss dword ptr [ebp - 054h], xmm2
    movss dword ptr [ebp - 04ch], xmm0
L5A9:
    mov ecx, dword ptr [ebp - 08ch]
    lea eax, [ebp - 054h]
    push eax
    push ecx
    lea ecx, [ebp - 098h]
    movss dword ptr [ebp - 050h], xmm1
    call ?InsertBefore@?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAEHHABVVector@@@Z
    inc ebx
    cmp ebx, edi
    jl near ptr L483
L5CD:
    mov eax, dword ptr [ebp - 01ch]
    cmp eax, dword ptr [ebp - 024h]
    jge near ptr L809
    lea ecx, [eax + eax*2]
    add ecx, ecx
    add ecx, ecx
    mov dword ptr [ebp - 018h], ecx
    jmp short L5E8
L5E5:
    mov eax, dword ptr [ebp - 01ch]
L5E8:
    mov esi, dword ptr [ebp - 028h]
    mov edx, dword ptr [esi + 068h]
    mov eax, dword ptr [edx + eax*4]
    mov dword ptr [ebp - 020h], eax
    cmp eax, dword ptr [ebp - 8]
    jg near ptr L809
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 0d0h]
    mov ecx, esi
    call edx
    test al, al
    jne short L61B
    mov eax, dword ptr [esi + 098h]
    add eax, dword ptr [ebp - 018h]
    jmp near ptr L71B
L61B:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@54], 1
    jne short L62B
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@54], 1
L62B:
    mov eax, esi
    mov esi, dword ptr [eax + 0b0h]
    movss xmm0, dword ptr [esi]
    lea eax, [esi + 020h]
    test eax, eax
    jne short L64B
L63E:
    xorps xmm0, xmm0
    movss dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A], xmm0
    jmp short L696
L64B:
    movzx ecx, byte ptr [eax + 1]
    mov edx, dword ptr [ebp - 01ch]
    cmp ecx, edx
    jg short L66D
L656:
    sub edx, ecx
    movzx ecx, byte ptr [eax]
    lea eax, [eax + ecx*2 + 2]
    mov cl, byte ptr [eax + 1]
    test cl, cl
    je short L63E
    movzx ecx, cl
    cmp ecx, edx
    jle short L656
L66D:
    movzx ecx, byte ptr [eax]
    xorps xmm1, xmm1
    cmp ecx, edx
    jle short L682
    movsx edx, word ptr [eax + edx*2 + 2]
    cvtsi2ss xmm1, edx
    jmp short L68A
L682:
    movsx eax, word ptr [eax + ecx*2]
    cvtsi2ss xmm1, eax
L68A:
    mulss xmm1, xmm0
    movss dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A], xmm1
L696:
    movss xmm0, dword ptr [esi + 4]
    mov ebx, dword ptr [ebp - 01ch]
    push OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 4
    push ecx
    mov ecx, dword ptr [esi + 018h]
    movss dword ptr [esp], xmm0
    add ecx, esi
    push ecx
    push ebx
    call ?ExtractAnimValue@@YAXHPBTcompressed_value_t@@MAAM@Z
    mov edx, dword ptr [esi + 01ch]
    movss xmm0, dword ptr [esi + 8]
    add esp, 010h
    push OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 8
    push ecx
    movss dword ptr [esp], xmm0
    add edx, esi
    push edx
    push ebx
    call ?ExtractAnimValue@@YAXHPBTcompressed_value_t@@MAAM@Z
    movss xmm0, dword ptr [esi + 0ch]
    addss xmm0, dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A]
    movss dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A], xmm0
    movss xmm0, dword ptr [esi + 010h]
    addss xmm0, dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 4]
    movss dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 4], xmm0
    movss xmm0, dword ptr [esi + 014h]
    addss xmm0, dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 8]
    add esp, 010h
    movss dword ptr [?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A + 8], xmm0
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z@4V3@A
L71B:
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    inc dword ptr [ebp - 01ch]
    add dword ptr [ebp - 018h], 0ch
    mov dword ptr [ebp - 04ch], eax
    mov eax, dword ptr [ebp - 038h]
    lea ecx, [edi + 1]
    movq qword ptr [ebp - 054h], xmm0
    mov esi, edi
    cmp ecx, eax
    jle short L74C
    sub edi, eax
    inc edi
    push edi
    lea ecx, [ebp - 03ch]
    call ?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z
    mov edi, dword ptr [ebp - 030h]
L74C:
    mov ebx, dword ptr [ebp - 03ch]
    inc edi
    mov eax, edi
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 030h], edi
    mov dword ptr [ebp - 02ch], ebx
    test eax, eax
    jle short L777
    lea edx, [eax*4]
    push edx
    lea ecx, [ebx + esi*4]
    push ecx
    add ecx, 4
    push ecx
    call ?_V_memmove@@YAXPAXPBXH@Z
    add esp, 0ch
L777:
    lea esi, [ebx + esi*4]
    test esi, esi
    je short L783
    mov eax, dword ptr [ebp - 020h]
    mov dword ptr [esi], eax
L783:
    mov eax, dword ptr [ebp - 08ch]
    lea ecx, [eax + 1]
    mov esi, eax
    cmp ecx, dword ptr [ebp - 094h]
    jle short L7AF
    sub eax, dword ptr [ebp - 094h]
    lea ecx, [ebp - 098h]
    inc eax
    push eax
    call ?Grow@?$CUtlMemory@VVector@@H@@QAEXH@Z
    mov eax, dword ptr [ebp - 08ch]
L7AF:
    mov ebx, dword ptr [ebp - 098h]
    inc eax
    mov dword ptr [ebp - 08ch], eax
    sub eax, esi
    dec eax
    mov dword ptr [ebp - 088h], ebx
    test eax, eax
    jle short L7E4
    lea eax, [eax + eax*2]
    add eax, eax
    lea edx, [esi + esi*2]
    add eax, eax
    lea ecx, [ebx + edx*4]
    push eax
    push ecx
    add ecx, 0ch
    push ecx
    call ?_V_memmove@@YAXPAXPBXH@Z
    add esp, 0ch
L7E4:
    lea ecx, [esi + esi*2]
    lea eax, [ebx + ecx*4]
    test eax, eax
    je short L7FD
    movq xmm0, qword ptr [ebp - 054h]
    mov edx, dword ptr [ebp - 04ch]
    movq qword ptr [eax], xmm0
    mov dword ptr [eax + 8], edx
L7FD:
    mov eax, dword ptr [ebp - 01ch]
    cmp eax, dword ptr [ebp - 024h]
    jl near ptr L5E5
L809:
    mov esi, dword ptr [ebp - 05ch]
    lea ecx, [ebp - 098h]
    push ecx
    lea edx, [ebp - 03ch]
    push edx
    mov ecx, esi
    call ?SetAllKeys@?$CDmeTypedLogLayer@VVector@@@@QAEXABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@Z
    mov ecx, dword ptr [?g_pDmElementFramework@@3PAVIDmElementFramework@@A]
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 020h]
    call edx
    test eax, eax
    jne short L84B
    mov eax, dword ptr [esi]
    mov edx, dword ptr [eax + 098h]
    push 0
    push ecx
    mov ecx, dword ptr [ebp - 040h]
    movss xmm0, dword ptr [ecx + 020h]
    mov ecx, esi
    movss dword ptr [esp], xmm0
    call edx
L84B:
    mov edi, dword ptr [ebp - 040h]
    mov ebx, dword ptr [ebp - 05ch]
    xor eax, eax
    mov dword ptr [ebp - 024h], eax
    mov dword ptr [ebp - 080h], eax
    lea eax, [esi + 068h]
    add esi, 098h
    mov dword ptr [ebp - 084h], eax
    mov dword ptr [ebp - 07ch], esi
    jmp short L870
    ALIGN 16
L870:
    mov ecx, dword ptr [ebp - 024h]
    mov esi, dword ptr [ebp + ecx*4 - 014h]
    lea eax, [edi + 010h]
    push eax
    push edi
    push esi
    call ?GetAmountForTime@@YAMVDmeTime_t@@ABUTimeSelection_t@@QBH@Z
    fstp dword ptr [ebp - 044h]
    movss xmm0, dword ptr [edi + 01ch]
    mulss xmm0, dword ptr [ebp - 044h]
    mov ecx, dword ptr [ebp - 060h]
    add esp, 0ch
    push esi
    movss dword ptr [ebp - 058h], xmm0
    call ?GetValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@VDmeTime_t@@@Z
    mov edx, dword ptr [eax + 8]
    movq xmm0, qword ptr [eax]
    mov ecx, dword ptr [ebp - 028h]
    push esi
    movq qword ptr [ebp - 078h], xmm0
    mov dword ptr [ebp - 070h], edx
    call ?GetValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@VDmeTime_t@@@Z
    movq xmm0, qword ptr [eax]
    mov eax, dword ptr [eax + 8]
    movss xmm3, dword ptr [ebp - 058h]
    movss xmm1, dword ptr [ebp - 074h]
    movss xmm2, dword ptr [ebp - 070h]
    movq qword ptr [ebp - 054h], xmm0
    movss xmm0, dword ptr [__real@3f800000]
    movss xmm5, dword ptr [ebp - 050h]
    movss xmm7, dword ptr [ebp - 054h]
    subss xmm0, xmm3
    mov dword ptr [ebp - 04ch], eax
    mov eax, dword ptr [edi + 040h]
    movss xmm6, dword ptr [ebp - 04ch]
    movaps xmm4, xmm0
    mulss xmm5, xmm0
    mulss xmm6, xmm0
    movss xmm0, dword ptr [ebp - 078h]
    mov ecx, eax
    and ecx, 7
    mulss xmm4, xmm7
    mulss xmm0, xmm3
    mulss xmm1, xmm3
    mulss xmm2, xmm3
    addss xmm0, xmm4
    addss xmm1, xmm5
    addss xmm2, xmm6
    movss dword ptr [ebp - 06ch], xmm0
    movss dword ptr [ebp - 068h], xmm1
    movss dword ptr [ebp - 064h], xmm2
    cmp cl, 7
    je short L95E
    test al, 1
    jne short L942
    movss dword ptr [ebp - 06ch], xmm7
L942:
    test al, 2
    jne short L950
    movss xmm0, dword ptr [ebp - 050h]
    movss dword ptr [ebp - 068h], xmm0
L950:
    test al, 4
    jne short L95E
    movss xmm0, dword ptr [ebp - 04ch]
    movss dword ptr [ebp - 064h], xmm0
L95E:
    mov edx, dword ptr [ebx]
    mov eax, dword ptr [edx + 0cch]
    mov ecx, ebx
    mov dword ptr [ebp - 044h], 0
    mov dword ptr [ebp - 05ch], esi
    call eax
    mov edx, dword ptr [ebp - 080h]
    mov eax, dword ptr [ebp - 05ch]
    push 0
    lea ecx, [ebp - 06ch]
    push ecx
    push edx
    push eax
    mov ecx, ebx
    call ?FindOrAddKey@?$CDmeTypedLogLayer@VVector@@@@QAEHVDmeTime_t@@0ABVVector@@H@Z
    lea ecx, [ebp - 05ch]
    push ecx
    mov ecx, dword ptr [ebp - 084h]
    mov esi, eax
    push esi
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
    mov ecx, dword ptr [ebp - 07ch]
    lea edx, [ebp - 06ch]
    push edx
    push esi
    call ?Set@?$CDmaArrayBase@VVector@@V?$CDmaDataInternal@V?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@@@@QAEXHABVVector@@@Z
    mov eax, dword ptr [ebx + 05ch]
    test eax, eax
    je short L9D9
    mov ecx, dword ptr [?g_pDataModel@@3PAVIDataModel@@A]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [eax + 078h]
    mov edx, dword ptr [edx + 048h]
    push eax
    call edx
    test eax, eax
    setne al
    test al, al
    je short L9D9
    lea eax, [ebp - 044h]
    push eax
    push esi
    lea ecx, [ebx + 080h]
    call ?Set@?$CDmaArrayBase@HV?$CDmaDataInternal@V?$CUtlVector@HV?$CUtlMemory@HH@@@@@@@@QAEXHABH@Z
L9D9:
    mov eax, dword ptr [ebp - 024h]
    inc eax
    mov dword ptr [ebp - 024h], eax
    cmp eax, 4
    jl near ptr L870
    cmp dword ptr [ebp - 090h], 0
    jl short LA0C
    mov eax, dword ptr [ebp - 098h]
    test eax, eax
    je short LA0C
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
LA0C:
    cmp dword ptr [ebp - 034h], 0
    jl short LA29
    mov eax, dword ptr [ebp - 03ch]
    test eax, eax
    je short LA29
    mov ecx, dword ptr [__imp__g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 014h]
    call eax
LA29:
    mov ecx, dword ptr [__imp__g_VProfCurrentProfile]
    call dword ptr [__imp_?ExitScope@CVProfile@@QAEXXZ]
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call @__security_check_cookie@4
    mov esp, ebp
    pop ebp
    ret 010h
_vector_blend_private ENDP
END

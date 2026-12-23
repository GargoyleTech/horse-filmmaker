.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VQAngle@@V?$CDmaDataInternal@V?$CUtlVector@VQAngle@@V?$CUtlMemory@VQAngle@@H@@@@@@@@QAEXHABVQAngle@@@Z:NEAR
EXTERN ??$Interpolate@VQAngle@@@@YA?AVQAngle@@MABV0@0W4LogComponents_t@@@Z:NEAR
EXTERN ?GetValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@VDmeTime_t@@@Z:NEAR
EXTERN ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __imp__Warning:DWORD
EXTERN ??_C@_06DCJAIMNB@qangle?$AA@:DWORD
EXTERN ??_C@_0EG@KCMOAKAK@CDmeLog?3?5interpolable?5type?5?$CFs?5do@:DWORD
EXTERN ?first@?4???$Curve_Interpolate@VQAngle@@@@YA?AVQAngle@@MQAVDmeTime_t@@QBV1@QAHMM@Z@4_NA:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?BlendTowardsSpline@?$CDmeTypedLogLayer@VQAngle@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z
?BlendTowardsSpline@?$CDmeTypedLogLayer@VQAngle@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L563890:
    push ebp
L563891:
    mov ebp, esp
L563893:
    sub esp, 078h
L563896:
    mov eax, dword ptr [___security_cookie]
L56389b:
    xor eax, ebp
L56389d:
    mov dword ptr [ebp - 4], eax
L5638a0:
    mov eax, dword ptr [ebp + 01ch]
L5638a3:
    push ebx
L5638a4:
    mov ebx, dword ptr [ebp + 010h]
L5638a7:
    mov dword ptr [ebp - 058h], eax
L5638aa:
    mov eax, dword ptr [ebx + 0ch]
L5638ad:
    push edi
L5638ae:
    mov edi, dword ptr [ebp + 014h]
L5638b1:
    mov dword ptr [ebp - 038h], ecx
L5638b4:
    mov dword ptr [ebp - 050h], ebx
L5638b7:
    mov dword ptr [ebp - 060h], edi
L5638ba:
    mov dword ptr [ebp - 048h], eax
L5638bd:
    test eax, eax
L5638bf:
    je near ptr L563a85
L5638c5:
    mov eax, dword ptr [ebp + 8]
L5638c8:
    mov ecx, eax
L5638ca:
    mov dword ptr [ebp - 03ch], ecx
L5638cd:
    cmp eax, dword ptr [ebp + 0ch]
L5638d0:
    jge near ptr L563a85
L5638d6:
    lea eax, [eax + eax*2]
L5638d9:
    add eax, eax
L5638db:
    add eax, eax
L5638dd:
    mov dword ptr [ebp - 044h], eax
L5638e0:
    push esi
L5638e1:
    mov edx, dword ptr [ebp - 038h]
L5638e4:
    mov eax, dword ptr [edx + 068h]
L5638e7:
    mov esi, dword ptr [eax + ecx*4]
L5638ea:
    mov dword ptr [ebp - 054h], esi
L5638ed:
    cmp esi, dword ptr [edi]
L5638ef:
    jle near ptr L563a70
L5638f5:
    cmp esi, dword ptr [edi + 0ch]
L5638f8:
    jge near ptr L563a70
L5638fe:
    movss xmm0, dword ptr [ebp + 018h]
L563903:
    movss dword ptr [ebp - 040h], xmm0
L563908:
    cmp esi, dword ptr [edi + 4]
L56390b:
    jge short L563918
L56390d:
    mov ecx, dword ptr [edi + 4]
L563910:
    mov edx, dword ptr [edi]
L563912:
    push 0
L563914:
    push ecx
L563915:
    push edx
L563916:
    jmp short L563927
L563918:
    cmp esi, dword ptr [edi + 8]
L56391b:
    jle short L563936
L56391d:
    mov eax, dword ptr [edi + 8]
L563920:
    mov ecx, dword ptr [edi + 0ch]
L563923:
    push 0
L563925:
    push eax
L563926:
    push ecx
L563927:
    push esi
L563928:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L56392d:
    fmul dword ptr [ebp + 018h]
L563930:
    add esp, 010h
L563933:
    fstp dword ptr [ebp - 040h]
L563936:
    mov ecx, dword ptr [ebx + 0ch]
L563939:
    xor eax, eax
L56393b:
    test ecx, ecx
L56393d:
    jle short L56394d
L56393f:
    mov edx, dword ptr [ebx]
L563941:
    cmp dword ptr [edx], esi
L563943:
    jge short L563982
L563945:
    inc eax
L563946:
    add edx, 4
L563949:
    cmp eax, ecx
L56394b:
    jl short L563941
L56394d:
    lea eax, [ecx - 1]
L563950:
    test eax, eax
L563952:
    js near ptr L563a70
L563958:
    mov edx, dword ptr [ebp - 048h]
L56395b:
    add edx, -2
L56395e:
    cmp eax, edx
L563960:
    jg near ptr L563a70
L563966:
    mov ecx, dword ptr [ebx]
L563968:
    mov esi, dword ptr [ecx + eax*4]
L56396b:
    mov edi, dword ptr [ecx + eax*4 + 4]
L56396f:
    cmp eax, 1
L563972:
    jge short L563985
L563974:
    lea edx, [esi + 07fffffffh]
L56397a:
    mov dword ptr [ebp - 05ch], edx
L56397d:
    lea edx, [ebp - 05ch]
L563980:
    jmp short L563989
L563982:
    dec eax
L563983:
    jmp short L563950
L563985:
    lea edx, [ecx + eax*4 - 4]
L563989:
    mov ebx, dword ptr [ebp - 048h]
L56398c:
    mov edx, dword ptr [edx]
L56398e:
    add ebx, -3
L563991:
    cmp eax, ebx
L563993:
    jle short L5639a3
L563995:
    lea eax, [edi - 07fffffffh]
L56399b:
    mov dword ptr [ebp - 04ch], eax
L56399e:
    lea eax, [ebp - 04ch]
L5639a1:
    jmp short L5639a7
L5639a3:
    lea eax, [ecx + eax*4 + 8]
L5639a7:
    mov ecx, dword ptr [ebp - 038h]
L5639aa:
    mov ebx, dword ptr [eax]
L5639ac:
    push edx
L5639ad:
    call ?GetValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@VDmeTime_t@@@Z
L5639b2:
    mov ecx, dword ptr [ebp - 038h]
L5639b5:
    push esi
L5639b6:
    call ?GetValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@VDmeTime_t@@@Z
L5639bb:
    movss xmm0, dword ptr [eax]
L5639bf:
    mov ecx, dword ptr [ebp - 038h]
L5639c2:
    movss dword ptr [ebp - 028h], xmm0
L5639c7:
    movss xmm0, dword ptr [eax + 4]
L5639cc:
    movss dword ptr [ebp - 024h], xmm0
L5639d1:
    movss xmm0, dword ptr [eax + 8]
L5639d6:
    push edi
L5639d7:
    movss dword ptr [ebp - 020h], xmm0
L5639dc:
    call ?GetValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@VDmeTime_t@@@Z
L5639e1:
    push ebx
L5639e2:
    mov ebx, dword ptr [ebp - 038h]
L5639e5:
    mov ecx, ebx
L5639e7:
    call ?GetValue@?$CDmeTypedLogLayer@VQAngle@@@@QBEABVQAngle@@VDmeTime_t@@@Z
L5639ec:
    mov ecx, dword ptr [ebp - 054h]
L5639ef:
    push 0
L5639f1:
    push edi
L5639f2:
    push esi
L5639f3:
    push ecx
L5639f4:
    call ?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z
L5639f9:
    fstp st(0)
L5639fb:
    add esp, 010h
L5639fe:
    cmp byte ptr [?first@?4???$Curve_Interpolate@VQAngle@@@@YA?AVQAngle@@MQAVDmeTime_t@@QBV1@QAHMM@Z@4_NA], 0
L563a05:
    je short L563a21
L563a07:
    push OFFSET ??_C@_06DCJAIMNB@qangle?$AA@
L563a0c:
    push OFFSET ??_C@_0EG@KCMOAKAK@CDmeLog?3?5interpolable?5type?5?$CFs?5do@
L563a11:
    mov byte ptr [?first@?4???$Curve_Interpolate@VQAngle@@@@YA?AVQAngle@@MQAVDmeTime_t@@QBV1@QAHMM@Z@4_NA], 0
L563a18:
    call dword ptr [__imp__Warning]
L563a1e:
    add esp, 8
L563a21:
    mov edx, dword ptr [ebp - 020h]
L563a24:
    mov ecx, dword ptr [ebp - 058h]
L563a27:
    mov eax, dword ptr [ebx + 098h]
L563a2d:
    add eax, dword ptr [ebp - 044h]
L563a30:
    movq xmm0, qword ptr [ebp - 028h]
L563a35:
    push ecx
L563a36:
    mov dword ptr [ebp - 064h], edx
L563a39:
    lea edx, [ebp - 06ch]
L563a3c:
    push edx
L563a3d:
    push eax
L563a3e:
    push ecx
L563a3f:
    movq qword ptr [ebp - 06ch], xmm0
L563a44:
    movss xmm0, dword ptr [ebp - 040h]
L563a49:
    lea eax, [ebp - 078h]
L563a4c:
    movss dword ptr [esp], xmm0
L563a51:
    push eax
L563a52:
    call ??$Interpolate@VQAngle@@@@YA?AVQAngle@@MABV0@0W4LogComponents_t@@@Z
L563a57:
    mov ecx, dword ptr [ebp - 03ch]
L563a5a:
    add esp, 014h
L563a5d:
    push eax
L563a5e:
    push ecx
L563a5f:
    lea ecx, [ebx + 098h]
L563a65:
    call ?Set@?$CDmaArrayBase@VQAngle@@V?$CDmaDataInternal@V?$CUtlVector@VQAngle@@V?$CUtlMemory@VQAngle@@H@@@@@@@@QAEXHABVQAngle@@@Z
L563a6a:
    mov edi, dword ptr [ebp - 060h]
L563a6d:
    mov ebx, dword ptr [ebp - 050h]
L563a70:
    mov ecx, dword ptr [ebp - 03ch]
L563a73:
    add dword ptr [ebp - 044h], 0ch
L563a77:
    inc ecx
L563a78:
    mov dword ptr [ebp - 03ch], ecx
L563a7b:
    cmp ecx, dword ptr [ebp + 0ch]
L563a7e:
    jl near ptr L5638e1
L563a84:
    pop esi
L563a85:
    mov ecx, dword ptr [ebp - 4]
L563a88:
    pop edi
L563a89:
    xor ecx, ebp
L563a8b:
    pop ebx
L563a8c:
    call @__security_check_cookie@4
L563a91:
    mov esp, ebp
L563a93:
    pop ebp
L563a94:
    ret 018h
?BlendTowardsSpline@?$CDmeTypedLogLayer@VQAngle@@@@UAEXHHABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END

.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z:NEAR
EXTERN ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z:NEAR
EXTERN ??XDmeTime_t@@QAE?AV0@M@Z:NEAR
EXTERN __real@3ff0000000000000:DWORD
EXTERN ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@4V3@A:DWORD
EXTERN ??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54:DWORD
.code
PUBLIC ?InsertKeysAndSteady@?$CDmeTypedLogLayer@VVector2D@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z
?InsertKeysAndSteady@?$CDmeTypedLogLayer@VVector2D@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z PROC
L527580:
    push ebx
L527581:
    mov ebx, esp
L527583:
    sub esp, 8
L527586:
    and esp, 0fffffff0h
L527589:
    add esp, 4
L52758c:
    push ebp
L52758d:
    mov ebp, dword ptr [ebx + 4]
L527590:
    mov dword ptr [esp + 4], ebp
L527594:
    mov ebp, esp
L527596:
    sub esp, 068h
L527599:
    push esi
L52759a:
    push edi
L52759b:
    mov edi, ecx
L52759d:
    mov dword ptr [ebp - 0ch], edi
L5275a0:
    mov ecx, dword ptr [ebx + 010h]
L5275a3:
    mov eax, dword ptr [edi]
L5275a5:
    mov eax, dword ptr [eax + 054h]
L5275a8:
    push ecx
L5275a9:
    lea edx, [ebp - 4]
L5275ac:
    push edx
L5275ad:
    lea ecx, [ebp - 020h]
L5275b0:
    push ecx
L5275b1:
    lea edx, [ebp - 024h]
L5275b4:
    push edx
L5275b5:
    mov edx, dword ptr [ebx + 8]
L5275b8:
    lea ecx, [ebp - 8]
L5275bb:
    push ecx
L5275bc:
    push edx
L5275bd:
    mov ecx, edi
L5275bf:
    call eax
L5275c1:
    mov eax, dword ptr [ebp - 4]
L5275c4:
    mov esi, dword ptr [ebp - 8]
L5275c7:
    mov ecx, eax
L5275c9:
    sub ecx, esi
L5275cb:
    cmp ecx, 2
L5275ce:
    jl near ptr L527813
L5275d4:
    xorps xmm0, xmm0
L5275d7:
    movsd qword ptr [ebp - 030h], xmm0
L5275dc:
    cmp esi, eax
L5275de:
    jge near ptr L527813
L5275e4:
    mov edx, dword ptr [edi]
L5275e6:
    mov eax, dword ptr [edx + 0d0h]
L5275ec:
    mov ecx, edi
L5275ee:
    call eax
L5275f0:
    test al, al
L5275f2:
    jne short L527602
L5275f4:
    mov ecx, dword ptr [edi + 098h]
L5275fa:
    lea edx, [ecx + esi*8]
L5275fd:
    mov dword ptr [ebp - 010h], edx
L527600:
    jmp short L52761c
L527602:
    mov eax, 1
L527607:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54], al
L52760d:
    jne short L527615
L52760f:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54], eax
L527615:
    mov dword ptr [ebp - 010h], OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@4V3@A
L52761c:
    mov eax, dword ptr [edi]
L52761e:
    mov edx, dword ptr [eax + 0d0h]
L527624:
    mov ecx, edi
L527626:
    call edx
L527628:
    test al, al
L52762a:
    jne short L527638
L52762c:
    mov eax, dword ptr [edi + 098h]
L527632:
    lea eax, [eax + esi*8 + 8]
L527636:
    jmp short L527650
L527638:
    mov eax, 1
L52763d:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54], al
L527643:
    jne short L52764b
L527645:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54], eax
L52764b:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@4V3@A
L527650:
    mov ecx, dword ptr [ebp - 010h]
L527653:
    movss xmm0, dword ptr [ecx]
L527657:
    subss xmm0, dword ptr [eax]
L52765b:
    movss xmm1, dword ptr [ecx + 4]
L527660:
    subss xmm1, dword ptr [eax + 4]
L527665:
    mov ecx, dword ptr [ebp - 4]
L527668:
    mulss xmm0, xmm0
L52766c:
    mulss xmm1, xmm1
L527670:
    addss xmm1, xmm0
L527674:
    xorps xmm0, xmm0
L527677:
    movss xmm0, xmm1
L52767b:
    sqrtss xmm0, xmm0
L52767f:
    movaps xmmword ptr [ebp - 050h], xmm0
L527683:
    movss xmm0, dword ptr [ebp - 050h]
L527688:
    inc esi
L527689:
    cvtps2pd xmm0, xmm0
L52768c:
    addsd xmm0, qword ptr [ebp - 030h]
L527691:
    movsd qword ptr [ebp - 030h], xmm0
L527696:
    cmp esi, ecx
L527698:
    jl near ptr L5275e4
L52769e:
    xorps xmm1, xmm1
L5276a1:
    ucomisd xmm0, xmm1
L5276a5:
    lahf 
L5276a6:
    test ah, 044h
L5276a9:
    jnp near ptr L527813
L5276af:
    mov eax, dword ptr [edi + 068h]
L5276b2:
    mov edx, dword ptr [ebp - 8]
L5276b5:
    mov esi, dword ptr [eax + edx*4]
L5276b8:
    mov eax, dword ptr [eax + ecx*4]
L5276bb:
    sub eax, esi
L5276bd:
    mov dword ptr [ebp - 018h], esi
L5276c0:
    lea esi, [edx + 1]
L5276c3:
    mov dword ptr [ebp - 014h], eax
L5276c6:
    movsd qword ptr [ebp - 038h], xmm1
L5276cb:
    cmp esi, ecx
L5276cd:
    jge near ptr L52780a
L5276d3:
    movsd xmm1, qword ptr [__real@3ff0000000000000]
L5276db:
    divsd xmm1, xmm0
L5276df:
    movsd qword ptr [ebp - 048h], xmm1
L5276e4:
    mov edx, dword ptr [edi]
L5276e6:
    mov eax, dword ptr [edx + 0d0h]
L5276ec:
    mov ecx, edi
L5276ee:
    call eax
L5276f0:
    test al, al
L5276f2:
    jne short L527703
L5276f4:
    mov ecx, dword ptr [edi + 098h]
L5276fa:
    lea edx, [ecx + esi*8 - 8]
L5276fe:
    mov dword ptr [ebp - 010h], edx
L527701:
    jmp short L52771d
L527703:
    mov eax, 1
L527708:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54], al
L52770e:
    jne short L527716
L527710:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54], eax
L527716:
    mov dword ptr [ebp - 010h], OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@4V3@A
L52771d:
    mov eax, dword ptr [edi]
L52771f:
    mov edx, dword ptr [eax + 0d0h]
L527725:
    mov ecx, edi
L527727:
    call edx
L527729:
    test al, al
L52772b:
    jne short L527738
L52772d:
    mov eax, dword ptr [edi + 098h]
L527733:
    lea eax, [eax + esi*8]
L527736:
    jmp short L527750
L527738:
    mov eax, 1
L52773d:
    test byte ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54], al
L527743:
    jne short L52774b
L527745:
    or dword ptr [??_B?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@54], eax
L52774b:
    mov eax, OFFSET ?value@?4??GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z@4V3@A
L527750:
    mov ecx, dword ptr [ebp - 010h]
L527753:
    movss xmm0, dword ptr [ecx]
L527757:
    subss xmm0, dword ptr [eax]
L52775b:
    movss xmm1, dword ptr [ecx + 4]
L527760:
    subss xmm1, dword ptr [eax + 4]
L527765:
    mov ecx, dword ptr [ebp - 014h]
L527768:
    mulss xmm0, xmm0
L52776c:
    mulss xmm1, xmm1
L527770:
    addss xmm1, xmm0
L527774:
    xorps xmm0, xmm0
L527777:
    movss xmm0, xmm1
L52777b:
    movsd xmm1, qword ptr [ebp - 048h]
L527780:
    sqrtss xmm0, xmm0
L527784:
    movaps xmmword ptr [ebp - 060h], xmm0
L527788:
    movss xmm0, dword ptr [ebp - 060h]
L52778d:
    cvtps2pd xmm0, xmm0
L527790:
    addsd xmm0, qword ptr [ebp - 038h]
L527795:
    push ecx
L527796:
    movsd qword ptr [ebp - 038h], xmm0
L52779b:
    mulsd xmm1, xmm0
L52779f:
    lea edx, [ebp - 028h]
L5277a2:
    mov dword ptr [ebp - 010h], ecx
L5277a5:
    cvtpd2ps xmm0, xmm1
L5277a9:
    movss dword ptr [esp], xmm0
L5277ae:
    push edx
L5277af:
    lea ecx, [ebp - 010h]
L5277b2:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L5277b7:
    mov eax, dword ptr [edi + 068h]
L5277ba:
    mov ecx, dword ptr [ebp - 010h]
L5277bd:
    sub ecx, dword ptr [eax + esi*4]
L5277c0:
    movss xmm0, dword ptr [ebx + 0ch]
L5277c5:
    add ecx, dword ptr [ebp - 018h]
L5277c8:
    lea edi, [eax + esi*4]
L5277cb:
    push ecx
L5277cc:
    lea edx, [ebp - 02ch]
L5277cf:
    mov dword ptr [ebp - 010h], ecx
L5277d2:
    movss dword ptr [esp], xmm0
L5277d7:
    push edx
L5277d8:
    lea ecx, [ebp - 010h]
L5277db:
    call ??XDmeTime_t@@QAE?AV0@M@Z
L5277e0:
    mov edi, dword ptr [edi]
L5277e2:
    add edi, dword ptr [ebp - 010h]
L5277e5:
    lea ecx, [ebp - 01ch]
L5277e8:
    push ecx
L5277e9:
    mov ecx, dword ptr [ebp - 0ch]
L5277ec:
    push esi
L5277ed:
    add ecx, 068h
L5277f0:
    mov dword ptr [ebp - 01ch], edi
L5277f3:
    call ?Set@?$CDmaArrayBase@VDmeTime_t@@V?$CDmaDataInternal@V?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@@@@@QAEXHABVDmeTime_t@@@Z
L5277f8:
    mov ecx, dword ptr [ebp - 4]
L5277fb:
    mov edi, dword ptr [ebp - 0ch]
L5277fe:
    inc esi
L5277ff:
    cmp esi, ecx
L527801:
    jl near ptr L5276e4
L527807:
    mov edx, dword ptr [ebp - 8]
L52780a:
    push ecx
L52780b:
    push edx
L52780c:
    mov ecx, edi
L52780e:
    call ?ResolveDuplicateKeyTimes@CDmeLogLayer@@QAEXHH@Z
L527813:
    pop edi
L527814:
    pop esi
L527815:
    mov esp, ebp
L527817:
    pop ebp
L527818:
    mov esp, ebx
L52781a:
    pop ebx
L52781b:
    ret 0ch
?InsertKeysAndSteady@?$CDmeTypedLogLayer@VVector2D@@@@UAEXPBVDmeTime_t@@MPAVCDmeChannel@@@Z ENDP
END

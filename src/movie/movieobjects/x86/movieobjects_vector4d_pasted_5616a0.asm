.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN __imp__g_pMemAlloc :DWORD
EXTERN ext_0 :NEAR
EXTERN ext_1 :NEAR
EXTERN ext_2 :NEAR
EXTERN ext_3 :NEAR
EXTERN ext_4 :NEAR
EXTERN ext_5 :NEAR
EXTERN ext_6 :NEAR
EXTERN ext_7 :NEAR
EXTERN ext_8 :NEAR
EXTERN ext_9 :NEAR
.code
PUBLIC vector4d_pasted
vector4d_pasted PROC
L105616A0:
    push ebp
L105616A1:
    mov ebp, esp
L105616A3:
    sub esp, 084h
L105616A9:
    push esi
L105616AA:
    mov esi, ecx
L105616AC:
    mov eax, dword ptr [esi + 074h]
L105616AF:
    mov dword ptr [ebp - 4], esi
L105616B2:
    mov dword ptr [ebp - 048h], eax
L105616B5:
    test eax, eax
L105616B7:
    je near ptr L1056195C
L105616BD:
    mov eax, dword ptr [ebp + 0ch]
L105616C0:
    push edi
L105616C1:
    mov edi, dword ptr [eax + 0ch]
L105616C4:
    mov dword ptr [ebp - 020h], edi
L105616C7:
    test edi, edi
L105616C9:
    je near ptr L1056195B
L105616CF:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L105616D5:
    mov ecx, dword ptr [ecx]
L105616D7:
    mov edx, dword ptr [ecx]
L105616D9:
    mov edx, dword ptr [edx + 4]
L105616DC:
    push ebx
L105616DD:
    lea eax, [edi*4]
L105616E4:
    push eax
L105616E5:
    mov dword ptr [ebp - 030h], edi
L105616E8:
    mov dword ptr [ebp - 02ch], 0
L105616EF:
    call edx
L105616F1:
    mov ebx, eax
L105616F3:
    xor eax, eax
L105616F5:
    mov dword ptr [ebp - 028h], eax
L105616F8:
    mov dword ptr [ebp - 058h], eax
L105616FB:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L10561700:
    mov ecx, dword ptr [eax]
L10561702:
    mov edx, dword ptr [ecx]
L10561704:
    mov eax, dword ptr [edx + 4]
L10561707:
    mov dword ptr [ebp - 05ch], edi
L1056170A:
    shl edi, 4
L1056170D:
    push edi
L1056170E:
    mov dword ptr [ebp - 034h], ebx
L10561711:
    mov dword ptr [ebp - 024h], ebx
L10561714:
    call eax
L10561716:
    mov ecx, dword ptr [ebp + 8]
L10561719:
    mov edx, dword ptr [ecx]
L1056171B:
    push edx
L1056171C:
    mov ecx, esi
L1056171E:
    mov dword ptr [ebp - 060h], eax
L10561721:
    mov dword ptr [ebp - 054h], 0
L10561728:
    mov dword ptr [ebp - 050h], eax
L1056172B:
    call ext_0
L10561730:
    mov edx, dword ptr [ebp + 8]
L10561733:
    mov edi, eax
L10561735:
    mov dword ptr [ebp - 010h], eax
L10561738:
    test edi, edi
L1056173A:
    js short L10561746
L1056173C:
    mov eax, dword ptr [esi + 068h]
L1056173F:
    mov ecx, dword ptr [eax + edi*4]
L10561742:
    cmp ecx, dword ptr [edx]
L10561744:
    jge short L1056174A
L10561746:
    inc edi
L10561747:
    mov dword ptr [ebp - 010h], edi
L1056174A:
    mov eax, edi
L1056174C:
    shl eax, 4
L1056174F:
    mov dword ptr [ebp - 014h], edi
L10561752:
    mov dword ptr [ebp - 8], 0
L10561759:
    mov dword ptr [ebp - 018h], eax
L1056175C:
    jmp short L10561766
L1056175E:
    mov edi, edi
L10561760:
    mov esi, dword ptr [ebp - 4]
L10561763:
    mov edi, dword ptr [ebp - 010h]
L10561766:
    mov eax, dword ptr [ebp - 014h]
L10561769:
    cmp eax, dword ptr [ebp - 048h]
L1056176C:
    jl short L1056179B
L1056176E:
    mov eax, dword ptr [ebp - 8]
L10561771:
    cmp eax, dword ptr [ebp - 020h]
L10561774:
    jge near ptr L1056190B
L1056177A:
    mov dword ptr [ebp - 064h], 07fffffffh
L10561781:
    lea eax, [ebp - 064h]
L10561784:
    mov ecx, dword ptr [eax]
L10561786:
    mov eax, dword ptr [ebp - 8]
L10561789:
    mov dword ptr [ebp - 0ch], ecx
L1056178C:
    cmp eax, dword ptr [ebp - 020h]
L1056178F:
    jge short L105617A3
L10561791:
    mov esi, dword ptr [ebp + 0ch]
L10561794:
    mov esi, dword ptr [esi]
L10561796:
    lea eax, [esi + eax*4]
L10561799:
    jmp short L105617AD
L1056179B:
    mov ecx, dword ptr [esi + 068h]
L1056179E:
    lea eax, [ecx + eax*4]
L105617A1:
    jmp short L10561784
L105617A3:
    mov dword ptr [ebp - 04ch], 07fffffffh
L105617AA:
    lea eax, [ebp - 04ch]
L105617AD:
    mov esi, dword ptr [eax]
L105617AF:
    mov dword ptr [ebp - 01ch], esi
L105617B2:
    lea eax, [ebp - 0ch]
L105617B5:
    cmp ecx, esi
L105617B7:
    jl short L105617BC
L105617B9:
    lea eax, [ebp - 01ch]
L105617BC:
    mov edi, dword ptr [eax]
L105617BE:
    cmp edi, dword ptr [edx]
L105617C0:
    jl near ptr L105618ED
L105617C6:
    cmp edi, dword ptr [edx + 0ch]
L105617C9:
    jg near ptr L10561908
L105617CF:
    cmp edi, dword ptr [edx + 4]
L105617D2:
    jge short L105617DB
L105617D4:
    mov eax, dword ptr [edx + 4]
L105617D7:
    mov ecx, dword ptr [edx]
L105617D9:
    jmp short L105617E6
L105617DB:
    cmp edi, dword ptr [edx + 8]
L105617DE:
    jle short L105617F8
L105617E0:
    mov eax, dword ptr [edx + 8]
L105617E3:
    mov ecx, dword ptr [edx + 0ch]
L105617E6:
    push 0
L105617E8:
    push eax
L105617E9:
    push ecx
L105617EA:
    push edi
L105617EB:
    call ext_1
L105617F0:
    fstp st(0)
L105617F2:
    mov ecx, dword ptr [ebp - 0ch]
L105617F5:
    add esp, 010h
L105617F8:
    cmp ecx, esi
L105617FA:
    jg short L1056180A
L105617FC:
    mov edx, dword ptr [ebp - 4]
L105617FF:
    mov eax, dword ptr [edx + 098h]
L10561805:
    add eax, dword ptr [ebp - 018h]
L10561808:
    jmp short L10561816
L1056180A:
    mov ecx, dword ptr [ebp - 4]
L1056180D:
    push edi
L1056180E:
    call ext_2
L10561813:
    mov ecx, dword ptr [ebp - 0ch]
L10561816:
    movss xmm0, dword ptr [eax]
L1056181A:
    movss dword ptr [ebp - 044h], xmm0
L1056181F:
    movss xmm0, dword ptr [eax + 4]
L10561824:
    movss dword ptr [ebp - 040h], xmm0
L10561829:
    movss xmm0, dword ptr [eax + 8]
L1056182E:
    movss dword ptr [ebp - 03ch], xmm0
L10561833:
    movss xmm0, dword ptr [eax + 0ch]
L10561838:
    movss dword ptr [ebp - 038h], xmm0
L1056183D:
    cmp esi, ecx
L1056183F:
    jle short L1056185F
L10561841:
    mov eax, dword ptr [ebp + 010h]
L10561844:
    mov ecx, dword ptr [ebp + 0ch]
L10561847:
    push eax
L10561848:
    mov eax, dword ptr [ebp - 8]
L1056184B:
    push ecx
L1056184C:
    push eax
L1056184D:
    dec eax
L1056184E:
    push eax
L1056184F:
    lea edx, [ebp - 084h]
L10561855:
    push edi
L10561856:
    push edx
L10561857:
    call ext_3
L1056185C:
    add esp, 018h
L1056185F:
    movss xmm0, dword ptr [ebp - 044h]
L10561864:
    mov eax, dword ptr [ebp - 028h]
L10561867:
    mov ecx, dword ptr [ebp - 030h]
L1056186A:
    movss dword ptr [ebp - 074h], xmm0
L1056186F:
    movss xmm0, dword ptr [ebp - 040h]
L10561874:
    movss dword ptr [ebp - 070h], xmm0
L10561879:
    movss xmm0, dword ptr [ebp - 03ch]
L1056187E:
    lea edx, [eax + 1]
L10561881:
    movss dword ptr [ebp - 06ch], xmm0
L10561886:
    movss xmm0, dword ptr [ebp - 038h]
L1056188B:
    movss dword ptr [ebp - 068h], xmm0
L10561890:
    mov esi, eax
L10561892:
    cmp edx, ecx
L10561894:
    jle short L105618A8
L10561896:
    sub eax, ecx
L10561898:
    inc eax
L10561899:
    push eax
L1056189A:
    lea ecx, [ebp - 034h]
L1056189D:
    call ext_4
L105618A2:
    mov ebx, dword ptr [ebp - 034h]
L105618A5:
    mov eax, dword ptr [ebp - 028h]
L105618A8:
    inc eax
L105618A9:
    mov dword ptr [ebp - 028h], eax
L105618AC:
    sub eax, esi
L105618AE:
    dec eax
L105618AF:
    mov dword ptr [ebp - 024h], ebx
L105618B2:
    test eax, eax
L105618B4:
    jle short L105618CB
L105618B6:
    add eax, eax
L105618B8:
    add eax, eax
L105618BA:
    push eax
L105618BB:
    lea ecx, [ebx + esi*4]
L105618BE:
    push ecx
L105618BF:
    add ecx, 4
L105618C2:
    push ecx
L105618C3:
    call ext_5
L105618C8:
    add esp, 0ch
L105618CB:
    lea eax, [ebx + esi*4]
L105618CE:
    test eax, eax
L105618D0:
    je short L105618D4
L105618D2:
    mov dword ptr [eax], edi
L105618D4:
    mov edx, dword ptr [ebp - 054h]
L105618D7:
    lea ecx, [ebp - 074h]
L105618DA:
    push ecx
L105618DB:
    push edx
L105618DC:
    lea ecx, [ebp - 060h]
L105618DF:
    call ext_6
L105618E4:
    mov esi, dword ptr [ebp - 01ch]
L105618E7:
    mov edx, dword ptr [ebp + 8]
L105618EA:
    mov ecx, dword ptr [ebp - 0ch]
L105618ED:
    cmp esi, ecx
L105618EF:
    jl short L10561900
L105618F1:
    inc dword ptr [ebp - 014h]
L105618F4:
    add dword ptr [ebp - 018h], 010h
L105618F8:
    cmp esi, ecx
L105618FA:
    jg near ptr L10561760
L10561900:
    inc dword ptr [ebp - 8]
L10561903:
    jmp near ptr L10561760
L10561908:
    mov edi, dword ptr [ebp - 010h]
L1056190B:
    mov eax, dword ptr [ebp - 014h]
L1056190E:
    mov edx, dword ptr [ebp - 028h]
L10561911:
    dec eax
L10561912:
    xor ecx, ecx
L10561914:
    test eax, eax
L10561916:
    setle cl
L10561919:
    push edx
L1056191A:
    push ebx
L1056191B:
    mov ebx, dword ptr [ebp - 4]
L1056191E:
    lea esi, [ecx - 1]
L10561921:
    and esi, eax
L10561923:
    sub esi, edi
L10561925:
    inc esi
L10561926:
    push esi
L10561927:
    lea eax, [ebx + 068h]
L1056192A:
    push edi
L1056192B:
    push eax
L1056192C:
    call ext_7
L10561931:
    mov ecx, dword ptr [ebp - 054h]
L10561934:
    mov edx, dword ptr [ebp - 060h]
L10561937:
    push ecx
L10561938:
    push edx
L10561939:
    push esi
L1056193A:
    push edi
L1056193B:
    add ebx, 098h
L10561941:
    push ebx
L10561942:
    call ext_8
L10561947:
    add esp, 028h
L1056194A:
    lea ecx, [ebp - 060h]
L1056194D:
    call ext_9
L10561952:
    lea ecx, [ebp - 034h]
L10561955:
    call ext_9
L1056195A:
    pop ebx
L1056195B:
    pop edi
L1056195C:
    pop esi
L1056195D:
    mov esp, ebp
L1056195F:
    pop ebp
L10561960:
    ret 014h
vector4d_pasted ENDP
END

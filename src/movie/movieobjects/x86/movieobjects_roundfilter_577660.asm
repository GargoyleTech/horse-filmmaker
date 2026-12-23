; Recovered Vector round filter; see movieobjects_roundfilter_577660_notes.md
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
GetVectorValue TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@VDmeTime_t@@@Z>
EXTERN GetVectorValue:NEAR
SampleVectorBezier TEXTEQU <_MovieObjectsSampleVectorBezier>
EXTERN SampleVectorBezier:NEAR
InsertVectorBefore TEXTEQU <?InsertBefore@?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAEHHABVVector@@@Z>
EXTERN InsertVectorBefore:NEAR
MultiplyTimeFloat TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
EXTERN MultiplyTimeFloat:NEAR
GrowTimeStorage TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTimeStorage:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
FractionOfTime TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
EXTERN FractionOfTime:NEAR
SetVector TEXTEQU <?Set@?$CDmaArrayBase@VVector@@V?$CDmaDataInternal@V?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@@@@QAEXHABVVector@@@Z>
EXTERN SetVector:NEAR
CheckCookie TEXTEQU <@__security_check_cookie@4>
EXTERN CheckCookie:NEAR
SecurityCookie TEXTEQU <___security_cookie>
EXTERN SecurityCookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
real_0001 SEGMENT DWORD READONLY 'DATA'
__real@38d1b717 DD 038D1B717h
real_0001 ENDS
real_005 SEGMENT DWORD READONLY 'DATA'
__real@3d4ccccd DD 03D4CCCCDh
real_005 ENDS
real_one SEGMENT DWORD READONLY 'DATA'
__real@3f800000 DD 03F800000h
real_one ENDS
real_half_double SEGMENT DWORD READONLY 'DATA'
__real@3fe0000000000000 DQ 03FE0000000000000h
real_half_double ENDS
real_half SEGMENT DWORD READONLY 'DATA'
__real@3f000000 DD 03F000000h
real_half ENDS
real_three SEGMENT DWORD READONLY 'DATA'
__real@40400000 DD 040400000h
real_three ENDS
real_third_a SEGMENT DWORD READONLY 'DATA'
__real@3fd5555560000000 DQ 03FD5555560000000h
real_third_a ENDS
real_twothirds_a SEGMENT DWORD READONLY 'DATA'
__real@3fe5555550000000 DQ 03FE5555550000000h
real_twothirds_a ENDS
real_twothirds_b SEGMENT DWORD READONLY 'DATA'
__real@3fe5555560000000 DQ 03FE5555560000000h
real_twothirds_b ENDS
real_third_b SEGMENT DWORD READONLY 'DATA'
__real@3fd5555540000000 DQ 03FD5555540000000h
real_third_b ENDS
.code
PUBLIC _MovieObjectsVectorRoundFilter
_MovieObjectsVectorRoundFilter PROC
L10577660:
    push ebp
L10577661:
    mov ebp, esp
L10577663:
    sub esp, 0f8h
L10577669:
    mov eax, dword ptr [SecurityCookie]
L1057766E:
    xor eax, ebp
L10577670:
    mov dword ptr [ebp - 4], eax
L10577673:
    mov eax, dword ptr [ebp + 0ch]
L10577676:
    sub eax, dword ptr [ebp + 8]
L10577679:
    movss xmm0, dword ptr [ebp + 018h]
L1057767E:
    push ebx
L1057767F:
    inc eax
L10577680:
    push esi
L10577681:
    mov esi, dword ptr [ebp + 014h]
L10577684:
    mov ebx, ecx
L10577686:
    movss dword ptr [ebp - 0f8h], xmm0
L1057768E:
    mov dword ptr [ebp - 0f4h], eax
L10577694:
    cmp eax, 2
L10577697:
    jle near ptr L105785F9
L1057769D:
    cmp dword ptr [esi], 080000001h
L105776A3:
    lea ecx, [esi + 0ch]
L105776A6:
    sete al
L105776A9:
    cmp dword ptr [ecx], 07fffffffh
L105776AF:
    mov dword ptr [ebp - 0b0h], ecx
L105776B5:
    sete cl
L105776B8:
    mov byte ptr [ebp - 08dh], al
L105776BE:
    mov byte ptr [ebp - 08eh], cl
L105776C4:
    test al, al
L105776C6:
    je short L105776D0
L105776C8:
    test cl, cl
L105776CA:
    jne near ptr L105785F9
L105776D0:
    mov eax, dword ptr [esi]
L105776D2:
    push edi
L105776D3:
    push eax
L105776D4:
    mov ecx, ebx
L105776D6:
    call GetVectorValue
L105776DB:
    movss xmm0, dword ptr [eax]
L105776DF:
    mov ecx, dword ptr [esi + 4]
L105776E2:
    movss dword ptr [ebp - 054h], xmm0
L105776E7:
    movss xmm0, dword ptr [eax + 4]
L105776EC:
    movss dword ptr [ebp - 050h], xmm0
L105776F1:
    movss xmm0, dword ptr [eax + 8]
L105776F6:
    lea eax, [esi + 4]
L105776F9:
    push ecx
L105776FA:
    mov ecx, ebx
L105776FC:
    movss dword ptr [ebp - 04ch], xmm0
L10577701:
    mov dword ptr [ebp - 0c8h], eax
L10577707:
    call GetVectorValue
L1057770C:
    movss xmm0, dword ptr [eax]
L10577710:
    mov edx, dword ptr [esi + 8]
L10577713:
    movss dword ptr [ebp - 048h], xmm0
L10577718:
    movss xmm0, dword ptr [eax + 4]
L1057771D:
    movss dword ptr [ebp - 044h], xmm0
L10577722:
    movss xmm0, dword ptr [eax + 8]
L10577727:
    lea eax, [esi + 8]
L1057772A:
    push edx
L1057772B:
    mov ecx, ebx
L1057772D:
    movss dword ptr [ebp - 040h], xmm0
L10577732:
    mov dword ptr [ebp - 094h], eax
L10577738:
    call GetVectorValue
L1057773D:
    movss xmm0, dword ptr [eax]
L10577741:
    movss dword ptr [ebp - 03ch], xmm0
L10577746:
    movss xmm0, dword ptr [eax + 4]
L1057774B:
    movss dword ptr [ebp - 038h], xmm0
L10577750:
    movss xmm0, dword ptr [eax + 8]
L10577755:
    mov eax, dword ptr [ebp - 0b0h]
L1057775B:
    mov ecx, dword ptr [eax]
L1057775D:
    push ecx
L1057775E:
    mov ecx, ebx
L10577760:
    movss dword ptr [ebp - 034h], xmm0
L10577765:
    call GetVectorValue
L1057776A:
    movss xmm0, dword ptr [eax]
L1057776E:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L10577774:
    mov ecx, dword ptr [edx]
L10577776:
    movss dword ptr [ebp - 030h], xmm0
L1057777B:
    movss xmm0, dword ptr [eax + 4]
L10577780:
    movss dword ptr [ebp - 02ch], xmm0
L10577785:
    movss xmm0, dword ptr [eax + 8]
L1057778A:
    mov eax, dword ptr [ecx]
L1057778C:
    mov edx, dword ptr [eax + 4]
L1057778F:
    push 020h
L10577791:
    movss dword ptr [ebp - 028h], xmm0
L10577796:
    mov dword ptr [ebp - 0d8h], 8
L105777A0:
    mov dword ptr [ebp - 0d4h], 0
L105777AA:
    call edx
L105777AC:
    mov edi, eax
L105777AE:
    xor eax, eax
L105777B0:
    mov dword ptr [ebp - 0d0h], eax
L105777B6:
    mov dword ptr [ebp - 0e8h], eax
L105777BC:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L105777C1:
    mov ecx, dword ptr [eax]
L105777C3:
    mov edx, dword ptr [ecx]
L105777C5:
    mov eax, dword ptr [edx + 4]
L105777C8:
    push 060h
L105777CA:
    mov dword ptr [ebp - 0dch], edi
L105777D0:
    mov dword ptr [ebp - 0cch], edi
L105777D6:
    mov dword ptr [ebp - 0ech], 8
L105777E0:
    call eax
L105777E2:
    mov ecx, dword ptr [ebp + 010h]
L105777E5:
    movss xmm0, dword ptr [__real@40400000]
L105777ED:
    push ecx
L105777EE:
    lea edx, [ebp - 088h]
L105777F4:
    mov dword ptr [ebp - 0ach], ecx
L105777FA:
    movss dword ptr [esp], xmm0
L105777FF:
    push edx
L10577800:
    lea ecx, [ebp - 0ach]
L10577806:
    mov dword ptr [ebp - 0f0h], eax
L1057780C:
    mov dword ptr [ebp - 0e4h], 0
L10577816:
    mov dword ptr [ebp - 0e0h], eax
L1057781C:
    call MultiplyTimeFloat
L10577821:
    mov eax, dword ptr [esi]
L10577823:
    mov ecx, dword ptr [ebp - 0c8h]
L10577829:
    cmp dword ptr [ecx], eax
L1057782B:
    jle near ptr L10577D2F
L10577831:
    mov edx, dword ptr [ebp + 010h]
L10577834:
    lea ecx, [eax + 1]
L10577837:
    mov dword ptr [ebp - 08ch], ecx
L1057783D:
    lea eax, [edx + eax - 1]
L10577841:
    inc ecx
L10577842:
    mov dword ptr [ebp - 09ch], eax
L10577848:
    cmp eax, ecx
L1057784A:
    jg short L10577852
L1057784C:
    mov dword ptr [ebp - 09ch], ecx
L10577852:
    lea eax, [ebp - 09ch]
L10577858:
    mov edi, dword ptr [eax]
L1057785A:
    mov eax, dword ptr [ebp - 08ch]
L10577860:
    push eax
L10577861:
    mov ecx, ebx
L10577863:
    call GetVectorValue
L10577868:
    mov ecx, dword ptr [eax + 8]
L1057786B:
    movq xmm0, qword ptr [eax]
L1057786F:
    mov dword ptr [ebp - 018h], ecx
L10577872:
    push edi
L10577873:
    mov ecx, ebx
L10577875:
    movq qword ptr [ebp - 020h], xmm0
L1057787A:
    call GetVectorValue
L1057787F:
    mov edx, dword ptr [eax + 8]
L10577882:
    movq xmm0, qword ptr [eax]
L10577886:
    mov ecx, dword ptr [esi]
L10577888:
    movq qword ptr [ebp - 010h], xmm0
L1057788D:
    mov dword ptr [ebp - 8], edx
L10577890:
    mov edx, dword ptr [ebp - 0c8h]
L10577896:
    movd xmm0, dword ptr [edx]
L1057789A:
    xorps xmm1, xmm1
L1057789D:
    cvtdq2pd xmm0, xmm0
L105778A1:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L105778A9:
    cvtsi2sd xmm1, ecx
L105778AD:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L105778B5:
    add ecx, dword ptr [ebp - 0ach]
L105778BB:
    addsd xmm0, xmm1
L105778BF:
    cvttsd2si edx, xmm0
L105778C3:
    mov dword ptr [ebp - 098h], edx
L105778C9:
    cmp edx, ecx
L105778CB:
    jge short L105778D5
L105778CD:
    lea ecx, [ebp - 098h]
L105778D3:
    jmp short L105778E1
L105778D5:
    mov dword ptr [ebp - 09ch], ecx
L105778DB:
    lea ecx, [ebp - 09ch]
L105778E1:
    mov ecx, dword ptr [ecx]
L105778E3:
    sub edi, dword ptr [ebp - 08ch]
L105778E9:
    movq xmm0, qword ptr [eax]
L105778ED:
    mov eax, dword ptr [eax + 8]
L105778F0:
    movss xmm4, dword ptr [__real@3f800000]
L105778F8:
    movss xmm5, dword ptr [ebp - 054h]
L105778FD:
    movss xmm6, dword ptr [ebp - 050h]
L10577902:
    movss xmm7, dword ptr [ebp - 04ch]
L10577907:
    xorps xmm3, xmm3
L1057790A:
    movq qword ptr [ebp - 0bch], xmm0
L10577912:
    movss xmm0, dword ptr [ebp - 0bch]
L1057791A:
    subss xmm0, dword ptr [ebp - 020h]
L1057791F:
    movss xmm1, dword ptr [ebp - 0b8h]
L10577927:
    subss xmm1, dword ptr [ebp - 01ch]
L1057792C:
    cvtsi2ss xmm3, edi
L10577930:
    mulss xmm3, dword ptr [__real@38d1b717]
L10577938:
    divss xmm4, xmm3
L1057793C:
    mov edx, ecx
L1057793E:
    sub edx, dword ptr [esi]
L10577940:
    mov dword ptr [ebp - 0b4h], eax
L10577946:
    movss xmm2, dword ptr [ebp - 0b4h]
L1057794E:
    subss xmm2, dword ptr [ebp - 018h]
L10577953:
    xorps xmm3, xmm3
L10577956:
    mulss xmm0, xmm4
L1057795A:
    mulss xmm1, xmm4
L1057795E:
    mulss xmm2, xmm4
L10577962:
    cvtsi2ss xmm3, edx
L10577966:
    mulss xmm3, dword ptr [__real@38d1b717]
L1057796E:
    mulss xmm0, xmm3
L10577972:
    mulss xmm1, xmm3
L10577976:
    mulss xmm2, xmm3
L1057797A:
    addss xmm0, xmm5
L1057797E:
    addss xmm1, xmm6
L10577982:
    addss xmm2, xmm7
L10577986:
    mov dword ptr [ebp - 09ch], ecx
L1057798C:
    movss dword ptr [ebp - 0a8h], xmm0
L10577994:
    movss dword ptr [ebp - 0a4h], xmm1
L1057799C:
    movss dword ptr [ebp - 0a0h], xmm2
L105779A4:
    cmp ecx, dword ptr [ebp - 098h]
L105779AA:
    jge near ptr L10577B97
L105779B0:
    movss xmm0, dword ptr [ebp - 010h]
L105779B5:
    movss xmm1, dword ptr [ebp - 0ch]
L105779BA:
    movss xmm2, dword ptr [ebp - 8]
L105779BF:
    subss xmm0, dword ptr [ebp - 020h]
L105779C4:
    subss xmm1, dword ptr [ebp - 01ch]
L105779C9:
    subss xmm2, dword ptr [ebp - 018h]
L105779CE:
    mulss xmm0, xmm4
L105779D2:
    mulss xmm1, xmm4
L105779D6:
    mulss xmm2, xmm4
L105779DA:
    movss dword ptr [ebp - 0bch], xmm0
L105779E2:
    movss dword ptr [ebp - 0b8h], xmm1
L105779EA:
    movss dword ptr [ebp - 0b4h], xmm2
L105779F2:
    mov eax, ecx
L105779F4:
    add eax, dword ptr [ebp + 010h]
L105779F7:
    cmp dword ptr [ebp - 098h], eax
L105779FD:
    jge short L10577A07
L105779FF:
    lea eax, [ebp - 098h]
L10577A05:
    jmp short L10577A13
L10577A07:
    mov dword ptr [ebp - 088h], eax
L10577A0D:
    lea eax, [ebp - 088h]
L10577A13:
    mov edi, dword ptr [eax]
L10577A15:
    movss xmm1, dword ptr [ebp - 0bch]
L10577A1D:
    movss xmm2, dword ptr [ebp - 0b8h]
L10577A25:
    movss xmm3, dword ptr [ebp - 0b4h]
L10577A2D:
    mov edx, edi
L10577A2F:
    sub edx, dword ptr [esi]
L10577A31:
    xorps xmm0, xmm0
L10577A34:
    cvtsi2ss xmm0, edx
L10577A38:
    mulss xmm0, dword ptr [__real@38d1b717]
L10577A40:
    mulss xmm1, xmm0
L10577A44:
    mulss xmm2, xmm0
L10577A48:
    mulss xmm3, xmm0
L10577A4C:
    addss xmm1, xmm5
L10577A50:
    addss xmm2, xmm6
L10577A54:
    addss xmm3, xmm7
L10577A58:
    push edi
L10577A59:
    mov ecx, ebx
L10577A5B:
    movss dword ptr [ebp - 020h], xmm1
L10577A60:
    movss dword ptr [ebp - 01ch], xmm2
L10577A65:
    movss dword ptr [ebp - 018h], xmm3
L10577A6A:
    call GetVectorValue
L10577A6F:
    movq xmm0, qword ptr [eax]
L10577A73:
    mov eax, dword ptr [eax + 8]
L10577A76:
    movss xmm5, dword ptr [ebp - 054h]
L10577A7B:
    movss xmm6, dword ptr [ebp - 050h]
L10577A80:
    movss xmm7, dword ptr [ebp - 04ch]
L10577A85:
    movq qword ptr [ebp - 010h], xmm0
L10577A8A:
    movss xmm1, dword ptr [ebp - 010h]
L10577A8F:
    movss xmm0, dword ptr [ebp - 0ch]
L10577A94:
    subss xmm0, xmm6
L10577A98:
    mulss xmm0, xmm0
L10577A9C:
    mov dword ptr [ebp - 8], eax
L10577A9F:
    movss xmm2, dword ptr [ebp - 8]
L10577AA4:
    subss xmm1, xmm5
L10577AA8:
    subss xmm2, xmm7
L10577AAC:
    mulss xmm1, xmm1
L10577AB0:
    addss xmm0, xmm1
L10577AB4:
    mulss xmm2, xmm2
L10577AB8:
    addss xmm0, xmm2
L10577ABC:
    mulss xmm0, dword ptr [__real@3d4ccccd]
L10577AC4:
    mulss xmm0, dword ptr [__real@3d4ccccd]
L10577ACC:
    comiss xmm0, dword ptr [__real@38d1b717]
L10577AD3:
    ja short L10577ADD
L10577AD5:
    movss xmm0, dword ptr [__real@38d1b717]
L10577ADD:
    movss xmm2, dword ptr [ebp - 01ch]
L10577AE2:
    movss xmm3, dword ptr [ebp - 018h]
L10577AE7:
    movss dword ptr [ebp - 08ch], xmm0
L10577AEF:
    movss xmm0, dword ptr [ebp - 020h]
L10577AF4:
    subss xmm2, xmm6
L10577AF8:
    movaps xmm1, xmm0
L10577AFB:
    subss xmm1, xmm5
L10577AFF:
    mulss xmm2, xmm2
L10577B03:
    mulss xmm1, xmm1
L10577B07:
    subss xmm3, xmm7
L10577B0B:
    addss xmm2, xmm1
L10577B0F:
    movss xmm1, dword ptr [ebp - 08ch]
L10577B17:
    mulss xmm3, xmm3
L10577B1B:
    addss xmm2, xmm3
L10577B1F:
    comiss xmm1, xmm2
L10577B22:
    ja short L10577B61
L10577B24:
    movss xmm2, dword ptr [ebp - 01ch]
L10577B29:
    subss xmm2, dword ptr [ebp - 0ch]
L10577B2E:
    movss xmm3, dword ptr [ebp - 018h]
L10577B33:
    subss xmm3, dword ptr [ebp - 8]
L10577B38:
    movaps xmm1, xmm0
L10577B3B:
    subss xmm1, dword ptr [ebp - 010h]
L10577B40:
    mulss xmm2, xmm2
L10577B44:
    mulss xmm1, xmm1
L10577B48:
    addss xmm2, xmm1
L10577B4C:
    movss xmm1, dword ptr [ebp - 08ch]
L10577B54:
    mulss xmm3, xmm3
L10577B58:
    addss xmm2, xmm3
L10577B5C:
    comiss xmm1, xmm2
L10577B5F:
    jbe short L10577B97
L10577B61:
    movss dword ptr [ebp - 0a8h], xmm0
L10577B69:
    movss xmm0, dword ptr [ebp - 01ch]
L10577B6E:
    mov eax, edi
L10577B70:
    movss dword ptr [ebp - 0a4h], xmm0
L10577B78:
    movss xmm0, dword ptr [ebp - 018h]
L10577B7D:
    mov dword ptr [ebp - 09ch], eax
L10577B83:
    movss dword ptr [ebp - 0a0h], xmm0
L10577B8B:
    cmp edi, dword ptr [ebp - 098h]
L10577B91:
    jl near ptr L105779F4
L10577B97:
    mov dl, byte ptr [ebp - 08eh]
L10577B9D:
    mov esi, dword ptr [esi]
L10577B9F:
    mov ecx, dword ptr [ebp - 09ch]
L10577BA5:
    mov eax, dword ptr [ebp - 0c8h]
L10577BAB:
    mov dword ptr [ebp - 014h], esi
L10577BAE:
    mov dword ptr [ebp - 010h], ecx
L10577BB1:
    test dl, dl
L10577BB3:
    je short L10577BEA
L10577BB5:
    movd xmm0, dword ptr [eax]
L10577BB9:
    xorps xmm1, xmm1
L10577BBC:
    cvtdq2pd xmm0, xmm0
L10577BC0:
    mulsd xmm0, qword ptr [__real@3fe5555560000000]
L10577BC8:
    cvtsi2sd xmm1, esi
L10577BCC:
    mulsd xmm1, qword ptr [__real@3fd5555540000000]
L10577BD4:
    addsd xmm0, xmm1
L10577BD8:
    cvttsd2si ecx, xmm0
L10577BDC:
    mov dword ptr [ebp - 088h], ecx
L10577BE2:
    lea ecx, [ebp - 088h]
L10577BE8:
    jmp short L10577BEC
L10577BEA:
    mov ecx, eax
L10577BEC:
    mov ecx, dword ptr [ecx]
L10577BEE:
    mov dword ptr [ebp - 0ch], ecx
L10577BF1:
    test dl, dl
L10577BF3:
    jne short L10577C27
L10577BF5:
    movd xmm0, dword ptr [eax]
L10577BF9:
    mov eax, dword ptr [ebp - 094h]
L10577BFF:
    movd xmm1, dword ptr [eax]
L10577C03:
    cvtdq2pd xmm0, xmm0
L10577C07:
    cvtdq2pd xmm1, xmm1
L10577C0B:
    addsd xmm0, xmm1
L10577C0F:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L10577C17:
    cvttsd2si ecx, xmm0
L10577C1B:
    mov dword ptr [ebp - 088h], ecx
L10577C21:
    lea eax, [ebp - 088h]
L10577C27:
    movss xmm0, dword ptr [ebp - 0a8h]
L10577C2F:
    mov eax, dword ptr [eax]
L10577C31:
    movss xmm4, dword ptr [ebp - 048h]
L10577C36:
    movss dword ptr [ebp - 078h], xmm0
L10577C3B:
    movss xmm0, dword ptr [ebp - 0a4h]
L10577C43:
    movss dword ptr [ebp - 084h], xmm5
L10577C4B:
    movss xmm5, dword ptr [ebp - 044h]
L10577C50:
    movss dword ptr [ebp - 080h], xmm6
L10577C55:
    movss xmm6, dword ptr [ebp - 040h]
L10577C5A:
    movss dword ptr [ebp - 074h], xmm0
L10577C5F:
    movss xmm0, dword ptr [ebp - 0a0h]
L10577C67:
    mov dword ptr [ebp - 8], eax
L10577C6A:
    movss dword ptr [ebp - 07ch], xmm7
L10577C6F:
    movss dword ptr [ebp - 070h], xmm0
L10577C74:
    movss dword ptr [ebp - 06ch], xmm4
L10577C79:
    movss dword ptr [ebp - 068h], xmm5
L10577C7E:
    movss dword ptr [ebp - 064h], xmm6
L10577C83:
    test dl, dl
L10577C85:
    je short L10577C8C
L10577C87:
    lea eax, [ebp - 048h]
L10577C8A:
    jmp short L10577CE5
L10577C8C:
    movss xmm3, dword ptr [__real@3f000000]
L10577C94:
    movss xmm0, dword ptr [ebp - 03ch]
L10577C99:
    movss xmm1, dword ptr [ebp - 038h]
L10577C9E:
    movss xmm2, dword ptr [ebp - 034h]
L10577CA3:
    mulss xmm4, xmm3
L10577CA7:
    mulss xmm5, xmm3
L10577CAB:
    mulss xmm6, xmm3
L10577CAF:
    mulss xmm0, xmm3
L10577CB3:
    mulss xmm1, xmm3
L10577CB7:
    mulss xmm2, xmm3
L10577CBB:
    addss xmm0, xmm4
L10577CBF:
    addss xmm1, xmm5
L10577CC3:
    addss xmm2, xmm6
L10577CC7:
    movss dword ptr [ebp - 0bch], xmm0
L10577CCF:
    movss dword ptr [ebp - 0b8h], xmm1
L10577CD7:
    movss dword ptr [ebp - 0b4h], xmm2
L10577CDF:
    lea eax, [ebp - 0bch]
L10577CE5:
    movss xmm0, dword ptr [eax]
L10577CE9:
    movss dword ptr [ebp - 060h], xmm0
L10577CEE:
    movss xmm0, dword ptr [eax + 4]
L10577CF3:
    lea ecx, [ebp - 0f0h]
L10577CF9:
    push ecx
L10577CFA:
    movss dword ptr [ebp - 05ch], xmm0
L10577CFF:
    movss xmm0, dword ptr [eax + 8]
L10577D04:
    lea edx, [ebp - 0dch]
L10577D0A:
    push edx
L10577D0B:
    mov edx, dword ptr [ebp + 010h]
L10577D0E:
    lea eax, [ebp - 084h]
L10577D14:
    push eax
L10577D15:
    lea ecx, [ebp - 014h]
L10577D18:
    push ecx
L10577D19:
    push edx
L10577D1A:
    movss dword ptr [ebp - 058h], xmm0
L10577D1F:
    call SampleVectorBezier
L10577D24:
    mov edi, dword ptr [ebp - 0dch]
L10577D2A:
    add esp, 014h
L10577D2D:
    jmp short L10577D62
L10577D2F:
    mov dword ptr [ebp - 0d0h], 1
L10577D39:
    mov dword ptr [ebp - 0cch], edi
L10577D3F:
    test edi, edi
L10577D41:
    je short L10577D45
L10577D43:
    mov dword ptr [edi], eax
L10577D45:
    cmp byte ptr [ebp - 08dh], 0
L10577D4C:
    lea eax, [ebp - 03ch]
L10577D4F:
    jne short L10577D54
L10577D51:
    lea eax, [ebp - 054h]
L10577D54:
    push eax
L10577D55:
    push 0
L10577D57:
    lea ecx, [ebp - 0f0h]
L10577D5D:
    call InsertVectorBefore
L10577D62:
    mov ecx, dword ptr [ebp - 0b0h]
L10577D68:
    mov ecx, dword ptr [ecx]
L10577D6A:
    mov edx, dword ptr [ebp - 094h]
L10577D70:
    mov eax, dword ptr [ebp - 0d0h]
L10577D76:
    cmp ecx, dword ptr [edx]
L10577D78:
    jle near ptr L105782AD
L10577D7E:
    lea esi, [ecx - 1]
L10577D81:
    sub ecx, dword ptr [ebp + 010h]
L10577D84:
    lea eax, [ecx + 1]
L10577D87:
    lea ecx, [esi - 1]
L10577D8A:
    mov dword ptr [ebp - 088h], eax
L10577D90:
    cmp eax, ecx
L10577D92:
    jl short L10577D9A
L10577D94:
    mov dword ptr [ebp - 088h], ecx
L10577D9A:
    lea eax, [ebp - 088h]
L10577DA0:
    mov edi, dword ptr [eax]
L10577DA2:
    push esi
L10577DA3:
    mov ecx, ebx
L10577DA5:
    call GetVectorValue
L10577DAA:
    movq xmm0, qword ptr [eax]
L10577DAE:
    mov eax, dword ptr [eax + 8]
L10577DB1:
    push edi
L10577DB2:
    mov ecx, ebx
L10577DB4:
    movq qword ptr [ebp - 010h], xmm0
L10577DB9:
    mov dword ptr [ebp - 8], eax
L10577DBC:
    call GetVectorValue
L10577DC1:
    mov ecx, dword ptr [eax + 8]
L10577DC4:
    mov edx, dword ptr [ebp - 0b0h]
L10577DCA:
    movq xmm0, qword ptr [eax]
L10577DCE:
    movq qword ptr [ebp - 020h], xmm0
L10577DD3:
    mov dword ptr [ebp - 018h], ecx
L10577DD6:
    mov ecx, dword ptr [edx]
L10577DD8:
    mov edx, dword ptr [ebp - 094h]
L10577DDE:
    movd xmm0, dword ptr [edx]
L10577DE2:
    xorps xmm1, xmm1
L10577DE5:
    cvtdq2pd xmm0, xmm0
L10577DE9:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L10577DF1:
    cvtsi2sd xmm1, ecx
L10577DF5:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L10577DFD:
    addsd xmm0, xmm1
L10577E01:
    cvttsd2si edx, xmm0
L10577E05:
    mov dword ptr [ebp - 098h], edx
L10577E0B:
    mov edx, ecx
L10577E0D:
    sub edx, dword ptr [ebp - 0ach]
L10577E13:
    cmp dword ptr [ebp - 098h], edx
L10577E19:
    jle short L10577E23
L10577E1B:
    lea edx, [ebp - 098h]
L10577E21:
    jmp short L10577E2F
L10577E23:
    mov dword ptr [ebp - 088h], edx
L10577E29:
    lea edx, [ebp - 088h]
L10577E2F:
    movq xmm0, qword ptr [eax]
L10577E33:
    mov eax, dword ptr [eax + 8]
L10577E36:
    mov edx, dword ptr [edx]
L10577E38:
    movss xmm5, dword ptr [__real@38d1b717]
L10577E40:
    movss xmm4, dword ptr [__real@3f800000]
L10577E48:
    movss xmm6, dword ptr [ebp - 030h]
L10577E4D:
    movss xmm7, dword ptr [ebp - 02ch]
L10577E52:
    xorps xmm3, xmm3
L10577E55:
    movq qword ptr [ebp - 0bch], xmm0
L10577E5D:
    movss xmm0, dword ptr [ebp - 0bch]
L10577E65:
    subss xmm0, dword ptr [ebp - 010h]
L10577E6A:
    movss xmm1, dword ptr [ebp - 0b8h]
L10577E72:
    subss xmm1, dword ptr [ebp - 0ch]
L10577E77:
    sub edi, esi
L10577E79:
    mov esi, dword ptr [ebp - 098h]
L10577E7F:
    cvtsi2ss xmm3, edi
L10577E83:
    mulss xmm3, xmm5
L10577E87:
    mov dword ptr [ebp - 0b4h], eax
L10577E8D:
    movss xmm2, dword ptr [ebp - 0b4h]
L10577E95:
    subss xmm2, dword ptr [ebp - 8]
L10577E9A:
    divss xmm4, xmm3
L10577E9E:
    movaps xmm3, xmm4
L10577EA1:
    mulss xmm0, xmm3
L10577EA5:
    mulss xmm1, xmm3
L10577EA9:
    mulss xmm2, xmm3
L10577EAD:
    mov eax, edx
L10577EAF:
    sub eax, ecx
L10577EB1:
    xorps xmm3, xmm3
L10577EB4:
    cvtsi2ss xmm3, eax
L10577EB8:
    mulss xmm3, xmm5
L10577EBC:
    mulss xmm0, xmm3
L10577EC0:
    mulss xmm1, xmm3
L10577EC4:
    mulss xmm2, xmm3
L10577EC8:
    addss xmm2, dword ptr [ebp - 028h]
L10577ECD:
    addss xmm0, xmm6
L10577ED1:
    addss xmm1, xmm7
L10577ED5:
    mov dword ptr [ebp - 08ch], edx
L10577EDB:
    movss dword ptr [ebp - 0a8h], xmm0
L10577EE3:
    movss dword ptr [ebp - 0a4h], xmm1
L10577EEB:
    movss dword ptr [ebp - 0a0h], xmm2
L10577EF3:
    cmp edx, esi
L10577EF5:
    jle near ptr L105780E7
L10577EFB:
    movss xmm0, dword ptr [ebp - 020h]
L10577F00:
    movss xmm1, dword ptr [ebp - 01ch]
L10577F05:
    movss xmm2, dword ptr [ebp - 018h]
L10577F0A:
    subss xmm0, dword ptr [ebp - 010h]
L10577F0F:
    subss xmm1, dword ptr [ebp - 0ch]
L10577F14:
    subss xmm2, dword ptr [ebp - 8]
L10577F19:
    mulss xmm0, xmm4
L10577F1D:
    mulss xmm1, xmm4
L10577F21:
    mulss xmm2, xmm4
L10577F25:
    movss dword ptr [ebp - 0bch], xmm0
L10577F2D:
    movss dword ptr [ebp - 0b8h], xmm1
L10577F35:
    movss dword ptr [ebp - 0b4h], xmm2
L10577F3D:
    mov eax, edx
L10577F3F:
    nop 
L10577F40:
    sub eax, dword ptr [ebp + 010h]
L10577F43:
    cmp esi, eax
L10577F45:
    jle short L10577F4F
L10577F47:
    lea eax, [ebp - 098h]
L10577F4D:
    jmp short L10577F5B
L10577F4F:
    mov dword ptr [ebp - 088h], eax
L10577F55:
    lea eax, [ebp - 088h]
L10577F5B:
    mov edi, dword ptr [eax]
L10577F5D:
    mov edx, dword ptr [ebp - 0b0h]
L10577F63:
    movss xmm1, dword ptr [ebp - 0bch]
L10577F6B:
    movss xmm2, dword ptr [ebp - 0b8h]
L10577F73:
    movss xmm3, dword ptr [ebp - 0b4h]
L10577F7B:
    mov ecx, edi
L10577F7D:
    sub ecx, dword ptr [edx]
L10577F7F:
    xorps xmm0, xmm0
L10577F82:
    cvtsi2ss xmm0, ecx
L10577F86:
    mulss xmm0, xmm5
L10577F8A:
    mulss xmm1, xmm0
L10577F8E:
    mulss xmm2, xmm0
L10577F92:
    mulss xmm3, xmm0
L10577F96:
    addss xmm3, dword ptr [ebp - 028h]
L10577F9B:
    addss xmm1, xmm6
L10577F9F:
    addss xmm2, xmm7
L10577FA3:
    push edi
L10577FA4:
    mov ecx, ebx
L10577FA6:
    movss dword ptr [ebp - 020h], xmm1
L10577FAB:
    movss dword ptr [ebp - 01ch], xmm2
L10577FB0:
    movss dword ptr [ebp - 018h], xmm3
L10577FB5:
    call GetVectorValue
L10577FBA:
    movq xmm0, qword ptr [eax]
L10577FBE:
    mov eax, dword ptr [eax + 8]
L10577FC1:
    movss xmm6, dword ptr [ebp - 030h]
L10577FC6:
    movss xmm7, dword ptr [ebp - 02ch]
L10577FCB:
    movss xmm5, dword ptr [__real@38d1b717]
L10577FD3:
    movq qword ptr [ebp - 010h], xmm0
L10577FD8:
    movss xmm0, dword ptr [ebp - 010h]
L10577FDD:
    movss xmm1, dword ptr [ebp - 0ch]
L10577FE2:
    subss xmm0, xmm6
L10577FE6:
    mulss xmm0, xmm0
L10577FEA:
    mov dword ptr [ebp - 8], eax
L10577FED:
    movss xmm2, dword ptr [ebp - 8]
L10577FF2:
    subss xmm2, dword ptr [ebp - 028h]
L10577FF7:
    subss xmm1, xmm7
L10577FFB:
    mulss xmm1, xmm1
L10577FFF:
    addss xmm0, xmm1
L10578003:
    mulss xmm2, xmm2
L10578007:
    addss xmm0, xmm2
L1057800B:
    mulss xmm0, dword ptr [__real@3d4ccccd]
L10578013:
    mulss xmm0, dword ptr [__real@3d4ccccd]
L1057801B:
    comiss xmm0, xmm5
L1057801E:
    jbe short L1057802A
L10578020:
    movss dword ptr [ebp - 0ach], xmm0
L10578028:
    jmp short L10578032
L1057802A:
    movss dword ptr [ebp - 0ach], xmm5
L10578032:
    movss xmm0, dword ptr [ebp - 020h]
L10578037:
    movss xmm2, dword ptr [ebp - 01ch]
L1057803C:
    movss xmm3, dword ptr [ebp - 018h]
L10578041:
    subss xmm3, dword ptr [ebp - 028h]
L10578046:
    subss xmm2, xmm7
L1057804A:
    movaps xmm1, xmm0
L1057804D:
    subss xmm1, xmm6
L10578051:
    mulss xmm2, xmm2
L10578055:
    mulss xmm1, xmm1
L10578059:
    addss xmm2, xmm1
L1057805D:
    movss xmm1, dword ptr [ebp - 0ach]
L10578065:
    mulss xmm3, xmm3
L10578069:
    addss xmm2, xmm3
L1057806D:
    comiss xmm1, xmm2
L10578070:
    ja short L105780AF
L10578072:
    movss xmm2, dword ptr [ebp - 01ch]
L10578077:
    subss xmm2, dword ptr [ebp - 0ch]
L1057807C:
    movss xmm3, dword ptr [ebp - 018h]
L10578081:
    subss xmm3, dword ptr [ebp - 8]
L10578086:
    movaps xmm1, xmm0
L10578089:
    subss xmm1, dword ptr [ebp - 010h]
L1057808E:
    mulss xmm2, xmm2
L10578092:
    mulss xmm1, xmm1
L10578096:
    addss xmm2, xmm1
L1057809A:
    movss xmm1, dword ptr [ebp - 0ach]
L105780A2:
    mulss xmm3, xmm3
L105780A6:
    addss xmm2, xmm3
L105780AA:
    comiss xmm1, xmm2
L105780AD:
    jbe short L105780E1
L105780AF:
    movss dword ptr [ebp - 0a8h], xmm0
L105780B7:
    movss xmm0, dword ptr [ebp - 01ch]
L105780BC:
    mov eax, edi
L105780BE:
    movss dword ptr [ebp - 0a4h], xmm0
L105780C6:
    movss xmm0, dword ptr [ebp - 018h]
L105780CB:
    mov dword ptr [ebp - 08ch], eax
L105780D1:
    movss dword ptr [ebp - 0a0h], xmm0
L105780D9:
    cmp edi, esi
L105780DB:
    jg near ptr L10577F40
L105780E1:
    mov edx, dword ptr [ebp - 08ch]
L105780E7:
    mov cl, byte ptr [ebp - 08dh]
L105780ED:
    mov esi, dword ptr [ebp - 094h]
L105780F3:
    test cl, cl
L105780F5:
    je short L105780FB
L105780F7:
    mov eax, esi
L105780F9:
    jmp short L1057812D
L105780FB:
    mov eax, dword ptr [ebp - 0c8h]
L10578101:
    movd xmm0, dword ptr [eax]
L10578105:
    movd xmm1, dword ptr [esi]
L10578109:
    cvtdq2pd xmm0, xmm0
L1057810D:
    cvtdq2pd xmm1, xmm1
L10578111:
    addsd xmm0, xmm1
L10578115:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L1057811D:
    cvttsd2si eax, xmm0
L10578121:
    mov dword ptr [ebp - 088h], eax
L10578127:
    lea eax, [ebp - 088h]
L1057812D:
    mov eax, dword ptr [eax]
L1057812F:
    mov dword ptr [ebp - 024h], eax
L10578132:
    test cl, cl
L10578134:
    je short L10578172
L10578136:
    mov eax, dword ptr [ebp - 0b0h]
L1057813C:
    movd xmm0, dword ptr [eax]
L10578140:
    movd xmm1, dword ptr [esi]
L10578144:
    cvtdq2pd xmm0, xmm0
L10578148:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L10578150:
    cvtdq2pd xmm1, xmm1
L10578154:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L1057815C:
    addsd xmm0, xmm1
L10578160:
    cvttsd2si eax, xmm0
L10578164:
    mov dword ptr [ebp - 088h], eax
L1057816A:
    lea eax, [ebp - 088h]
L10578170:
    jmp short L10578174
L10578172:
    mov eax, esi
L10578174:
    mov eax, dword ptr [eax]
L10578176:
    mov dword ptr [ebp - 01ch], edx
L10578179:
    mov edx, dword ptr [ebp - 0b0h]
L1057817F:
    mov dword ptr [ebp - 020h], eax
L10578182:
    mov eax, dword ptr [edx]
L10578184:
    mov dword ptr [ebp - 018h], eax
L10578187:
    test cl, cl
L10578189:
    je short L10578190
L1057818B:
    lea eax, [ebp - 03ch]
L1057818E:
    jmp short L10578204
L10578190:
    movss xmm3, dword ptr [__real@3f000000]
L10578198:
    movss xmm0, dword ptr [ebp - 048h]
L1057819D:
    movss xmm1, dword ptr [ebp - 038h]
L105781A2:
    movss xmm2, dword ptr [ebp - 034h]
L105781A7:
    mulss xmm0, xmm3
L105781AB:
    movaps xmm4, xmm0
L105781AE:
    movss xmm0, dword ptr [ebp - 044h]
L105781B3:
    mulss xmm0, xmm3
L105781B7:
    movaps xmm5, xmm0
L105781BA:
    movss xmm0, dword ptr [ebp - 040h]
L105781BF:
    mulss xmm0, xmm3
L105781C3:
    movss dword ptr [ebp - 8], xmm0
L105781C8:
    movss xmm0, dword ptr [ebp - 03ch]
L105781CD:
    mulss xmm0, xmm3
L105781D1:
    mulss xmm1, xmm3
L105781D5:
    mulss xmm2, xmm3
L105781D9:
    addss xmm2, dword ptr [ebp - 8]
L105781DE:
    addss xmm0, xmm4
L105781E2:
    addss xmm1, xmm5
L105781E6:
    movss dword ptr [ebp - 0bch], xmm0
L105781EE:
    movss dword ptr [ebp - 0b8h], xmm1
L105781F6:
    movss dword ptr [ebp - 0b4h], xmm2
L105781FE:
    lea eax, [ebp - 0bch]
L10578204:
    movss xmm0, dword ptr [eax]
L10578208:
    movss dword ptr [ebp - 084h], xmm0
L10578210:
    movss xmm0, dword ptr [eax + 4]
L10578215:
    movss dword ptr [ebp - 080h], xmm0
L1057821A:
    movss xmm0, dword ptr [eax + 8]
L1057821F:
    movss dword ptr [ebp - 07ch], xmm0
L10578224:
    movss xmm0, dword ptr [ebp - 03ch]
L10578229:
    movss dword ptr [ebp - 078h], xmm0
L1057822E:
    movss xmm0, dword ptr [ebp - 038h]
L10578233:
    movss dword ptr [ebp - 074h], xmm0
L10578238:
    movss xmm0, dword ptr [ebp - 034h]
L1057823D:
    movss dword ptr [ebp - 070h], xmm0
L10578242:
    movss xmm0, dword ptr [ebp - 0a8h]
L1057824A:
    lea ecx, [ebp - 0f0h]
L10578250:
    push ecx
L10578251:
    lea edx, [ebp - 0dch]
L10578257:
    push edx
L10578258:
    mov edx, dword ptr [ebp + 010h]
L1057825B:
    movss dword ptr [ebp - 06ch], xmm0
L10578260:
    movss xmm0, dword ptr [ebp - 0a4h]
L10578268:
    lea eax, [ebp - 084h]
L1057826E:
    push eax
L1057826F:
    movss dword ptr [ebp - 068h], xmm0
L10578274:
    movss xmm0, dword ptr [ebp - 0a0h]
L1057827C:
    lea ecx, [ebp - 024h]
L1057827F:
    push ecx
L10578280:
    movss dword ptr [ebp - 064h], xmm0
L10578285:
    movss xmm0, dword ptr [ebp - 028h]
L1057828A:
    push edx
L1057828B:
    movss dword ptr [ebp - 060h], xmm6
L10578290:
    movss dword ptr [ebp - 05ch], xmm7
L10578295:
    movss dword ptr [ebp - 058h], xmm0
L1057829A:
    call SampleVectorBezier
L1057829F:
    mov edi, dword ptr [ebp - 0dch]
L105782A5:
    add esp, 014h
L105782A8:
    jmp near ptr L1057832D
L105782AD:
    mov ecx, dword ptr [ebp - 0d8h]
L105782B3:
    lea edx, [eax + 1]
L105782B6:
    mov esi, eax
L105782B8:
    cmp edx, ecx
L105782BA:
    jle short L105782D7
L105782BC:
    sub eax, ecx
L105782BE:
    inc eax
L105782BF:
    push eax
L105782C0:
    lea ecx, [ebp - 0dch]
L105782C6:
    call GrowTimeStorage
L105782CB:
    mov eax, dword ptr [ebp - 0d0h]
L105782D1:
    mov edi, dword ptr [ebp - 0dch]
L105782D7:
    inc eax
L105782D8:
    mov dword ptr [ebp - 0d0h], eax
L105782DE:
    sub eax, esi
L105782E0:
    dec eax
L105782E1:
    test eax, eax
L105782E3:
    jle short L105782FA
L105782E5:
    add eax, eax
L105782E7:
    add eax, eax
L105782E9:
    push eax
L105782EA:
    lea ecx, [edi + esi*4]
L105782ED:
    push ecx
L105782EE:
    add ecx, 4
L105782F1:
    push ecx
L105782F2:
    call MoveBytes
L105782F7:
    add esp, 0ch
L105782FA:
    lea esi, [edi + esi*4]
L105782FD:
    test esi, esi
L105782FF:
    je short L1057830B
L10578301:
    mov ecx, dword ptr [ebp - 0b0h]
L10578307:
    mov edx, dword ptr [ecx]
L10578309:
    mov dword ptr [esi], edx
L1057830B:
    cmp byte ptr [ebp - 08eh], 0
L10578312:
    lea eax, [ebp - 048h]
L10578315:
    jne short L1057831A
L10578317:
    lea eax, [ebp - 030h]
L1057831A:
    push eax
L1057831B:
    mov eax, dword ptr [ebp - 0e4h]
L10578321:
    push eax
L10578322:
    lea ecx, [ebp - 0f0h]
L10578328:
    call InsertVectorBefore
L1057832D:
    xor esi, esi
L1057832F:
    mov dword ptr [ebp - 0c4h], esi
L10578335:
    cmp dword ptr [ebp - 0f4h], esi
L1057833B:
    je short L10578360
L1057833D:
    mov eax, dword ptr [ebp - 0f4h]
L10578343:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L10578349:
    mov ecx, dword ptr [ecx]
L1057834B:
    mov edx, dword ptr [ecx]
L1057834D:
    mov edx, dword ptr [edx + 4]
L10578350:
    lea eax, [eax + eax*2]
L10578353:
    add eax, eax
L10578355:
    add eax, eax
L10578357:
    push eax
L10578358:
    call edx
L1057835A:
    mov dword ptr [ebp - 0c4h], eax
L10578360:
    mov eax, dword ptr [ebp + 8]
L10578363:
    mov dword ptr [ebp - 094h], eax
L10578369:
    cmp eax, dword ptr [ebp + 0ch]
L1057836C:
    jg near ptr L10578596
L10578372:
    mov edx, dword ptr [ebp - 0d0h]
L10578378:
    lea eax, [eax + eax*2]
L1057837B:
    add eax, eax
L1057837D:
    add eax, eax
L1057837F:
    mov dword ptr [ebp - 08ch], eax
L10578385:
    jmp short L10578390
L10578387:
    lea esp, [esp + (PadDone - $ - 7)]
PadDone:
L1057838E:
    mov edi, edi
L10578390:
    mov ecx, dword ptr [ebp - 094h]
L10578396:
    mov eax, dword ptr [ebx + 068h]
L10578399:
    mov eax, dword ptr [eax + ecx*4]
L1057839C:
    mov ecx, dword ptr [edi]
L1057839E:
    cmp eax, ecx
L105783A0:
    jle short L105783B0
L105783A2:
    cmp esi, edx
L105783A4:
    jge short L105783B0
L105783A6:
    cmp eax, dword ptr [edi + esi*4]
L105783A9:
    jle short L105783B0
L105783AB:
    inc esi
L105783AC:
    cmp esi, edx
L105783AE:
    jl short L105783A6
L105783B0:
    test esi, esi
L105783B2:
    jle near ptr L105784E9
L105783B8:
    cmp esi, edx
L105783BA:
    jge near ptr L105784E7
L105783C0:
    mov edx, dword ptr [edi + esi*4]
L105783C3:
    mov ecx, dword ptr [edi + esi*4 - 4]
L105783C7:
    push 1
L105783C9:
    push edx
L105783CA:
    push ecx
L105783CB:
    push eax
L105783CC:
    call FractionOfTime
L105783D1:
    fstp dword ptr [ebp - 088h]
L105783D7:
    movss xmm4, dword ptr [ebp - 088h]
L105783DF:
    mov eax, dword ptr [ebp - 0f0h]
L105783E5:
    movss xmm0, dword ptr [__real@3f800000]
L105783ED:
    lea edx, [esi + esi*2]
L105783F0:
    movss xmm6, dword ptr [eax + edx*4 - 8]
L105783F6:
    movss xmm7, dword ptr [eax + edx*4 - 4]
L105783FC:
    movss xmm2, dword ptr [eax + edx*4 + 4]
L10578402:
    movss xmm3, dword ptr [eax + edx*4 + 8]
L10578408:
    lea eax, [eax + edx*4]
L1057840B:
    mov edx, dword ptr [ebp + 01ch]
L1057840E:
    movaps xmm1, xmm0
L10578411:
    subss xmm1, xmm4
L10578415:
    mulss xmm6, xmm1
L10578419:
    mulss xmm7, xmm1
L1057841D:
    movaps xmm5, xmm1
L10578420:
    mulss xmm5, dword ptr [eax - 0ch]
L10578425:
    movss xmm1, dword ptr [eax]
L10578429:
    mov eax, dword ptr [ebx + 098h]
L1057842F:
    add eax, dword ptr [ebp - 08ch]
L10578435:
    mulss xmm3, xmm4
L10578439:
    mulss xmm2, xmm4
L1057843D:
    lea ecx, [ebx + 098h]
L10578443:
    mulss xmm1, xmm4
L10578447:
    addss xmm3, xmm7
L1057844B:
    movss xmm7, dword ptr [ebp - 0f8h]
L10578453:
    addss xmm2, xmm6
L10578457:
    addss xmm1, xmm5
L1057845B:
    subss xmm0, xmm7
L1057845F:
    movaps xmm5, xmm0
L10578462:
    mulss xmm5, dword ptr [eax]
L10578466:
    movaps xmm6, xmm0
L10578469:
    mulss xmm6, dword ptr [eax + 4]
L1057846E:
    mulss xmm0, dword ptr [eax + 8]
L10578473:
    movaps xmm4, xmm7
L10578476:
    and edx, 7
L10578479:
    add esp, 010h
L1057847C:
    mulss xmm4, xmm1
L10578480:
    mulss xmm2, xmm7
L10578484:
    mulss xmm3, xmm7
L10578488:
    addss xmm4, xmm5
L1057848C:
    addss xmm2, xmm6
L10578490:
    addss xmm3, xmm0
L10578494:
    movss dword ptr [ebp - 010h], xmm4
L10578499:
    movss dword ptr [ebp - 0ch], xmm2
L1057849E:
    movss dword ptr [ebp - 8], xmm3
L105784A3:
    cmp dl, 7
L105784A6:
    je short L105784D7
L105784A8:
    mov dl, byte ptr [ebp + 01ch]
L105784AB:
    test dl, 1
L105784AE:
    jne short L105784B9
L105784B0:
    movss xmm0, dword ptr [eax]
L105784B4:
    movss dword ptr [ebp - 010h], xmm0
L105784B9:
    test dl, 2
L105784BC:
    jne short L105784C8
L105784BE:
    movss xmm0, dword ptr [eax + 4]
L105784C3:
    movss dword ptr [ebp - 0ch], xmm0
L105784C8:
    test dl, 4
L105784CB:
    jne short L105784D7
L105784CD:
    movss xmm0, dword ptr [eax + 8]
L105784D2:
    movss dword ptr [ebp - 8], xmm0
L105784D7:
    mov edx, dword ptr [ebp - 094h]
L105784DD:
    lea eax, [ebp - 010h]
L105784E0:
    push eax
L105784E1:
    push edx
L105784E2:
    jmp near ptr L1057856E
L105784E7:
    test esi, esi
L105784E9:
    jne near ptr L10578579
L105784EF:
    cmp eax, ecx
L105784F1:
    jne near ptr L10578579
L105784F7:
    mov eax, dword ptr [ebx + 098h]
L105784FD:
    add eax, dword ptr [ebp - 08ch]
L10578503:
    test byte ptr [ebp + 01ch], 1
L10578507:
    lea ecx, [ebx + 098h]
L1057850D:
    je short L1057851B
L1057850F:
    mov edx, dword ptr [ebp - 0f0h]
L10578515:
    movss xmm0, dword ptr [edx]
L10578519:
    jmp short L1057851F
L1057851B:
    movss xmm0, dword ptr [eax]
L1057851F:
    test byte ptr [ebp + 01ch], 2
L10578523:
    movss dword ptr [ebp - 0a8h], xmm0
L1057852B:
    je short L1057853A
L1057852D:
    mov edx, dword ptr [ebp - 0f0h]
L10578533:
    movss xmm0, dword ptr [edx + 4]
L10578538:
    jmp short L1057853F
L1057853A:
    movss xmm0, dword ptr [eax + 4]
L1057853F:
    test byte ptr [ebp + 01ch], 4
L10578543:
    movss dword ptr [ebp - 0a4h], xmm0
L1057854B:
    je short L10578553
L1057854D:
    mov eax, dword ptr [ebp - 0f0h]
L10578553:
    movss xmm0, dword ptr [eax + 8]
L10578558:
    mov eax, dword ptr [ebp - 094h]
L1057855E:
    lea edx, [ebp - 0a8h]
L10578564:
    push edx
L10578565:
    movss dword ptr [ebp - 0a0h], xmm0
L1057856D:
    push eax
L1057856E:
    call SetVector
L10578573:
    mov edx, dword ptr [ebp - 0d0h]
L10578579:
    mov eax, dword ptr [ebp - 094h]
L1057857F:
    add dword ptr [ebp - 08ch], 0ch
L10578586:
    inc eax
L10578587:
    mov dword ptr [ebp - 094h], eax
L1057858D:
    cmp eax, dword ptr [ebp + 0ch]
L10578590:
    jle near ptr L10578390
L10578596:
    cmp dword ptr [ebp - 0c4h], 0
L1057859D:
    je short L105785B5
L1057859F:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L105785A5:
    mov ecx, dword ptr [ecx]
L105785A7:
    mov edx, dword ptr [ecx]
L105785A9:
    mov eax, dword ptr [ebp - 0c4h]
L105785AF:
    mov edx, dword ptr [edx + 014h]
L105785B2:
    push eax
L105785B3:
    call edx
L105785B5:
    cmp dword ptr [ebp - 0e8h], 0
L105785BC:
    jl short L105785DC
L105785BE:
    cmp dword ptr [ebp - 0f0h], 0
L105785C5:
    je short L105785DC
L105785C7:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L105785CC:
    mov ecx, dword ptr [eax]
L105785CE:
    mov edx, dword ptr [ecx]
L105785D0:
    mov eax, dword ptr [ebp - 0f0h]
L105785D6:
    mov edx, dword ptr [edx + 014h]
L105785D9:
    push eax
L105785DA:
    call edx
L105785DC:
    cmp dword ptr [ebp - 0d4h], 0
L105785E3:
    jl short L105785F8
L105785E5:
    test edi, edi
L105785E7:
    je short L105785F8
L105785E9:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L105785EE:
    mov ecx, dword ptr [eax]
L105785F0:
    mov edx, dword ptr [ecx]
L105785F2:
    mov eax, dword ptr [edx + 014h]
L105785F5:
    push edi
L105785F6:
    call eax
L105785F8:
    pop edi
L105785F9:
    mov ecx, dword ptr [ebp - 4]
L105785FC:
    pop esi
L105785FD:
    xor ecx, ebp
L105785FF:
    pop ebx
L10578600:
    call CheckCookie
L10578605:
    mov esp, ebp
L10578607:
    pop ebp
L10578608:
    ret 018h
_MovieObjectsVectorRoundFilter ENDP
END

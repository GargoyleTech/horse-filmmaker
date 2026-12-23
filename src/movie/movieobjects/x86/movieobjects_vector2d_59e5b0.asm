; Recovered matrix animation helper or smooth-delete routine
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
InsertVec2 TEXTEQU <?InsertBefore@?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@QAEHHABVVector2D@@@Z>
EXTERN InsertVec2:NEAR
GrowTime TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTime:NEAR
InsertMultipleVec2 TEXTEQU <?InsertMultipleBefore@?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@QAEHHH@Z>
EXTERN InsertMultipleVec2:NEAR
SwapVec2 TEXTEQU <?SwapArray@?$CDmaArrayBase@VVector2D@@V?$CDmaDataInternal@V?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@@@@@QAEXAAV?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@@Z>
EXTERN SwapVec2:NEAR
GetKeyVec2 TEXTEQU <?GetKeyValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@H@Z>
EXTERN GetKeyVec2:NEAR
InsertManyVec2 TEXTEQU <_MovieObjectsInsertVector2DMany>
EXTERN InsertManyVec2:NEAR
GetVec2 TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVector2D@@@@QBEABVVector2D@@VDmeTime_t@@@Z>
EXTERN GetVec2:NEAR
BezierVec2 TEXTEQU <_MovieObjectsSampleVector2DBezier>
EXTERN BezierVec2:NEAR
SetAllVec2 TEXTEQU <?SetAllKeys@?$CDmeTypedLogLayer@VVector2D@@@@QAEXABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@@Z>
EXTERN SetAllVec2:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
MulTime TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
EXTERN MulTime:NEAR
Fraction TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
EXTERN Fraction:NEAR
CheckCookie TEXTEQU <@__security_check_cookie@4>
EXTERN CheckCookie:NEAR
DestroyVec2 TEXTEQU <??1?$CUtlVector@VVector2D@@V?$CUtlMemory@VVector2D@@H@@@@QAE@XZ>
EXTERN DestroyVec2:NEAR
DestroyTime TEXTEQU <??1?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAE@XZ>
EXTERN DestroyTime:NEAR
SecurityCookie TEXTEQU <___security_cookie>
EXTERN SecurityCookie:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
literal_a8a56c SEGMENT DWORD READONLY 'DATA'
__real@3f800000 DD 03F800000h
literal_a8a56c ENDS
literal_a8a87c SEGMENT DWORD READONLY 'DATA'
__real@3f000000 DD 03F000000h
literal_a8a87c ENDS
literal_a8bba0 SEGMENT DWORD READONLY 'DATA'
__real@3fe0000000000000 DQ 03FE0000000000000h
literal_a8bba0 ENDS
literal_a8c508 SEGMENT DWORD READONLY 'DATA'
__real@40400000 DD 040400000h
literal_a8c508 ENDS
literal_a8dfd4 SEGMENT DWORD READONLY 'DATA'
__real@38d1b717 DD 038D1B717h
literal_a8dfd4 ENDS
literal_aa53a0 SEGMENT DWORD READONLY 'DATA'
__real@3fd5555560000000 DQ 03FD5555560000000h
literal_aa53a0 ENDS
literal_b916f8 SEGMENT DWORD READONLY 'DATA'
__real@3fe5555560000000 DQ 03FE5555560000000h
literal_b916f8 ENDS
literal_b91700 SEGMENT DWORD READONLY 'DATA'
__real@3fd5555540000000 DQ 03FD5555540000000h
literal_b91700 ENDS
literal_b91708 SEGMENT DWORD READONLY 'DATA'
__real@3fe5555550000000 DQ 03FE5555550000000h
literal_b91708 ENDS
.code
PUBLIC _MovieObjectsVector2DSmoothDelete
_MovieObjectsVector2DSmoothDelete PROC
L1059E5B0:
    push ebp
L1059E5B1:
    mov ebp, esp
L1059E5B3:
    sub esp, 0b4h
L1059E5B9:
    mov eax, dword ptr [SecurityCookie]
L1059E5BE:
    xor eax, ebp
L1059E5C0:
    mov dword ptr [ebp - 4], eax
L1059E5C3:
    mov ecx, dword ptr [ebp + 014h]
L1059E5C6:
    mov eax, dword ptr [ebp + 018h]
L1059E5C9:
    push ebx
L1059E5CA:
    push esi
L1059E5CB:
    mov esi, dword ptr [ebp + 010h]
L1059E5CE:
    push edi
L1059E5CF:
    mov edi, dword ptr [ebp + 8]
L1059E5D2:
    mov dword ptr [ebp - 094h], ecx
L1059E5D8:
    mov dword ptr [ebp - 098h], eax
L1059E5DE:
    test esi, esi
L1059E5E0:
    je near ptr L1059EFAC
L1059E5E6:
    test ecx, ecx
L1059E5E8:
    je near ptr L1059EFAC
L1059E5EE:
    cmp dword ptr [esi + 074h], 2
L1059E5F2:
    jl near ptr L1059EFAC
L1059E5F8:
    cmp byte ptr [edi + 044h], 0
L1059E5FC:
    je short L1059E625
L1059E5FE:
    cmp byte ptr [edi + 045h], 0
L1059E602:
    je short L1059E625
L1059E604:
    test eax, eax
L1059E606:
    je short L1059E60A
L1059E608:
    mov esi, eax
L1059E60A:
    mov eax, dword ptr [ecx]
L1059E60C:
    mov edx, dword ptr [eax + 038h]
L1059E60F:
    push esi
L1059E610:
    call edx
L1059E612:
    pop edi
L1059E613:
    pop esi
L1059E614:
    pop ebx
L1059E615:
    mov ecx, dword ptr [ebp - 4]
L1059E618:
    xor ecx, ebp
L1059E61A:
    call CheckCookie
L1059E61F:
    mov esp, ebp
L1059E621:
    pop ebp
L1059E622:
    ret 01ch
L1059E625:
    mov eax, dword ptr [edi + 0ch]
L1059E628:
    mov ecx, dword ptr [ebp + 01ch]
L1059E62B:
    mov ebx, dword ptr [edi]
L1059E62D:
    mov dword ptr [ebp - 060h], eax
L1059E630:
    lea eax, [ecx + ebx]
L1059E633:
    push eax
L1059E634:
    mov ecx, esi
L1059E636:
    call GetVec2
L1059E63B:
    movss xmm0, dword ptr [eax]
L1059E63F:
    movss dword ptr [ebp - 0ch], xmm0
L1059E644:
    movss xmm0, dword ptr [eax + 4]
L1059E649:
    mov eax, dword ptr [ebp - 060h]
L1059E64C:
    add eax, dword ptr [ebp + 01ch]
L1059E64F:
    mov ecx, esi
L1059E651:
    push eax
L1059E652:
    movss dword ptr [ebp - 8], xmm0
L1059E657:
    call GetVec2
L1059E65C:
    movss xmm0, dword ptr [eax]
L1059E660:
    movss dword ptr [ebp - 0a0h], xmm0
L1059E668:
    movss xmm0, dword ptr [eax + 4]
L1059E66D:
    lea eax, [edi + 4]
L1059E670:
    mov dword ptr [ebp - 064h], eax
L1059E673:
    mov eax, dword ptr [eax]
L1059E675:
    add eax, dword ptr [ebp + 01ch]
L1059E678:
    mov ecx, esi
L1059E67A:
    push eax
L1059E67B:
    movss dword ptr [ebp - 09ch], xmm0
L1059E683:
    call GetVec2
L1059E688:
    movss xmm0, dword ptr [eax]
L1059E68C:
    movss dword ptr [ebp - 084h], xmm0
L1059E694:
    movss xmm0, dword ptr [eax + 4]
L1059E699:
    mov eax, dword ptr [edi + 8]
L1059E69C:
    add eax, dword ptr [ebp + 01ch]
L1059E69F:
    mov ecx, esi
L1059E6A1:
    push eax
L1059E6A2:
    movss dword ptr [ebp - 080h], xmm0
L1059E6A7:
    call GetVec2
L1059E6AC:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1059E6B2:
    movss xmm0, dword ptr [eax]
L1059E6B6:
    mov ecx, dword ptr [ecx]
L1059E6B8:
    mov edx, dword ptr [ecx]
L1059E6BA:
    movss dword ptr [ebp - 090h], xmm0
L1059E6C2:
    movss xmm0, dword ptr [eax + 4]
L1059E6C7:
    mov eax, dword ptr [edx + 4]
L1059E6CA:
    push 020h
L1059E6CC:
    movss dword ptr [ebp - 08ch], xmm0
L1059E6D4:
    mov dword ptr [ebp - 078h], 8
L1059E6DB:
    mov dword ptr [ebp - 074h], 0
L1059E6E2:
    call eax
L1059E6E4:
    xor ecx, ecx
L1059E6E6:
    mov dword ptr [ebp - 070h], ecx
L1059E6E9:
    mov dword ptr [ebp - 0ach], ecx
L1059E6EF:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L1059E6F5:
    mov ecx, dword ptr [ecx]
L1059E6F7:
    mov edx, dword ptr [ecx]
L1059E6F9:
    mov dword ptr [ebp - 07ch], eax
L1059E6FC:
    mov dword ptr [ebp - 06ch], eax
L1059E6FF:
    mov eax, dword ptr [edx + 4]
L1059E702:
    push 040h
L1059E704:
    mov dword ptr [ebp - 0b0h], 8
L1059E70E:
    call eax
L1059E710:
    mov ecx, dword ptr [ebp + 0ch]
L1059E713:
    movss xmm0, dword ptr [__real@40400000]
L1059E71B:
    push ecx
L1059E71C:
    lea edx, [ebp - 04ch]
L1059E71F:
    mov dword ptr [ebp - 068h], ecx
L1059E722:
    movss dword ptr [esp], xmm0
L1059E727:
    push edx
L1059E728:
    lea ecx, [ebp - 068h]
L1059E72B:
    mov dword ptr [ebp - 0b4h], eax
L1059E731:
    mov dword ptr [ebp - 0a8h], 0
L1059E73B:
    mov dword ptr [ebp - 0a4h], eax
L1059E741:
    call MulTime
L1059E746:
    mov eax, dword ptr [ebp - 064h]
L1059E749:
    mov ecx, dword ptr [eax]
L1059E74B:
    cmp ecx, dword ptr [edi]
L1059E74D:
    jle near ptr L1059EA12
L1059E753:
    cmp byte ptr [edi + 044h], 0
L1059E757:
    jne near ptr L1059EA12
L1059E75D:
    mov edx, dword ptr [ebp + 0ch]
L1059E760:
    lea eax, [edx + ebx - 1]
L1059E764:
    lea ecx, [ebx + 2]
L1059E767:
    mov dword ptr [ebp - 050h], eax
L1059E76A:
    cmp eax, ecx
L1059E76C:
    jg short L1059E771
L1059E76E:
    mov dword ptr [ebp - 050h], ecx
L1059E771:
    mov ecx, dword ptr [ebp + 01ch]
L1059E774:
    lea eax, [ebp - 050h]
L1059E777:
    mov eax, dword ptr [eax]
L1059E779:
    mov dword ptr [ebp - 05ch], eax
L1059E77C:
    lea eax, [ecx + ebx + 1]
L1059E780:
    push eax
L1059E781:
    mov ecx, esi
L1059E783:
    call GetVec2
L1059E788:
    movss xmm0, dword ptr [eax]
L1059E78C:
    movss dword ptr [ebp - 058h], xmm0
L1059E791:
    movss xmm0, dword ptr [eax + 4]
L1059E796:
    mov eax, dword ptr [ebp - 05ch]
L1059E799:
    add eax, dword ptr [ebp + 01ch]
L1059E79C:
    mov ecx, esi
L1059E79E:
    push eax
L1059E79F:
    movss dword ptr [ebp - 054h], xmm0
L1059E7A4:
    call GetVec2
L1059E7A9:
    mov ecx, dword ptr [ebp - 064h]
L1059E7AC:
    movd xmm3, dword ptr [ecx]
L1059E7B0:
    movd xmm0, dword ptr [edi]
L1059E7B4:
    mov ecx, dword ptr [ebp - 068h]
L1059E7B7:
    movss xmm1, dword ptr [eax]
L1059E7BB:
    movss xmm2, dword ptr [eax + 4]
L1059E7C0:
    cvtdq2pd xmm0, xmm0
L1059E7C4:
    mulsd xmm0, qword ptr [__real@3fe5555550000000]
L1059E7CC:
    cvtdq2pd xmm3, xmm3
L1059E7D0:
    mulsd xmm3, qword ptr [__real@3fd5555560000000]
L1059E7D8:
    addsd xmm0, xmm3
L1059E7DC:
    cvttsd2si eax, xmm0
L1059E7E0:
    add ecx, ebx
L1059E7E2:
    mov dword ptr [ebp - 088h], eax
L1059E7E8:
    cmp eax, ecx
L1059E7EA:
    jge short L1059E7F4
L1059E7EC:
    lea ecx, [ebp - 088h]
L1059E7F2:
    jmp short L1059E7FA
L1059E7F4:
    mov dword ptr [ebp - 050h], ecx
L1059E7F7:
    lea ecx, [ebp - 050h]
L1059E7FA:
    mov edx, dword ptr [ecx]
L1059E7FC:
    subss xmm1, dword ptr [ebp - 058h]
L1059E801:
    subss xmm2, dword ptr [ebp - 054h]
L1059E806:
    movss xmm3, dword ptr [__real@38d1b717]
L1059E80E:
    movss xmm0, dword ptr [__real@3f800000]
L1059E816:
    lea ecx, [ebx + 1]
L1059E819:
    mov dword ptr [ebp - 050h], ecx
L1059E81C:
    mov ecx, dword ptr [ebp - 05ch]
L1059E81F:
    sub ecx, dword ptr [ebp - 050h]
L1059E822:
    xorps xmm4, xmm4
L1059E825:
    cvtsi2ss xmm4, ecx
L1059E829:
    mulss xmm4, xmm3
L1059E82D:
    divss xmm0, xmm4
L1059E831:
    mulss xmm1, xmm0
L1059E835:
    mulss xmm2, xmm0
L1059E839:
    mov ecx, edx
L1059E83B:
    sub ecx, ebx
L1059E83D:
    xorps xmm0, xmm0
L1059E840:
    cvtsi2ss xmm0, ecx
L1059E844:
    mulss xmm0, xmm3
L1059E848:
    mulss xmm1, xmm0
L1059E84C:
    addss xmm1, dword ptr [ebp - 0ch]
L1059E851:
    mulss xmm2, xmm0
L1059E855:
    addss xmm2, dword ptr [ebp - 8]
L1059E85A:
    mov dword ptr [ebp - 04ch], edx
L1059E85D:
    movss dword ptr [ebp - 058h], xmm1
L1059E862:
    movss dword ptr [ebp - 054h], xmm2
L1059E867:
    cmp edx, eax
L1059E869:
    jge short L1059E892
L1059E86B:
    mov ecx, dword ptr [edi + 018h]
L1059E86E:
    add ecx, edx
L1059E870:
    cmp eax, ecx
L1059E872:
    jge short L1059E87C
L1059E874:
    lea eax, [ebp - 088h]
L1059E87A:
    jmp short L1059E882
L1059E87C:
    mov dword ptr [ebp - 050h], ecx
L1059E87F:
    lea eax, [ebp - 050h]
L1059E882:
    mov eax, dword ptr [eax]
L1059E884:
    add eax, dword ptr [ebp + 01ch]
L1059E887:
    mov ecx, esi
L1059E889:
    push eax
L1059E88A:
    call GetVec2
L1059E88F:
    mov edx, dword ptr [ebp - 04ch]
L1059E892:
    mov al, byte ptr [edi + 045h]
L1059E895:
    mov ecx, dword ptr [ebp - 064h]
L1059E898:
    mov dword ptr [ebp - 024h], ebx
L1059E89B:
    mov dword ptr [ebp - 020h], edx
L1059E89E:
    test al, al
L1059E8A0:
    je short L1059E8D0
L1059E8A2:
    movd xmm1, dword ptr [ecx]
L1059E8A6:
    movd xmm0, dword ptr [edi]
L1059E8AA:
    cvtdq2pd xmm0, xmm0
L1059E8AE:
    mulsd xmm0, qword ptr [__real@3fd5555540000000]
L1059E8B6:
    cvtdq2pd xmm1, xmm1
L1059E8BA:
    mulsd xmm1, qword ptr [__real@3fe5555560000000]
L1059E8C2:
    addsd xmm0, xmm1
L1059E8C6:
    cvttsd2si ecx, xmm0
L1059E8CA:
    mov dword ptr [ebp - 04ch], ecx
L1059E8CD:
    lea ecx, [ebp - 04ch]
L1059E8D0:
    mov ecx, dword ptr [ecx]
L1059E8D2:
    mov dword ptr [ebp - 01ch], ecx
L1059E8D5:
    mov ecx, dword ptr [ebp - 064h]
L1059E8D8:
    test al, al
L1059E8DA:
    jne short L1059E903
L1059E8DC:
    movd xmm1, dword ptr [ecx]
L1059E8E0:
    movd xmm0, dword ptr [edi + 8]
L1059E8E5:
    cvtdq2pd xmm0, xmm0
L1059E8E9:
    cvtdq2pd xmm1, xmm1
L1059E8ED:
    addsd xmm0, xmm1
L1059E8F1:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L1059E8F9:
    cvttsd2si ecx, xmm0
L1059E8FD:
    mov dword ptr [ebp - 04ch], ecx
L1059E900:
    lea ecx, [ebp - 04ch]
L1059E903:
    movss xmm0, dword ptr [ebp - 0ch]
L1059E908:
    mov ecx, dword ptr [ecx]
L1059E90A:
    movss xmm2, dword ptr [ebp - 084h]
L1059E912:
    movss xmm3, dword ptr [ebp - 080h]
L1059E917:
    movss dword ptr [ebp - 048h], xmm0
L1059E91C:
    movss xmm0, dword ptr [ebp - 8]
L1059E921:
    movss dword ptr [ebp - 044h], xmm0
L1059E926:
    movss xmm0, dword ptr [ebp - 058h]
L1059E92B:
    movss dword ptr [ebp - 040h], xmm0
L1059E930:
    movss xmm0, dword ptr [ebp - 054h]
L1059E935:
    test al, al
L1059E937:
    mov dword ptr [ebp - 018h], ecx
L1059E93A:
    movss dword ptr [ebp - 03ch], xmm0
L1059E93F:
    movss dword ptr [ebp - 038h], xmm2
L1059E944:
    movss dword ptr [ebp - 034h], xmm3
L1059E949:
    lea eax, [ebp - 058h]
L1059E94C:
    je short L1059E95A
L1059E94E:
    movss dword ptr [ebp - 058h], xmm2
L1059E953:
    movss dword ptr [ebp - 054h], xmm3
L1059E958:
    jmp short L1059E994
L1059E95A:
    movss xmm4, dword ptr [__real@3f000000]
L1059E962:
    movss xmm0, dword ptr [ebp - 090h]
L1059E96A:
    movss xmm1, dword ptr [ebp - 08ch]
L1059E972:
    mulss xmm2, xmm4
L1059E976:
    mulss xmm3, xmm4
L1059E97A:
    mulss xmm0, xmm4
L1059E97E:
    mulss xmm1, xmm4
L1059E982:
    addss xmm0, xmm2
L1059E986:
    addss xmm1, xmm3
L1059E98A:
    movss dword ptr [ebp - 058h], xmm0
L1059E98F:
    movss dword ptr [ebp - 054h], xmm1
L1059E994:
    cmp byte ptr [ebp + 020h], 0
L1059E998:
    movss xmm0, dword ptr [eax]
L1059E99C:
    movss dword ptr [ebp - 030h], xmm0
L1059E9A1:
    movss xmm0, dword ptr [eax + 4]
L1059E9A6:
    movss dword ptr [ebp - 02ch], xmm0
L1059E9AB:
    jne short L1059E9CE
L1059E9AD:
    lea edx, [ebp - 0b4h]
L1059E9B3:
    push edx
L1059E9B4:
    lea eax, [ebp - 07ch]
L1059E9B7:
    push eax
L1059E9B8:
    mov eax, dword ptr [ebp + 0ch]
L1059E9BB:
    lea ecx, [ebp - 048h]
L1059E9BE:
    push ecx
L1059E9BF:
    lea edx, [ebp - 024h]
L1059E9C2:
    push edx
L1059E9C3:
    push eax
L1059E9C4:
    call BezierVec2
L1059E9C9:
    add esp, 014h
L1059E9CC:
    jmp short L1059EA42
L1059E9CE:
    mov eax, dword ptr [ebp - 07ch]
L1059E9D1:
    mov dword ptr [ebp - 070h], 4
L1059E9D8:
    mov dword ptr [ebp - 06ch], eax
L1059E9DB:
    test eax, eax
L1059E9DD:
    je short L1059E9E1
L1059E9DF:
    mov dword ptr [eax], ebx
L1059E9E1:
    lea ebx, [eax + 4]
L1059E9E4:
    test ebx, ebx
L1059E9E6:
    je short L1059E9EA
L1059E9E8:
    mov dword ptr [ebx], edx
L1059E9EA:
    lea edx, [eax + 8]
L1059E9ED:
    test edx, edx
L1059E9EF:
    je short L1059E9F6
L1059E9F1:
    mov ebx, dword ptr [ebp - 01ch]
L1059E9F4:
    mov dword ptr [edx], ebx
L1059E9F6:
    add eax, 0ch
L1059E9F9:
    je short L1059E9FD
L1059E9FB:
    mov dword ptr [eax], ecx
L1059E9FD:
    lea ecx, [ebp - 048h]
L1059EA00:
    push ecx
L1059EA01:
    push 4
L1059EA03:
    push 0
L1059EA05:
    lea ecx, [ebp - 0b4h]
L1059EA0B:
    call InsertManyVec2
L1059EA10:
    jmp short L1059EA42
L1059EA12:
    mov eax, dword ptr [ebp - 07ch]
L1059EA15:
    mov dword ptr [ebp - 070h], 1
L1059EA1C:
    mov dword ptr [ebp - 06ch], eax
L1059EA1F:
    test eax, eax
L1059EA21:
    je short L1059EA25
L1059EA23:
    mov dword ptr [eax], ebx
L1059EA25:
    cmp byte ptr [edi + 044h], 0
L1059EA29:
    lea eax, [ebp - 090h]
L1059EA2F:
    jne short L1059EA34
L1059EA31:
    lea eax, [ebp - 0ch]
L1059EA34:
    push eax
L1059EA35:
    push 0
L1059EA37:
    lea ecx, [ebp - 0b4h]
L1059EA3D:
    call InsertVec2
L1059EA42:
    mov edx, dword ptr [edi + 0ch]
L1059EA45:
    lea eax, [edi + 0ch]
L1059EA48:
    mov dword ptr [ebp - 050h], eax
L1059EA4B:
    lea eax, [edi + 8]
L1059EA4E:
    mov dword ptr [ebp - 05ch], eax
L1059EA51:
    cmp edx, dword ptr [eax]
L1059EA53:
    jle near ptr L1059ED9F
L1059EA59:
    cmp byte ptr [edi + 045h], 0
L1059EA5D:
    jne near ptr L1059ED9F
L1059EA63:
    mov eax, dword ptr [ebp - 060h]
L1059EA66:
    lea ecx, [eax - 2]
L1059EA69:
    sub eax, dword ptr [ebp + 0ch]
L1059EA6C:
    inc eax
L1059EA6D:
    mov dword ptr [ebp - 04ch], eax
L1059EA70:
    cmp eax, ecx
L1059EA72:
    jl short L1059EA77
L1059EA74:
    mov dword ptr [ebp - 04ch], ecx
L1059EA77:
    lea eax, [ebp - 04ch]
L1059EA7A:
    mov ebx, dword ptr [eax]
L1059EA7C:
    mov eax, dword ptr [ebp - 060h]
L1059EA7F:
    dec eax
L1059EA80:
    add eax, dword ptr [ebp + 01ch]
L1059EA83:
    mov ecx, esi
L1059EA85:
    push eax
L1059EA86:
    call GetVec2
L1059EA8B:
    movss xmm0, dword ptr [eax]
L1059EA8F:
    mov edx, dword ptr [ebp + 01ch]
L1059EA92:
    movss dword ptr [ebp - 058h], xmm0
L1059EA97:
    movss xmm0, dword ptr [eax + 4]
L1059EA9C:
    lea eax, [edx + ebx]
L1059EA9F:
    push eax
L1059EAA0:
    mov ecx, esi
L1059EAA2:
    movss dword ptr [ebp - 054h], xmm0
L1059EAA7:
    call GetVec2
L1059EAAC:
    movss xmm1, dword ptr [eax]
L1059EAB0:
    movss xmm2, dword ptr [eax + 4]
L1059EAB5:
    mov eax, dword ptr [ebp - 050h]
L1059EAB8:
    movd xmm0, dword ptr [eax]
L1059EABC:
    mov ecx, dword ptr [ebp - 05ch]
L1059EABF:
    movd xmm3, dword ptr [ecx]
L1059EAC3:
    mov eax, dword ptr [ebp - 060h]
L1059EAC6:
    sub eax, dword ptr [ebp - 068h]
L1059EAC9:
    cvtdq2pd xmm0, xmm0
L1059EACD:
    mulsd xmm0, qword ptr [__real@3fe5555550000000]
L1059EAD5:
    cvtdq2pd xmm3, xmm3
L1059EAD9:
    mulsd xmm3, qword ptr [__real@3fd5555560000000]
L1059EAE1:
    addsd xmm0, xmm3
L1059EAE5:
    cvttsd2si ecx, xmm0
L1059EAE9:
    mov dword ptr [ebp - 088h], ecx
L1059EAEF:
    cmp ecx, eax
L1059EAF1:
    jle short L1059EAFB
L1059EAF3:
    lea eax, [ebp - 088h]
L1059EAF9:
    jmp short L1059EB01
L1059EAFB:
    mov dword ptr [ebp - 04ch], eax
L1059EAFE:
    lea eax, [ebp - 04ch]
L1059EB01:
    mov edx, dword ptr [eax]
L1059EB03:
    mov eax, dword ptr [ebp - 060h]
L1059EB06:
    subss xmm1, dword ptr [ebp - 058h]
L1059EB0B:
    subss xmm2, dword ptr [ebp - 054h]
L1059EB10:
    movss xmm0, dword ptr [__real@3f800000]
L1059EB18:
    dec eax
L1059EB19:
    sub ebx, eax
L1059EB1B:
    xorps xmm4, xmm4
L1059EB1E:
    cvtsi2ss xmm4, ebx
L1059EB22:
    mulss xmm4, dword ptr [__real@38d1b717]
L1059EB2A:
    divss xmm0, xmm4
L1059EB2E:
    mulss xmm1, xmm0
L1059EB32:
    mulss xmm2, xmm0
L1059EB36:
    mov eax, edx
L1059EB38:
    sub eax, dword ptr [ebp - 060h]
L1059EB3B:
    xorps xmm0, xmm0
L1059EB3E:
    cvtsi2ss xmm0, eax
L1059EB42:
    mulss xmm0, dword ptr [__real@38d1b717]
L1059EB4A:
    mulss xmm1, xmm0
L1059EB4E:
    addss xmm1, dword ptr [ebp - 0a0h]
L1059EB56:
    mulss xmm2, xmm0
L1059EB5A:
    addss xmm2, dword ptr [ebp - 09ch]
L1059EB62:
    mov dword ptr [ebp - 068h], edx
L1059EB65:
    movss dword ptr [ebp - 058h], xmm1
L1059EB6A:
    movss dword ptr [ebp - 054h], xmm2
L1059EB6F:
    cmp edx, ecx
L1059EB71:
    jle short L1059EB9A
L1059EB73:
    mov eax, edx
L1059EB75:
    sub eax, dword ptr [edi + 018h]
L1059EB78:
    cmp ecx, eax
L1059EB7A:
    jle short L1059EB84
L1059EB7C:
    lea eax, [ebp - 088h]
L1059EB82:
    jmp short L1059EB8A
L1059EB84:
    mov dword ptr [ebp - 04ch], eax
L1059EB87:
    lea eax, [ebp - 04ch]
L1059EB8A:
    mov eax, dword ptr [eax]
L1059EB8C:
    add eax, dword ptr [ebp + 01ch]
L1059EB8F:
    mov ecx, esi
L1059EB91:
    push eax
L1059EB92:
    call GetVec2
L1059EB97:
    mov edx, dword ptr [ebp - 068h]
L1059EB9A:
    mov cl, byte ptr [edi + 044h]
L1059EB9D:
    mov eax, dword ptr [ebp - 05ch]
L1059EBA0:
    test cl, cl
L1059EBA2:
    je short L1059EBA8
L1059EBA4:
    mov esi, eax
L1059EBA6:
    jmp short L1059EBD1
L1059EBA8:
    mov esi, dword ptr [ebp - 064h]
L1059EBAB:
    movd xmm1, dword ptr [esi]
L1059EBAF:
    movd xmm0, dword ptr [eax]
L1059EBB3:
    cvtdq2pd xmm0, xmm0
L1059EBB7:
    cvtdq2pd xmm1, xmm1
L1059EBBB:
    addsd xmm0, xmm1
L1059EBBF:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L1059EBC7:
    cvttsd2si esi, xmm0
L1059EBCB:
    mov dword ptr [ebp - 04ch], esi
L1059EBCE:
    lea esi, [ebp - 04ch]
L1059EBD1:
    mov esi, dword ptr [esi]
L1059EBD3:
    mov dword ptr [ebp - 014h], esi
L1059EBD6:
    test cl, cl
L1059EBD8:
    je short L1059EC0B
L1059EBDA:
    mov esi, dword ptr [ebp - 050h]
L1059EBDD:
    movd xmm1, dword ptr [eax]
L1059EBE1:
    movd xmm0, dword ptr [esi]
L1059EBE5:
    cvtdq2pd xmm0, xmm0
L1059EBE9:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L1059EBF1:
    cvtdq2pd xmm1, xmm1
L1059EBF5:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L1059EBFD:
    addsd xmm0, xmm1
L1059EC01:
    cvttsd2si eax, xmm0
L1059EC05:
    mov dword ptr [ebp - 04ch], eax
L1059EC08:
    lea eax, [ebp - 04ch]
L1059EC0B:
    mov eax, dword ptr [eax]
L1059EC0D:
    movss xmm5, dword ptr [ebp - 090h]
L1059EC15:
    movss xmm6, dword ptr [ebp - 08ch]
L1059EC1D:
    mov dword ptr [ebp - 010h], eax
L1059EC20:
    mov eax, dword ptr [ebp - 060h]
L1059EC23:
    mov dword ptr [ebp - 8], eax
L1059EC26:
    mov dword ptr [ebp - 0ch], edx
L1059EC29:
    lea eax, [ebp - 084h]
L1059EC2F:
    test cl, cl
L1059EC31:
    je short L1059EC42
L1059EC33:
    movss dword ptr [ebp - 084h], xmm5
L1059EC3B:
    movss dword ptr [ebp - 080h], xmm6
L1059EC40:
    jmp short L1059EC88
L1059EC42:
    movss xmm2, dword ptr [__real@3f000000]
L1059EC4A:
    movss xmm0, dword ptr [ebp - 084h]
L1059EC52:
    mulss xmm0, xmm2
L1059EC56:
    movaps xmm3, xmm0
L1059EC59:
    movss xmm0, dword ptr [ebp - 080h]
L1059EC5E:
    mulss xmm0, xmm2
L1059EC62:
    movaps xmm4, xmm0
L1059EC65:
    movaps xmm0, xmm5
L1059EC68:
    movaps xmm1, xmm6
L1059EC6B:
    mulss xmm0, xmm2
L1059EC6F:
    mulss xmm1, xmm2
L1059EC73:
    addss xmm0, xmm3
L1059EC77:
    addss xmm1, xmm4
L1059EC7B:
    movss dword ptr [ebp - 084h], xmm0
L1059EC83:
    movss dword ptr [ebp - 080h], xmm1
L1059EC88:
    cmp byte ptr [ebp + 020h], 0
L1059EC8C:
    movss xmm0, dword ptr [eax]
L1059EC90:
    movss dword ptr [ebp - 048h], xmm0
L1059EC95:
    movss xmm0, dword ptr [eax + 4]
L1059EC9A:
    movss dword ptr [ebp - 044h], xmm0
L1059EC9F:
    movss xmm0, dword ptr [ebp - 058h]
L1059ECA4:
    movss dword ptr [ebp - 038h], xmm0
L1059ECA9:
    movss xmm0, dword ptr [ebp - 054h]
L1059ECAE:
    movss dword ptr [ebp - 034h], xmm0
L1059ECB3:
    movss xmm0, dword ptr [ebp - 0a0h]
L1059ECBB:
    movss dword ptr [ebp - 030h], xmm0
L1059ECC0:
    movss xmm0, dword ptr [ebp - 09ch]
L1059ECC8:
    movss dword ptr [ebp - 040h], xmm5
L1059ECCD:
    movss dword ptr [ebp - 03ch], xmm6
L1059ECD2:
    movss dword ptr [ebp - 02ch], xmm0
L1059ECD7:
    jne short L1059ED00
L1059ECD9:
    lea ecx, [ebp - 0b4h]
L1059ECDF:
    push ecx
L1059ECE0:
    lea edx, [ebp - 07ch]
L1059ECE3:
    push edx
L1059ECE4:
    mov edx, dword ptr [ebp + 0ch]
L1059ECE7:
    lea eax, [ebp - 048h]
L1059ECEA:
    push eax
L1059ECEB:
    lea ecx, [ebp - 014h]
L1059ECEE:
    push ecx
L1059ECEF:
    push edx
L1059ECF0:
    call BezierVec2
L1059ECF5:
    mov ebx, dword ptr [ebp - 07ch]
L1059ECF8:
    add esp, 014h
L1059ECFB:
    jmp near ptr L1059EE17
L1059ED00:
    mov edi, dword ptr [ebp - 070h]
L1059ED03:
    mov ecx, dword ptr [ebp - 078h]
L1059ED06:
    lea eax, [edi + 4]
L1059ED09:
    mov esi, edi
L1059ED0B:
    mov dword ptr [ebp - 04ch], eax
L1059ED0E:
    cmp eax, ecx
L1059ED10:
    jle short L1059ED26
L1059ED12:
    sub edi, ecx
L1059ED14:
    add edi, 4
L1059ED17:
    push edi
L1059ED18:
    lea ecx, [ebp - 07ch]
L1059ED1B:
    call GrowTime
L1059ED20:
    mov edi, dword ptr [ebp - 070h]
L1059ED23:
    mov edx, dword ptr [ebp - 068h]
L1059ED26:
    mov ebx, dword ptr [ebp - 07ch]
L1059ED29:
    add edi, 4
L1059ED2C:
    mov eax, edi
L1059ED2E:
    sub eax, esi
L1059ED30:
    sub eax, 4
L1059ED33:
    mov dword ptr [ebp - 070h], edi
L1059ED36:
    mov dword ptr [ebp - 06ch], ebx
L1059ED39:
    test eax, eax
L1059ED3B:
    jle short L1059ED58
L1059ED3D:
    mov edx, dword ptr [ebp - 04ch]
L1059ED40:
    add eax, eax
L1059ED42:
    add eax, eax
L1059ED44:
    push eax
L1059ED45:
    lea ecx, [ebx + esi*4]
L1059ED48:
    push ecx
L1059ED49:
    lea eax, [ebx + edx*4]
L1059ED4C:
    push eax
L1059ED4D:
    call MoveBytes
L1059ED52:
    mov edx, dword ptr [ebp - 068h]
L1059ED55:
    add esp, 0ch
L1059ED58:
    lea eax, [ebx + esi*4]
L1059ED5B:
    test eax, eax
L1059ED5D:
    je short L1059ED64
L1059ED5F:
    mov ecx, dword ptr [ebp - 014h]
L1059ED62:
    mov dword ptr [eax], ecx
L1059ED64:
    add eax, 4
L1059ED67:
    je short L1059ED6E
L1059ED69:
    mov ecx, dword ptr [ebp - 010h]
L1059ED6C:
    mov dword ptr [eax], ecx
L1059ED6E:
    lea eax, [ebx + esi*4 + 8]
L1059ED72:
    test eax, eax
L1059ED74:
    je short L1059ED78
L1059ED76:
    mov dword ptr [eax], edx
L1059ED78:
    lea eax, [ebx + esi*4 + 0ch]
L1059ED7C:
    test eax, eax
L1059ED7E:
    je short L1059ED85
L1059ED80:
    mov edx, dword ptr [ebp - 060h]
L1059ED83:
    mov dword ptr [eax], edx
L1059ED85:
    mov ecx, dword ptr [ebp - 0a8h]
L1059ED8B:
    lea eax, [ebp - 048h]
L1059ED8E:
    push eax
L1059ED8F:
    push 4
L1059ED91:
    push ecx
L1059ED92:
    lea ecx, [ebp - 0b4h]
L1059ED98:
    call InsertManyVec2
L1059ED9D:
    jmp short L1059EE1A
L1059ED9F:
    mov esi, dword ptr [ebp - 070h]
L1059EDA2:
    mov eax, dword ptr [ebp - 078h]
L1059EDA5:
    lea edx, [esi + 1]
L1059EDA8:
    cmp edx, eax
L1059EDAA:
    jle short L1059EDBA
L1059EDAC:
    mov ecx, esi
L1059EDAE:
    sub ecx, eax
L1059EDB0:
    inc ecx
L1059EDB1:
    push ecx
L1059EDB2:
    lea ecx, [ebp - 07ch]
L1059EDB5:
    call GrowTime
L1059EDBA:
    mov eax, dword ptr [ebp - 070h]
L1059EDBD:
    mov ebx, dword ptr [ebp - 07ch]
L1059EDC0:
    inc eax
L1059EDC1:
    mov dword ptr [ebp - 070h], eax
L1059EDC4:
    sub eax, esi
L1059EDC6:
    dec eax
L1059EDC7:
    mov dword ptr [ebp - 06ch], ebx
L1059EDCA:
    test eax, eax
L1059EDCC:
    jle short L1059EDE6
L1059EDCE:
    lea edx, [eax*4]
L1059EDD5:
    push edx
L1059EDD6:
    lea ecx, [ebx + esi*4]
L1059EDD9:
    push ecx
L1059EDDA:
    add ecx, 4
L1059EDDD:
    push ecx
L1059EDDE:
    call MoveBytes
L1059EDE3:
    add esp, 0ch
L1059EDE6:
    lea esi, [ebx + esi*4]
L1059EDE9:
    test esi, esi
L1059EDEB:
    je short L1059EDF2
L1059EDED:
    mov eax, dword ptr [ebp - 060h]
L1059EDF0:
    mov dword ptr [esi], eax
L1059EDF2:
    cmp byte ptr [edi + 045h], 0
L1059EDF6:
    lea eax, [ebp - 084h]
L1059EDFC:
    jne short L1059EE04
L1059EDFE:
    lea eax, [ebp - 0a0h]
L1059EE04:
    mov ecx, dword ptr [ebp - 0a8h]
L1059EE0A:
    push eax
L1059EE0B:
    push ecx
L1059EE0C:
    lea ecx, [ebp - 0b4h]
L1059EE12:
    call InsertVec2
L1059EE17:
    mov edi, dword ptr [ebp - 070h]
L1059EE1A:
    mov eax, dword ptr [ebp - 098h]
L1059EE20:
    test eax, eax
L1059EE22:
    je near ptr L1059EF83
L1059EE28:
    cmp byte ptr [ebp + 020h], 0
L1059EE2C:
    jne near ptr L1059EF83
L1059EE32:
    mov edx, dword ptr [eax + 074h]
L1059EE35:
    mov ecx, dword ptr [ebp - 094h]
L1059EE3B:
    mov dword ptr [ebp - 05ch], edx
L1059EE3E:
    mov edx, dword ptr [ecx]
L1059EE40:
    push eax
L1059EE41:
    mov eax, dword ptr [edx + 038h]
L1059EE44:
    xor esi, esi
L1059EE46:
    call eax
L1059EE48:
    test edi, edi
L1059EE4A:
    jle near ptr L1059EF99
L1059EE50:
    mov ecx, dword ptr [ebp - 05ch]
L1059EE53:
    xor edi, edi
L1059EE55:
    push ecx
L1059EE56:
    push edi
L1059EE57:
    lea ecx, [ebp - 028h]
L1059EE5A:
    mov dword ptr [ebp - 028h], edi
L1059EE5D:
    mov dword ptr [ebp - 024h], edi
L1059EE60:
    mov dword ptr [ebp - 020h], edi
L1059EE63:
    mov dword ptr [ebp - 018h], edi
L1059EE66:
    mov dword ptr [ebp - 01ch], edi
L1059EE69:
    call InsertMultipleVec2
L1059EE6E:
    cmp dword ptr [ebp - 05ch], esi
L1059EE71:
    jle near ptr L1059EF64
L1059EE77:
    mov edx, dword ptr [ebp - 070h]
L1059EE7A:
    lea ebx, [ebx + (L1059EFBC - $ - 0142h)]
L1059EE80:
    mov eax, dword ptr [ebp - 098h]
L1059EE86:
    mov ecx, dword ptr [eax + 068h]
L1059EE89:
    mov eax, dword ptr [ecx + edi*4]
L1059EE8C:
    mov ecx, dword ptr [ebx]
L1059EE8E:
    cmp eax, ecx
L1059EE90:
    jle short L1059EEA0
L1059EE92:
    cmp esi, edx
L1059EE94:
    jge short L1059EEA0
L1059EE96:
    cmp eax, dword ptr [ebx + esi*4]
L1059EE99:
    jle short L1059EEA0
L1059EE9B:
    inc esi
L1059EE9C:
    cmp esi, edx
L1059EE9E:
    jl short L1059EE96
L1059EEA0:
    test esi, esi
L1059EEA2:
    jle short L1059EF17
L1059EEA4:
    cmp esi, edx
L1059EEA6:
    jge short L1059EF15
L1059EEA8:
    mov edx, dword ptr [ebx + esi*4]
L1059EEAB:
    mov ecx, dword ptr [ebx + esi*4 - 4]
L1059EEAF:
    push 1
L1059EEB1:
    push edx
L1059EEB2:
    push ecx
L1059EEB3:
    push eax
L1059EEB4:
    call Fraction
L1059EEB9:
    fstp dword ptr [ebp - 04ch]
L1059EEBC:
    mov eax, dword ptr [ebp - 0b4h]
L1059EEC2:
    movss xmm4, dword ptr [ebp - 04ch]
L1059EEC7:
    movss xmm3, dword ptr [eax + esi*8 - 4]
L1059EECD:
    movss xmm0, dword ptr [__real@3f800000]
L1059EED5:
    movss xmm1, dword ptr [eax + esi*8 + 4]
L1059EEDB:
    mov edx, dword ptr [ebp - 028h]
L1059EEDE:
    subss xmm0, xmm4
L1059EEE2:
    movaps xmm2, xmm0
L1059EEE5:
    mulss xmm2, dword ptr [eax + esi*8 - 8]
L1059EEEB:
    mulss xmm3, xmm0
L1059EEEF:
    movss xmm0, dword ptr [eax + esi*8]
L1059EEF4:
    lea eax, [edx + edi*8]
L1059EEF7:
    mulss xmm0, xmm4
L1059EEFB:
    mulss xmm1, xmm4
L1059EEFF:
    addss xmm0, xmm2
L1059EF03:
    addss xmm1, xmm3
L1059EF07:
    add esp, 010h
L1059EF0A:
    movss dword ptr [eax], xmm0
L1059EF0E:
    movss dword ptr [eax + 4], xmm1
L1059EF13:
    jmp short L1059EF57
L1059EF15:
    test esi, esi
L1059EF17:
    jne short L1059EF35
L1059EF19:
    cmp eax, ecx
L1059EF1B:
    jne short L1059EF35
L1059EF1D:
    mov eax, dword ptr [ebp - 028h]
L1059EF20:
    mov ecx, dword ptr [ebp - 0b4h]
L1059EF26:
    fld dword ptr [ecx]
L1059EF28:
    lea eax, [eax + edi*8]
L1059EF2B:
    fstp dword ptr [eax]
L1059EF2D:
    fld dword ptr [ecx + 4]
L1059EF30:
    fstp dword ptr [eax + 4]
L1059EF33:
    jmp short L1059EF5A
L1059EF35:
    mov ecx, dword ptr [ebp - 028h]
L1059EF38:
    lea edx, [ecx + edi*8]
L1059EF3B:
    mov ecx, dword ptr [ebp - 098h]
L1059EF41:
    push edi
L1059EF42:
    mov dword ptr [ebp - 04ch], edx
L1059EF45:
    call GetKeyVec2
L1059EF4A:
    fld dword ptr [eax]
L1059EF4C:
    mov ecx, dword ptr [ebp - 04ch]
L1059EF4F:
    fstp dword ptr [ecx]
L1059EF51:
    fld dword ptr [eax + 4]
L1059EF54:
    fstp dword ptr [ecx + 4]
L1059EF57:
    mov edx, dword ptr [ebp - 070h]
L1059EF5A:
    inc edi
L1059EF5B:
    cmp edi, dword ptr [ebp - 05ch]
L1059EF5E:
    jl near ptr L1059EE80
L1059EF64:
    mov ecx, dword ptr [ebp - 094h]
L1059EF6A:
    lea eax, [ebp - 028h]
L1059EF6D:
    push eax
L1059EF6E:
    add ecx, 098h
L1059EF74:
    call SwapVec2
L1059EF79:
    lea ecx, [ebp - 028h]
L1059EF7C:
    call DestroyVec2
L1059EF81:
    jmp short L1059EF99
L1059EF83:
    lea ecx, [ebp - 0b4h]
L1059EF89:
    push ecx
L1059EF8A:
    mov ecx, dword ptr [ebp - 094h]
L1059EF90:
    lea edx, [ebp - 07ch]
L1059EF93:
    push edx
L1059EF94:
    call SetAllVec2
L1059EF99:
    lea ecx, [ebp - 0b4h]
L1059EF9F:
    call DestroyVec2
L1059EFA4:
    lea ecx, [ebp - 07ch]
L1059EFA7:
    call DestroyTime
L1059EFAC:
    mov ecx, dword ptr [ebp - 4]
L1059EFAF:
    pop edi
L1059EFB0:
    pop esi
L1059EFB1:
    xor ecx, ebp
L1059EFB3:
    pop ebx
L1059EFB4:
    call CheckCookie
L1059EFB9:
    mov esp, ebp
L1059EFBB:
    pop ebp
L1059EFBC:
    ret 01ch
_MovieObjectsVector2DSmoothDelete ENDP
END

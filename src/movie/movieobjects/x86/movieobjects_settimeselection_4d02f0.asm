; Channel recording manager SetTimeSelection variant.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN Allocate:NEAR
EXTERN InsertTimes:NEAR
EXTERN UndoConstructor:NEAR
EXTERN ScaleTime:NEAR
EXTERN CheckCookie:NEAR
EXTERN DestroyTimeVector:NEAR
EXTERN FloatOne:BYTE
EXTERN UndoDescription:BYTE
EXTERN DataModel:BYTE
EXTERN SecurityCookie:BYTE
.code
PUBLIC _MovieObjectsSetTimeSelection
_MovieObjectsSetTimeSelection PROC
    push ebp
    mov ebp, esp
    sub esp, 0D4h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push ebx
    push esi
    mov ebx, ecx
    mov ecx, dword ptr [ebx + 8]
    push edi
    mov edi, dword ptr [ebp + 8]
    xor esi, esi
    mov dword ptr [ebp - 030h], ebx
    mov dword ptr [ebp - 034h], edi
    cmp ecx, esi
    je NEAR PTR L_04ca
    cmp dword ptr [ebx + 4], esi
    jne NEAR PTR L_04ca
    mov al, byte ptr [ebx]
    shr al, 3
    cmp byte ptr [ebp + 010h], 0
    je SHORT L_0044
    not al
L_0044:
    mov ecx, dword ptr [ecx + 010h]
    push ecx
    and al, 1
    mov dword ptr [ebp - 02Ch], ecx
    push esi
    lea ecx, [ebp - 0B0h]
    mov byte ptr [ebp - 040h], al
    mov dword ptr [ebp - 0B0h], esi
    mov dword ptr [ebp - 0ACh], esi
    mov dword ptr [ebp - 0A8h], esi
    mov dword ptr [ebp - 0A0h], esi
    mov dword ptr [ebp - 0C4h], esi
    mov dword ptr [ebp - 0C0h], esi
    mov dword ptr [ebp - 0BCh], esi
    mov dword ptr [ebp - 0B4h], esi
    mov dword ptr [ebp - 0A4h], esi
    call InsertTimes
    mov eax, dword ptr [ebp - 02Ch]
    push eax
    push esi
    lea ecx, [ebp - 0C4h]
    mov dword ptr [ebp - 0B8h], esi
    call InsertTimes
    mov ecx, dword ptr [ebp - 02Ch]
    push ecx
    push esi
    lea ecx, [ebp - 09Ch]
    mov dword ptr [ebp - 09Ch], esi
    mov dword ptr [ebp - 098h], esi
    mov dword ptr [ebp - 094h], esi
    mov dword ptr [ebp - 08Ch], esi
    mov dword ptr [ebp - 088h], esi
    mov dword ptr [ebp - 084h], esi
    mov dword ptr [ebp - 080h], esi
    mov dword ptr [ebp - 078h], esi
    mov dword ptr [ebp - 090h], esi
    call InsertTimes
    mov edx, dword ptr [ebp - 02Ch]
    push edx
    push esi
    lea ecx, [ebp - 088h]
    mov dword ptr [ebp - 07Ch], esi
    call InsertTimes
    cmp dword ptr [ebp - 02Ch], esi
    jle NEAR PTR L_03f7
    mov eax, dword ptr [ebp - 0B0h]
    mov edx, dword ptr [ebp - 0C4h]
    mov edi, dword ptr [ebp - 088h]
    mov ecx, dword ptr [ebp - 09Ch]
    movss xmm2, dword ptr [FloatOne]
    sub edx, eax
    sub edi, eax
    mov dword ptr [ebp - 03Ch], esi
    mov esi, dword ptr [ebp - 02Ch]
    sub ecx, eax
    mov dword ptr [ebp - 044h], eax
    mov dword ptr [ebp - 05Ch], edx
    mov dword ptr [ebp - 070h], edi
    mov dword ptr [ebp - 058h], ecx
    mov dword ptr [ebp - 054h], esi
    nop 
L_0140:
    mov esi, dword ptr [ebx + 8]
    mov esi, dword ptr [esi + 4]
    add esi, dword ptr [ebp - 03Ch]
    cmp byte ptr [ebp + 010h], 0
    movq xmm3, qword ptr [esi + 030h]
    movq xmm1, qword ptr [esi + 020h]
    movq xmm0, qword ptr [esi + 028h]
    movq qword ptr [ebp - 024h], xmm3
    movq xmm3, qword ptr [esi + 038h]
    movq qword ptr [ebp - 014h], xmm1
    movq qword ptr [ebp - 0Ch], xmm0
    movq qword ptr [ebp - 01Ch], xmm3
    je SHORT L_0197
    mov ecx, dword ptr [esi + 034h]
    mov ebx, dword ptr [esi + 024h]
    mov dword ptr [ebp - 028h], ecx
    sub ebx, dword ptr [ebp - 028h]
    mov ecx, dword ptr [esi + 028h]
    add ebx, ecx
    sub ecx, dword ptr [esi + 038h]
    mov dword ptr [ebp - 01Ch], ebx
    add ecx, dword ptr [esi + 024h]
    mov dword ptr [ebp - 020h], ecx
    mov ecx, dword ptr [ebp - 058h]
L_0197:
    cmp byte ptr [ebp + 0Ch], 0
    mov ebx, dword ptr [ebp - 030h]
    je NEAR PTR L_0383
    mov edi, dword ptr [ebp - 010h]
    mov ebx, dword ptr [ebp - 0Ch]
    mov edx, dword ptr [ebp - 030h]
    mov ecx, dword ptr [edx + 010h]
    mov eax, edi
    sub eax, dword ptr [ebp - 014h]
    mov dword ptr [ebp - 06Ch], ecx
    mov dword ptr [ebp - 02Ch], eax
    mov eax, ebx
    sub eax, edi
    mov dword ptr [ebp - 074h], eax
    mov eax, dword ptr [ebp - 8]
    sub eax, ebx
    mov dword ptr [ebp - 038h], eax
    mov eax, dword ptr [edx + 0Ch]
    mov edx, dword ptr [edx + 014h]
    mov dword ptr [ebp - 028h], eax
    mov eax, ecx
    sub eax, dword ptr [ebp - 028h]
    mov dword ptr [ebp - 028h], edx
    sub edx, ecx
    mov ecx, dword ptr [ebp - 030h]
    mov ecx, dword ptr [ecx + 018h]
    sub ecx, dword ptr [ebp - 028h]
    mov dword ptr [ebp - 064h], edx
    test eax, eax
    jle SHORT L_0211
    mov edx, dword ptr [ebp - 02Ch]
    test edx, edx
    jle SHORT L_0211
    xorps xmm0, xmm0
    cvtsi2sd xmm0, edx
    xorps xmm1, xmm1
    cvtsi2sd xmm1, eax
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    movss dword ptr [ebp - 050h], xmm0
    jmp SHORT L_0216
L_0211:
    movss dword ptr [ebp - 050h], xmm2
L_0216:
    mov edx, dword ptr [ebp - 064h]
    test edx, edx
    jle SHORT L_023c
    mov eax, dword ptr [ebp - 074h]
    test eax, eax
    jle SHORT L_023c
    xorps xmm0, xmm0
    cvtsi2sd xmm0, eax
    xorps xmm1, xmm1
    cvtsi2sd xmm1, edx
    divsd xmm0, xmm1
    cvtpd2ps xmm0, xmm0
    jmp SHORT L_023f
L_023c:
    movaps xmm0, xmm2
L_023f:
    movss dword ptr [ebp - 04Ch], xmm0
    test ecx, ecx
    jle SHORT L_026c
    mov eax, dword ptr [ebp - 038h]
    test eax, eax
    jle SHORT L_026c
    xorps xmm1, xmm1
    cvtsi2sd xmm1, eax
    xorps xmm2, xmm2
    cvtsi2sd xmm2, ecx
    divsd xmm1, xmm2
    cvtpd2ps xmm1, xmm1
    movss dword ptr [ebp - 048h], xmm1
    jmp SHORT L_0271
L_026c:
    movss dword ptr [ebp - 048h], xmm2
L_0271:
    mov ecx, dword ptr [ebp - 034h]
    mov eax, dword ptr [ecx + 4]
    sub eax, dword ptr [ebp - 06Ch]
    mov edx, dword ptr [ecx + 8]
    push ecx
    mov dword ptr [ebp - 02Ch], eax
    lea eax, [ebp - 0CCh]
    movss dword ptr [esp], xmm0
    push eax
    lea ecx, [ebp - 02Ch]
    mov dword ptr [ebp - 038h], edx
    call ScaleTime
    mov eax, dword ptr [ebp - 038h]
    movss xmm0, dword ptr [ebp - 04Ch]
    sub eax, dword ptr [ebp - 028h]
    add edi, dword ptr [ebp - 02Ch]
    push ecx
    lea ecx, [ebp - 0D0h]
    movss dword ptr [esp], xmm0
    push ecx
    lea ecx, [ebp - 028h]
    mov dword ptr [ebp - 010h], edi
    mov dword ptr [ebp - 028h], eax
    call ScaleTime
    mov eax, dword ptr [ebp - 034h]
    mov ecx, dword ptr [eax]
    add ebx, dword ptr [ebp - 028h]
    mov eax, dword ptr [eax + 4]
    movss xmm0, dword ptr [ebp - 050h]
    push ecx
    sub eax, ecx
    lea edx, [ebp - 0C8h]
    movss dword ptr [esp], xmm0
    push edx
    lea ecx, [ebp - 028h]
    mov dword ptr [ebp - 0Ch], ebx
    mov dword ptr [ebp - 028h], eax
    call ScaleTime
    movss xmm0, dword ptr [ebp - 048h]
    mov eax, edi
    sub eax, dword ptr [ebp - 028h]
    mov dword ptr [ebp - 014h], eax
    mov eax, dword ptr [ebp - 034h]
    mov ecx, dword ptr [eax + 8]
    mov eax, dword ptr [eax + 0Ch]
    sub eax, ecx
    push ecx
    mov dword ptr [ebp - 028h], eax
    lea eax, [ebp - 0D4h]
    movss dword ptr [esp], xmm0
    push eax
    lea ecx, [ebp - 028h]
    call ScaleTime
    mov ecx, dword ptr [ebp - 028h]
    add ecx, ebx
    lea eax, [edi - 1]
    mov dword ptr [ebp - 8], ecx
    cmp dword ptr [ebp - 014h], eax
    jge SHORT L_0333
    lea eax, [ebp - 014h]
    jmp SHORT L_0339
L_0333:
    mov dword ptr [ebp - 060h], eax
    lea eax, [ebp - 060h]
L_0339:
    mov edx, dword ptr [eax]
    mov dword ptr [ebp - 014h], edx
    lea eax, [ebp - 0Ch]
    cmp ebx, edi
    jg SHORT L_0348
    lea eax, [ebp - 010h]
L_0348:
    mov eax, dword ptr [eax]
    mov dword ptr [ebp - 0Ch], eax
    inc eax
    cmp ecx, eax
    jle SHORT L_0357
    lea eax, [ebp - 8]
    jmp SHORT L_035d
L_0357:
    mov dword ptr [ebp - 068h], eax
    lea eax, [ebp - 068h]
L_035d:
    mov eax, dword ptr [eax]
    movq xmm1, qword ptr [ebp - 014h]
    movss xmm2, dword ptr [FloatOne]
    mov edx, dword ptr [ebp - 05Ch]
    mov ebx, dword ptr [ebp - 030h]
    mov ecx, dword ptr [ebp - 058h]
    mov edi, dword ptr [ebp - 070h]
    mov dword ptr [ebp - 8], eax
    movq xmm0, qword ptr [ebp - 0Ch]
    mov eax, dword ptr [ebp - 044h]
L_0383:
    movq xmm3, qword ptr [esi + 020h]
    add dword ptr [ebp - 03Ch], 074h
    movq qword ptr [edx + eax*1], xmm3
    movq xmm3, qword ptr [esi + 028h]
    movq qword ptr [edx + eax*1 + 8], xmm3
    movq qword ptr [eax], xmm1
    movq qword ptr [eax + 8], xmm0
    movq qword ptr [esi + 020h], xmm1
    movq xmm1, qword ptr [ebp - 024h]
    movq qword ptr [esi + 028h], xmm0
    movq xmm0, qword ptr [esi + 030h]
    movq qword ptr [edi + eax*1], xmm0
    movq xmm0, qword ptr [esi + 038h]
    movq qword ptr [edi + eax*1 + 8], xmm0
    movq xmm0, qword ptr [ebp - 01Ch]
    movq qword ptr [ecx + eax*1], xmm1
    movq qword ptr [ecx + eax*1 + 8], xmm0
    add eax, 010h
    dec dword ptr [ebp - 054h]
    movq qword ptr [esi + 030h], xmm1
    movq qword ptr [esi + 038h], xmm0
    mov dword ptr [ebp - 044h], eax
    jne NEAR PTR L_0140
    mov edi, dword ptr [ebp - 034h]
    xor esi, esi
L_03f7:
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov eax, dword ptr [edx + 0F4h]
    call eax
    test al, al
    je SHORT L_045f
    push 0A0h
    call Allocate
    add esp, 4
    cmp eax, esi
    je SHORT L_044c
    lea ecx, [ebp - 09Ch]
    push ecx
    lea edx, [ebp - 088h]
    push edx
    lea ecx, [ebp - 0B0h]
    push ecx
    mov ecx, dword ptr [ebp - 040h]
    lea edx, [ebp - 0C4h]
    push edx
    push ecx
    push edi
    push ebx
    push OFFSET UndoDescription
    mov ecx, eax
    call UndoConstructor
    jmp SHORT L_044e
L_044c:
    xor eax, eax
L_044e:
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 013Ch]
    call eax
L_045f:
    movq xmm0, qword ptr [edi]
    movq qword ptr [ebx + 0Ch], xmm0
    movq xmm0, qword ptr [edi + 8]
    movq qword ptr [ebx + 014h], xmm0
    mov ecx, dword ptr [edi + 010h]
    mov dword ptr [ebx + 01Ch], ecx
    mov edx, dword ptr [edi + 014h]
    mov dword ptr [ebx + 020h], edx
    movzx eax, byte ptr [edi + 044h]
    mov byte ptr [ebx + 050h], al
    mov al, byte ptr [ebp - 040h]
    mov cl, byte ptr [edi + 045h]
    add al, al
    add al, al
    add al, al
    xor al, byte ptr [ebx]
    mov byte ptr [ebx + 051h], cl
    and al, 8
    xor al, byte ptr [ebx]
    lea ecx, [ebp - 088h]
    or al, 6
    mov byte ptr [ebx], al
    call DestroyTimeVector
    lea ecx, [ebp - 09Ch]
    call DestroyTimeVector
    lea ecx, [ebp - 0C4h]
    call DestroyTimeVector
    lea ecx, [ebp - 0B0h]
    call DestroyTimeVector
L_04ca:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckCookie
    mov esp, ebp
    pop ebp
    ret 0Ch
_MovieObjectsSetTimeSelection ENDP
END

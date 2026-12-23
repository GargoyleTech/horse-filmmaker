; CDmeTypedLogLayer<Vector4D>::BlendTowardsSpline.
.686p
.xmm
.model flat
option casemap:none

EXTERN FractionBetweenTimes:NEAR
EXTERN CheckSecurityCookie:NEAR
EXTERN ReadLayerValue:NEAR
EXTERN SetLayerValue:NEAR
EXTERN SecurityCookie:DWORD

.code
PUBLIC BlendSplineVector4D
BlendSplineVector4D PROC
    push ebp
    mov ebp, esp
    sub esp, 044h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [ebp + 010h]
    push ebx
    mov ebx, dword ptr [ebp + 014h]
    mov dword ptr [ebp - 020h], eax
    mov eax, dword ptr [eax + 0ch]
    push esi
    mov esi, ecx
    mov dword ptr [ebp - 02ch], ebx
    mov dword ptr [ebp - 024h], eax
    test eax, eax
    je near ptr loc_19c
    mov eax, dword ptr [ebp + 8]
    mov ecx, eax
    mov dword ptr [ebp - 01ch], ecx
    cmp eax, dword ptr [ebp + 0ch]
    jge near ptr loc_19c
    shl eax, 4
    mov dword ptr [ebp - 018h], eax
    push edi
loc_046:
    mov eax, dword ptr [esi + 068h]
    mov edi, dword ptr [eax + ecx*4]
    mov dword ptr [ebp - 034h], edi
    cmp edi, dword ptr [ebx]
    jle near ptr loc_187
    cmp edi, dword ptr [ebx + 0ch]
    jge near ptr loc_187
    cmp edi, dword ptr [ebx + 4]
    jge short loc_070
    mov ecx, dword ptr [ebx + 4]
    mov edx, dword ptr [ebx]
    push 0
    push ecx
    push edx
    jmp short loc_07f
loc_070:
    cmp edi, dword ptr [ebx + 8]
    jle short loc_08a
    mov eax, dword ptr [ebx + 8]
    mov ecx, dword ptr [ebx + 0ch]
    push 0
    push eax
    push ecx
loc_07f:
    push edi
    call FractionBetweenTimes
    fstp st(0)
    add esp, 010h
loc_08a:
    mov edx, dword ptr [ebp - 020h]
    mov ecx, dword ptr [edx + 0ch]
    xor eax, eax
    test ecx, ecx
    jle short loc_0a4
    mov edx, dword ptr [edx]
loc_098:
    cmp dword ptr [edx], edi
    jge short loc_0dc
    inc eax
    add edx, 4
    cmp eax, ecx
    jl short loc_098
loc_0a4:
    lea eax, [ecx - 1]
loc_0a7:
    test eax, eax
    js near ptr loc_187
    mov edx, dword ptr [ebp - 024h]
    add edx, -2
    cmp eax, edx
    jg near ptr loc_187
    mov ecx, dword ptr [ebp - 020h]
    mov ecx, dword ptr [ecx]
    mov edi, dword ptr [ecx + eax*4]
    mov ebx, dword ptr [ecx + eax*4 + 4]
    cmp eax, 1
    jge short loc_0df
    lea edx, [edi + 07fffffffh]
    mov dword ptr [ebp - 028h], edx
    lea edx, [ebp - 028h]
    jmp short loc_0e3
loc_0dc:
    dec eax
    jmp short loc_0a7
loc_0df:
    lea edx, [ecx + eax*4 - 4]
loc_0e3:
    mov edx, dword ptr [edx]
    mov dword ptr [ebp - 014h], edx
    mov edx, dword ptr [ebp - 024h]
    add edx, -3
    cmp eax, edx
    jle short loc_100
    lea eax, [ebx - 07fffffffh]
    mov dword ptr [ebp - 030h], eax
    lea eax, [ebp - 030h]
    jmp short loc_104
loc_100:
    lea eax, [ecx + eax*4 + 8]
loc_104:
    mov ecx, dword ptr [eax]
    mov edx, dword ptr [ebp - 014h]
    mov dword ptr [ebp - 8], ecx
    push edx
    mov ecx, esi
    call ReadLayerValue
    push edi
    mov ecx, esi
    call ReadLayerValue
    push ebx
    mov ecx, esi
    call ReadLayerValue
    mov eax, dword ptr [ebp - 8]
    push eax
    mov ecx, esi
    call ReadLayerValue
    mov ecx, dword ptr [ebp - 034h]
    push 0
    push ebx
    push edi
    push ecx
    call FractionBetweenTimes
    fstp st(0)
    mov eax, dword ptr [esi + 098h]
    add eax, dword ptr [ebp - 018h]
    lea ecx, [esi + 098h]
    movss xmm0, dword ptr [eax]
    movss dword ptr [ebp - 044h], xmm0
    movss xmm0, dword ptr [eax + 4]
    movss dword ptr [ebp - 040h], xmm0
    movss xmm0, dword ptr [eax + 8]
    add esp, 010h
    movss dword ptr [ebp - 03ch], xmm0
    movss xmm0, dword ptr [eax + 0ch]
    mov eax, dword ptr [ebp - 01ch]
    lea edx, [ebp - 044h]
    push edx
    push eax
    movss dword ptr [ebp - 038h], xmm0
    call SetLayerValue
    mov ebx, dword ptr [ebp - 02ch]
loc_187:
    mov ecx, dword ptr [ebp - 01ch]
    add dword ptr [ebp - 018h], 010h
    inc ecx
    mov dword ptr [ebp - 01ch], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jl near ptr loc_046
    pop edi
loc_19c:
    mov ecx, dword ptr [ebp - 4]
    pop esi
    xor ecx, ebp
    pop ebx
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 018h
BlendSplineVector4D ENDP
END

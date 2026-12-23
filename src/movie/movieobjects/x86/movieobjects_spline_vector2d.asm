; CDmeTypedLogLayer<Vector2D>::BlendTowardsSpline.
.686p
.xmm
.model flat
option casemap:none

EXTERN FractionBetweenTimes:NEAR
EXTERN CheckSecurityCookie:NEAR
EXTERN ReadLayerValue:NEAR
EXTERN SetLayerValue:NEAR
EXTERN SecurityCookie:DWORD
EXTERN FirstUnsupportedInterpolation:DWORD
EXTERN Vector2TypeName:DWORD
EXTERN InterpolationWarning:DWORD
EXTERN __imp__Warning:DWORD
EXTERN FloatOne:DWORD

.code
PUBLIC BlendSplineVector2D
BlendSplineVector2D PROC
    push ebp
    mov ebp, esp
    sub esp, 050h
    mov eax, dword ptr [SecurityCookie]
    xor eax, ebp
    mov dword ptr [ebp - 4], eax
    push ebx
    mov ebx, dword ptr [ebp + 010h]
    mov eax, dword ptr [ebx + 0ch]
    push edi
    mov edi, dword ptr [ebp + 014h]
    mov dword ptr [ebp - 028h], ecx
    mov dword ptr [ebp - 048h], ebx
    mov dword ptr [ebp - 03ch], edi
    mov dword ptr [ebp - 034h], eax
    test eax, eax
    je near ptr loc_1f0
    mov eax, dword ptr [ebp + 8]
    mov ecx, eax
    mov dword ptr [ebp - 02ch], eax
    cmp eax, dword ptr [ebp + 0ch]
    jge near ptr loc_1f0
    push esi
loc_041:
    mov eax, dword ptr [ebp - 028h]
    mov edx, dword ptr [eax + 068h]
    mov esi, dword ptr [edx + ecx*4]
    mov dword ptr [ebp - 040h], esi
    cmp esi, dword ptr [edi]
    jle near ptr loc_1df
    cmp esi, dword ptr [edi + 0ch]
    jge near ptr loc_1df
    movss xmm0, dword ptr [ebp + 018h]
    movss dword ptr [ebp - 030h], xmm0
    cmp esi, dword ptr [edi + 4]
    jge short loc_078
    mov eax, dword ptr [edi + 4]
    mov ecx, dword ptr [edi]
    push 0
    push eax
    push ecx
    jmp short loc_087
loc_078:
    cmp esi, dword ptr [edi + 8]
    jle short loc_096
    mov edx, dword ptr [edi + 8]
    mov eax, dword ptr [edi + 0ch]
    push 0
    push edx
    push eax
loc_087:
    push esi
    call FractionBetweenTimes
    fmul dword ptr [ebp + 018h]
    add esp, 010h
    fstp dword ptr [ebp - 030h]
loc_096:
    mov ecx, dword ptr [ebx + 0ch]
    xor eax, eax
    test ecx, ecx
    jle short loc_0ad
    mov edx, dword ptr [ebx]
loc_0a1:
    cmp dword ptr [edx], esi
    jge short loc_0e2
    inc eax
    add edx, 4
    cmp eax, ecx
    jl short loc_0a1
loc_0ad:
    lea eax, [ecx - 1]
loc_0b0:
    test eax, eax
    js near ptr loc_1df
    mov ecx, dword ptr [ebp - 034h]
    add ecx, -2
    cmp eax, ecx
    jg near ptr loc_1df
    mov ecx, dword ptr [ebx]
    mov esi, dword ptr [ecx + eax*4]
    mov edi, dword ptr [ecx + eax*4 + 4]
    cmp eax, 1
    jge short loc_0e5
    lea edx, [esi + 07fffffffh]
    mov dword ptr [ebp - 044h], edx
    lea edx, [ebp - 044h]
    jmp short loc_0e9
loc_0e2:
    dec eax
    jmp short loc_0b0
loc_0e5:
    lea edx, [ecx + eax*4 - 4]
loc_0e9:
    mov ebx, dword ptr [ebp - 034h]
    mov edx, dword ptr [edx]
    add ebx, -3
    cmp eax, ebx
    jle short loc_103
    lea eax, [edi - 07fffffffh]
    mov dword ptr [ebp - 038h], eax
    lea eax, [ebp - 038h]
    jmp short loc_107
loc_103:
    lea eax, [ecx + eax*4 + 8]
loc_107:
    mov ecx, dword ptr [ebp - 028h]
    mov ebx, dword ptr [eax]
    push edx
    call ReadLayerValue
    mov ecx, dword ptr [ebp - 028h]
    push esi
    call ReadLayerValue
    movss xmm0, dword ptr [eax]
    mov ecx, dword ptr [ebp - 028h]
    movss dword ptr [ebp - 01ch], xmm0
    movss xmm0, dword ptr [eax + 4]
    push edi
    movss dword ptr [ebp - 018h], xmm0
    call ReadLayerValue
    push ebx
    mov ebx, dword ptr [ebp - 028h]
    mov ecx, ebx
    call ReadLayerValue
    mov ecx, dword ptr [ebp - 040h]
    push 0
    push edi
    push esi
    push ecx
    call FractionBetweenTimes
    fstp st(0)
    add esp, 010h
    cmp byte ptr [FirstUnsupportedInterpolation], 0
    je short loc_177
    push OFFSET Vector2TypeName
    push OFFSET InterpolationWarning
    mov byte ptr [FirstUnsupportedInterpolation], 0
    call dword ptr [__imp__Warning]
    add esp, 8
loc_177:
    mov eax, dword ptr [ebp - 02ch]
    movss xmm4, dword ptr [ebp - 030h]
    mov edx, dword ptr [ebx + 098h]
    movss xmm0, dword ptr [FloatOne]
    movss xmm2, dword ptr [edx + eax*8 + 4]
    movss xmm3, dword ptr [ebp - 018h]
    lea ecx, [ebx + 098h]
    subss xmm0, xmm4
    lea edx, [edx + eax*8]
    movaps xmm1, xmm0
    mulss xmm1, dword ptr [edx]
    mulss xmm2, xmm0
    movss xmm0, dword ptr [ebp - 01ch]
    lea edx, [ebp - 050h]
    push edx
    mulss xmm0, xmm4
    mulss xmm3, xmm4
    addss xmm0, xmm1
    addss xmm3, xmm2
    push eax
    movss dword ptr [ebp - 050h], xmm0
    movss dword ptr [ebp - 04ch], xmm3
    call SetLayerValue
    mov ebx, dword ptr [ebp - 048h]
    mov edi, dword ptr [ebp - 03ch]
loc_1df:
    mov ecx, dword ptr [ebp - 02ch]
    inc ecx
    mov dword ptr [ebp - 02ch], ecx
    cmp ecx, dword ptr [ebp + 0ch]
    jl near ptr loc_041
    pop esi
loc_1f0:
    mov ecx, dword ptr [ebp - 4]
    pop edi
    xor ecx, ebp
    pop ebx
    call CheckSecurityCookie
    mov esp, ebp
    pop ebp
    ret 018h
BlendSplineVector2D ENDP
END

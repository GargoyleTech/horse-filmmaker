; Recovered matrix animation helper or smooth-delete routine
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
GrowVec2 TEXTEQU <?Grow@?$CUtlMemory@VVector2D@@H@@QAEXH@Z>
EXTERN GrowVec2:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
.code
PUBLIC _MovieObjectsInsertVector2DMany
_MovieObjectsInsertVector2DMany PROC
L1050FF90:
    push ebp
L1050FF91:
    mov ebp, esp
L1050FF93:
    push ebx
L1050FF94:
    mov ebx, dword ptr [ebp + 0ch]
L1050FF97:
    push esi
L1050FF98:
    mov esi, ecx
L1050FF9A:
    test ebx, ebx
L1050FF9C:
    jne short L1050FFA7
L1050FF9E:
    mov eax, dword ptr [ebp + 8]
L1050FFA1:
    pop esi
L1050FFA2:
    pop ebx
L1050FFA3:
    pop ebp
L1050FFA4:
    ret 0ch
L1050FFA7:
    mov eax, dword ptr [esi + 0ch]
L1050FFAA:
    mov ecx, dword ptr [esi + 4]
L1050FFAD:
    lea edx, [ebx + eax]
L1050FFB0:
    cmp edx, ecx
L1050FFB2:
    jle short L1050FFC0
L1050FFB4:
    sub eax, ecx
L1050FFB6:
    add eax, ebx
L1050FFB8:
    push eax
L1050FFB9:
    mov ecx, esi
L1050FFBB:
    call GrowVec2
L1050FFC0:
    add dword ptr [esi + 0ch], ebx
L1050FFC3:
    mov eax, dword ptr [esi + 0ch]
L1050FFC6:
    mov ecx, dword ptr [esi]
L1050FFC8:
    push edi
L1050FFC9:
    mov edi, dword ptr [ebp + 8]
L1050FFCC:
    sub eax, edi
L1050FFCE:
    sub eax, ebx
L1050FFD0:
    mov dword ptr [esi + 010h], ecx
L1050FFD3:
    test eax, eax
L1050FFD5:
    jle short L1050FFF5
L1050FFD7:
    test ebx, ebx
L1050FFD9:
    jle short L1050FFF5
L1050FFDB:
    add eax, eax
L1050FFDD:
    add eax, eax
L1050FFDF:
    add eax, eax
L1050FFE1:
    push eax
L1050FFE2:
    lea edx, [ecx + edi*8]
L1050FFE5:
    lea eax, [ebx + edi]
L1050FFE8:
    push edx
L1050FFE9:
    lea ecx, [ecx + eax*8]
L1050FFEC:
    push ecx
L1050FFED:
    call MoveBytes
L1050FFF2:
    add esp, 0ch
L1050FFF5:
    mov ecx, dword ptr [ebp + 010h]
L1050FFF8:
    test ecx, ecx
L1050FFFA:
    je near ptr L105100B0
L10510000:
    xor edx, edx
L10510002:
    cmp ebx, 4
L10510005:
    jl short L10510080
L10510007:
    lea edx, [ebx - 4]
L1051000A:
    shr edx, 2
L1051000D:
    add ecx, 014h
L10510010:
    inc edx
L10510011:
    lea eax, [edi*8]
L10510018:
    lea edi, [edx*4]
L1051001F:
    mov dword ptr [ebp + 0ch], edi
L10510022:
    mov edi, dword ptr [esi]
L10510024:
    add edi, eax
L10510026:
    je short L10510033
L10510028:
    fld dword ptr [ecx - 014h]
L1051002B:
    fstp dword ptr [edi]
L1051002D:
    fld dword ptr [ecx - 010h]
L10510030:
    fstp dword ptr [edi + 4]
L10510033:
    mov edi, dword ptr [esi]
L10510035:
    lea edi, [edi + eax + 8]
L10510039:
    test edi, edi
L1051003B:
    je short L10510048
L1051003D:
    fld dword ptr [ecx - 0ch]
L10510040:
    fstp dword ptr [edi]
L10510042:
    fld dword ptr [ecx - 8]
L10510045:
    fstp dword ptr [edi + 4]
L10510048:
    mov edi, dword ptr [esi]
L1051004A:
    lea edi, [edi + eax + 010h]
L1051004E:
    test edi, edi
L10510050:
    je short L1051005C
L10510052:
    fld dword ptr [ecx - 4]
L10510055:
    fstp dword ptr [edi]
L10510057:
    fld dword ptr [ecx]
L10510059:
    fstp dword ptr [edi + 4]
L1051005C:
    mov edi, dword ptr [esi]
L1051005E:
    lea edi, [edi + eax + 018h]
L10510062:
    test edi, edi
L10510064:
    je short L10510071
L10510066:
    fld dword ptr [ecx + 4]
L10510069:
    fstp dword ptr [edi]
L1051006B:
    fld dword ptr [ecx + 8]
L1051006E:
    fstp dword ptr [edi + 4]
L10510071:
    add eax, 020h
L10510074:
    add ecx, 020h
L10510077:
    dec edx
L10510078:
    jne short L10510022
L1051007A:
    mov edx, dword ptr [ebp + 0ch]
L1051007D:
    mov edi, dword ptr [ebp + 8]
L10510080:
    cmp edx, ebx
L10510082:
    jge short L105100B0
L10510084:
    lea ecx, [edi + edx]
L10510087:
    add ecx, ecx
L10510089:
    add ecx, ecx
L1051008B:
    add ecx, ecx
L1051008D:
    ALIGN 16
L10510090:
    mov eax, dword ptr [esi]
L10510092:
    add eax, ecx
L10510094:
    je short L105100A8
L10510096:
    mov edi, dword ptr [ebp + 010h]
L10510099:
    fld dword ptr [edi + edx*8]
L1051009C:
    fstp dword ptr [eax]
L1051009E:
    fld dword ptr [edi + edx*8 + 4]
L105100A2:
    mov edi, dword ptr [ebp + 8]
L105100A5:
    fstp dword ptr [eax + 4]
L105100A8:
    inc edx
L105100A9:
    add ecx, 8
L105100AC:
    cmp edx, ebx
L105100AE:
    jl short L10510090
L105100B0:
    mov eax, edi
L105100B2:
    pop edi
L105100B3:
    pop esi
L105100B4:
    pop ebx
L105100B5:
    pop ebp
L105100B6:
    ret 0ch
_MovieObjectsInsertVector2DMany ENDP
END

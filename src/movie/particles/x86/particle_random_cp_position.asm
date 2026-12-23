; C_OP_SetRandomControlPointPosition::Operate, RVA 0x64ff90.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN security_cookie:DWORD
EXTERN random_float_table:DWORD
EXTERN set_control_point:NEAR
EXTERN get_cp_transform_current:NEAR
EXTERN vector_origin_z:DWORD
EXTERN vector_origin:DWORD
EXTERN vector_transform:NEAR
EXTERN set_control_point_orientation:NEAR
EXTERN check_cookie:NEAR
.code
PUBLIC random_cp_position
random_cp_position PROC
L1064ff90:
    push ebp
L1064ff91:
    mov ebp, esp
L1064ff93:
    sub esp, 064h
L1064ff96:
    mov eax, dword ptr [security_cookie]
L1064ff9b:
    xor eax, ebp
L1064ff9d:
    mov dword ptr [ebp - 4], eax
L1064ffa0:
    push ebx
L1064ffa1:
    mov ebx, dword ptr [ebp + 010h]
L1064ffa4:
    push esi
L1064ffa5:
    push edi
L1064ffa6:
    mov edi, dword ptr [ebp + 8]
L1064ffa9:
    movss xmm0, dword ptr [edi + 034h]
L1064ffae:
    comiss xmm0, dword ptr [ebx]
L1064ffb1:
    mov esi, ecx
L1064ffb3:
    jb near ptr L10650084
L1064ffb9:
    mov edx, dword ptr [edi + 0368h]
L1064ffbf:
    mov eax, dword ptr [edi + 0364h]
L1064ffc5:
    movss xmm1, dword ptr [esi + 088h]
L1064ffcd:
    subss xmm1, dword ptr [esi + 07ch]
L1064ffd2:
    add eax, edx
L1064ffd4:
    add edx, eax
L1064ffd6:
    and edx, 0fffh
L1064ffdc:
    mulss xmm1, dword ptr [edx*4 + random_float_table]
L1064ffe5:
    addss xmm1, dword ptr [esi + 07ch]
L1064ffea:
    movss dword ptr [ebx + 4], xmm1
L1064ffef:
    mov edx, dword ptr [edi + 0368h]
L1064fff5:
    movss xmm0, dword ptr [esi + 080h]
L1064fffd:
    movss xmm1, dword ptr [esi + 08ch]
L10650005:
    lea ecx, [ebx + 4]
L10650008:
    lea edx, [edx + eax*1 + 1]
L1065000c:
    subss xmm1, xmm0
L10650010:
    and edx, 0fffh
L10650016:
    mulss xmm1, dword ptr [edx*4 + random_float_table]
L1065001f:
    addss xmm1, xmm0
L10650023:
    movss dword ptr [ecx + 4], xmm1
L10650028:
    mov edx, dword ptr [edi + 0368h]
L1065002e:
    movss xmm0, dword ptr [esi + 084h]
L10650036:
    movss xmm1, dword ptr [esi + 090h]
L1065003e:
    lea eax, [edx + eax*1 + 2]
L10650042:
    and eax, 0fffh
L10650047:
    subss xmm1, xmm0
L1065004b:
    mulss xmm1, dword ptr [eax*4 + random_float_table]
L10650054:
    addss xmm1, xmm0
L10650058:
    movss dword ptr [ecx + 8], xmm1
L1065005d:
    add dword ptr [edi + 0364h], 3
L10650064:
    cmp byte ptr [esi + 06ch], 0
L10650068:
    je short L10650076
L1065006a:
    push ecx
L1065006b:
    mov ecx, dword ptr [esi + 070h]
L1065006e:
    push ecx
L1065006f:
    mov ecx, edi
L10650071:
    call set_control_point
L10650076:
    movss xmm0, dword ptr [esi + 078h]
L1065007b:
    addss xmm0, dword ptr [edi + 034h]
L10650080:
    movss dword ptr [ebx], xmm0
L10650084:
    cmp byte ptr [esi + 06ch], 0
L10650088:
    jne near ptr L10650195
L1065008e:
    mov eax, dword ptr [esi + 074h]
L10650091:
    lea edx, [ebp - 034h]
L10650094:
    push edx
L10650095:
    push eax
L10650096:
    mov ecx, edi
L10650098:
    call get_cp_transform_current
L1065009d:
    mov ecx, dword ptr [vector_origin_z]
L106500a3:
    movq xmm0, qword ptr [vector_origin]
L106500ab:
    lea edx, [ebp - 058h]
L106500ae:
    push edx
L106500af:
    lea eax, [ebp - 034h]
L106500b2:
    push eax
L106500b3:
    add ebx, 4
L106500b6:
    push ebx
L106500b7:
    movq qword ptr [ebp - 058h], xmm0
L106500bc:
    mov dword ptr [ebp - 050h], ecx
L106500bf:
    call vector_transform
L106500c4:
    mov edx, dword ptr [esi + 070h]
L106500c7:
    add esp, 0ch
L106500ca:
    lea ecx, [ebp - 058h]
L106500cd:
    push ecx
L106500ce:
    push edx
L106500cf:
    mov ecx, edi
L106500d1:
    call set_control_point
L106500d6:
    cmp byte ptr [esi + 06dh], 0
L106500da:
    je near ptr L10650195
L106500e0:
    mov ecx, dword ptr [edi + 07ch]
L106500e3:
    mov eax, dword ptr [esi + 074h]
L106500e6:
    dec ecx
L106500e7:
    mov edx, eax
L106500e9:
    cmp eax, ecx
L106500eb:
    jl short L106500ef
L106500ed:
    mov edx, ecx
L106500ef:
    mov ebx, dword ptr [edi + 080h]
L106500f5:
    lea edx, [edx + edx*4]
L106500f8:
    shl edx, 5
L106500fb:
    movss xmm0, dword ptr [edx + ebx*1 + 018h]
L10650101:
    lea edx, [edx + ebx*1 + 018h]
L10650105:
    movss dword ptr [ebp - 04ch], xmm0
L1065010a:
    movss xmm0, dword ptr [edx + 4]
L1065010f:
    movss dword ptr [ebp - 048h], xmm0
L10650114:
    movss xmm0, dword ptr [edx + 8]
L10650119:
    movss dword ptr [ebp - 044h], xmm0
L1065011e:
    mov edx, eax
L10650120:
    cmp eax, ecx
L10650122:
    jl short L10650126
L10650124:
    mov edx, ecx
L10650126:
    lea edx, [edx + edx*4]
L10650129:
    shl edx, 5
L1065012c:
    movss xmm0, dword ptr [edx + ebx*1 + 030h]
L10650132:
    lea edx, [edx + ebx*1 + 030h]
L10650136:
    movss dword ptr [ebp - 040h], xmm0
L1065013b:
    movss xmm0, dword ptr [edx + 4]
L10650140:
    movss dword ptr [ebp - 03ch], xmm0
L10650145:
    movss xmm0, dword ptr [edx + 8]
L1065014a:
    movss dword ptr [ebp - 038h], xmm0
L1065014f:
    cmp eax, ecx
L10650151:
    jl short L10650155
L10650153:
    mov eax, ecx
L10650155:
    lea eax, [eax + eax*4]
L10650158:
    shl eax, 5
L1065015b:
    movss xmm0, dword ptr [eax + ebx*1 + 024h]
L10650161:
    lea eax, [eax + ebx*1 + 024h]
L10650165:
    movss dword ptr [ebp - 064h], xmm0
L1065016a:
    movss xmm0, dword ptr [eax + 4]
L1065016f:
    lea ecx, [ebp - 064h]
L10650172:
    push ecx
L10650173:
    mov ecx, dword ptr [esi + 070h]
L10650176:
    movss dword ptr [ebp - 060h], xmm0
L1065017b:
    movss xmm0, dword ptr [eax + 8]
L10650180:
    lea edx, [ebp - 040h]
L10650183:
    push edx
L10650184:
    lea eax, [ebp - 04ch]
L10650187:
    push eax
L10650188:
    push ecx
L10650189:
    mov ecx, edi
L1065018b:
    movss dword ptr [ebp - 05ch], xmm0
L10650190:
    call set_control_point_orientation
L10650195:
    mov ecx, dword ptr [ebp - 4]
L10650198:
    pop edi
L10650199:
    pop esi
L1065019a:
    xor ecx, ebp
L1065019c:
    pop ebx
L1065019d:
    call check_cookie
L106501a2:
    mov esp, ebp
L106501a4:
    pop ebp
L106501a5:
    ret 0ch
random_cp_position ENDP
END


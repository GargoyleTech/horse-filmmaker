.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN security_cookie:DWORD
EXTERN vec_origin:DWORD
EXTERN particle_manager:DWORD
EXTERN negative_mask:DWORD
EXTERN get_orientation:PROC
EXTERN vector_vectors:PROC
EXTERN set_control_point:PROC
EXTERN set_orientation:PROC
EXTERN check_cookie:PROC
.code
PUBLIC impact_point
impact_point PROC
loc_674f90:
    push ebx
loc_674f91:
    mov ebx, esp
loc_674f93:
    sub esp, 8
loc_674f96:
    and esp, 0fffffff0h
loc_674f99:
    add esp, 4
loc_674f9c:
    push ebp
loc_674f9d:
    mov ebp, dword ptr [ebx + 4]
loc_674fa0:
    mov dword ptr [esp + 4], ebp
loc_674fa4:
    mov ebp, esp
loc_674fa6:
    sub esp, 0c8h
loc_674fac:
    mov eax, dword ptr [security_cookie]
loc_674fb1:
    xor eax, ebp
loc_674fb3:
    mov dword ptr [ebp - 4], eax
loc_674fb6:
    mov eax, dword ptr [ebx + 010h]
loc_674fb9:
    push esi
loc_674fba:
    push edi
loc_674fbb:
    mov edi, dword ptr [ebx + 8]
loc_674fbe:
    movss xmm0, dword ptr [edi + 034h]
loc_674fc3:
    comiss xmm0, dword ptr [eax]
loc_674fc6:
    mov esi, ecx
loc_674fc8:
    mov dword ptr [ebp - 05ch], eax
loc_674fcb:
    jb near ptr loc_6751f8
loc_674fd1:
    movq xmm1, qword ptr [esi + 084h]
loc_674fd9:
    mov eax, dword ptr [esi + 08ch]
loc_674fdf:
    movq qword ptr [ebp - 048h], xmm1
loc_674fe4:
    movss xmm1, dword ptr [vec_origin]
loc_674fec:
    ucomiss xmm1, dword ptr [esi + 084h]
loc_674ff3:
    mov dword ptr [ebp - 040h], eax
loc_674ff6:
    lahf 
loc_674ff7:
    test ah, 044h
loc_674ffa:
    jp short loc_675049
loc_674ffc:
    movss xmm1, dword ptr [vec_origin + 4]
loc_675004:
    ucomiss xmm1, dword ptr [esi + 088h]
loc_67500b:
    lahf 
loc_67500c:
    test ah, 044h
loc_67500f:
    jp short loc_675049
loc_675011:
    movss xmm1, dword ptr [vec_origin + 8]
loc_675019:
    ucomiss xmm1, dword ptr [esi + 08ch]
loc_675020:
    lahf 
loc_675021:
    test ah, 044h
loc_675024:
    jp short loc_675049
loc_675026:
    lea ecx, [ebp - 0b0h]
loc_67502c:
    push ecx
loc_67502d:
    lea edx, [ebp - 0bch]
loc_675033:
    push edx
loc_675034:
    lea eax, [ebp - 048h]
loc_675037:
    push eax
loc_675038:
    push ecx
loc_675039:
    mov ecx, dword ptr [esi + 070h]
loc_67503c:
    movss dword ptr [esp], xmm0
loc_675041:
    push ecx
loc_675042:
    mov ecx, edi
loc_675044:
    call get_orientation
loc_675049:
    mov ecx, dword ptr [edi + 07ch]
loc_67504c:
    mov eax, dword ptr [esi + 070h]
loc_67504f:
    dec ecx
loc_675050:
    cmp eax, ecx
loc_675052:
    jl short loc_675056
loc_675054:
    mov eax, ecx
loc_675056:
    movss xmm1, dword ptr [ebp - 048h]
loc_67505b:
    movss xmm2, dword ptr [ebp - 044h]
loc_675060:
    movss xmm3, dword ptr [ebp - 040h]
loc_675065:
    lea eax, [eax + eax*4]
loc_675068:
    shl eax, 5
loc_67506b:
    add eax, dword ptr [edi + 080h]
loc_675071:
    push 1
loc_675073:
    movq xmm0, qword ptr [eax]
loc_675077:
    movq qword ptr [ebp - 054h], xmm0
loc_67507c:
    mov edx, dword ptr [eax + 8]
loc_67507f:
    movss xmm0, dword ptr [esi + 07ch]
loc_675084:
    mov eax, dword ptr [particle_manager]
loc_675089:
    mulss xmm1, xmm0
loc_67508d:
    mulss xmm2, xmm0
loc_675091:
    mulss xmm3, xmm0
loc_675095:
    movss xmm0, dword ptr [ebp - 054h]
loc_67509a:
    addss xmm0, xmm1
loc_67509e:
    movss dword ptr [ebp - 08ch], xmm0
loc_6750a6:
    movss xmm0, dword ptr [ebp - 050h]
loc_6750ab:
    mov dword ptr [ebp - 04ch], edx
loc_6750ae:
    addss xmm0, xmm2
loc_6750b2:
    movss dword ptr [ebp - 088h], xmm0
loc_6750ba:
    movss xmm0, dword ptr [ebp - 04ch]
loc_6750bf:
    addss xmm0, xmm3
loc_6750c3:
    movss dword ptr [ebp - 084h], xmm0
loc_6750cb:
    mov ecx, dword ptr [eax + 013ch]
loc_6750d1:
    mov edx, dword ptr [ecx]
loc_6750d3:
    mov edx, dword ptr [edx + 02ch]
loc_6750d6:
    lea eax, [ebp - 03ch]
loc_6750d9:
    push eax
loc_6750da:
    mov eax, dword ptr [esi + 074h]
loc_6750dd:
    push eax
loc_6750de:
    push 0
loc_6750e0:
    push -1
loc_6750e2:
    lea eax, [ebp - 08ch]
loc_6750e8:
    push eax
loc_6750e9:
    lea eax, [ebp - 054h]
loc_6750ec:
    push eax
loc_6750ed:
    call edx
loc_6750ef:
    movss xmm0, dword ptr [ebp - 024h]
loc_6750f4:
    movss xmm1, dword ptr [ebp - 020h]
loc_6750f9:
    movss xmm2, dword ptr [ebp - 01ch]
loc_6750fe:
    movss dword ptr [ebp - 068h], xmm0
loc_675103:
    movss dword ptr [ebp - 064h], xmm1
loc_675108:
    mulss xmm0, xmm0
loc_67510c:
    movss dword ptr [ebp - 060h], xmm2
loc_675111:
    mulss xmm1, xmm1
loc_675115:
    mulss xmm2, xmm2
loc_675119:
    addss xmm1, xmm2
loc_67511d:
    addss xmm1, xmm0
loc_675121:
    xorps xmm0, xmm0
loc_675124:
    movss xmm0, xmm1
loc_675128:
    sqrtss xmm0, xmm0
loc_67512c:
    movaps xmmword ptr [ebp - 080h], xmm0
loc_675130:
    movss xmm0, dword ptr [ebp - 080h]
loc_675135:
    movss dword ptr [ebp - 058h], xmm0
loc_67513a:
    mov eax, dword ptr [ebp - 058h]
loc_67513d:
    and eax, 07f800000h
loc_675142:
    cmp eax, 07f800000h
loc_675147:
    je near ptr loc_6751e7
loc_67514d:
    lea ecx, [ebp - 098h]
loc_675153:
    push ecx
loc_675154:
    lea edx, [ebp - 0a4h]
loc_67515a:
    push edx
loc_67515b:
    lea eax, [ebp - 068h]
loc_67515e:
    push eax
loc_67515f:
    call vector_vectors
loc_675164:
    movss xmm0, dword ptr [esi + 080h]
loc_67516c:
    xorps xmm0, xmmword ptr [negative_mask]
loc_675173:
    movss xmm1, dword ptr [ebp - 048h]
loc_675178:
    movss xmm2, dword ptr [ebp - 044h]
loc_67517d:
    movss xmm3, dword ptr [ebp - 040h]
loc_675182:
    mov edx, dword ptr [esi + 06ch]
loc_675185:
    mulss xmm1, xmm0
loc_675189:
    mulss xmm2, xmm0
loc_67518d:
    mulss xmm3, xmm0
loc_675191:
    movss xmm0, dword ptr [ebp - 030h]
loc_675196:
    addss xmm0, xmm1
loc_67519a:
    movss dword ptr [ebp - 07ch], xmm0
loc_67519f:
    movss xmm0, dword ptr [ebp - 02ch]
loc_6751a4:
    add esp, 0ch
loc_6751a7:
    addss xmm0, xmm2
loc_6751ab:
    lea ecx, [ebp - 07ch]
loc_6751ae:
    movss dword ptr [ebp - 078h], xmm0
loc_6751b3:
    movss xmm0, dword ptr [ebp - 028h]
loc_6751b8:
    push ecx
loc_6751b9:
    addss xmm0, xmm3
loc_6751bd:
    push edx
loc_6751be:
    mov ecx, edi
loc_6751c0:
    movss dword ptr [ebp - 074h], xmm0
loc_6751c5:
    call set_control_point
loc_6751ca:
    lea eax, [ebp - 098h]
loc_6751d0:
    push eax
loc_6751d1:
    mov eax, dword ptr [esi + 06ch]
loc_6751d4:
    lea ecx, [ebp - 0a4h]
loc_6751da:
    push ecx
loc_6751db:
    lea edx, [ebp - 068h]
loc_6751de:
    push edx
loc_6751df:
    push eax
loc_6751e0:
    mov ecx, edi
loc_6751e2:
    call set_orientation
loc_6751e7:
    movss xmm0, dword ptr [esi + 078h]
loc_6751ec:
    mov ecx, dword ptr [ebp - 05ch]
loc_6751ef:
    addss xmm0, dword ptr [edi + 034h]
loc_6751f4:
    movss dword ptr [ecx], xmm0
loc_6751f8:
    mov ecx, dword ptr [ebp - 4]
loc_6751fb:
    pop edi
loc_6751fc:
    xor ecx, ebp
loc_6751fe:
    pop esi
loc_6751ff:
    call check_cookie
loc_675204:
    mov esp, ebp
loc_675206:
    pop ebp
loc_675207:
    mov esp, ebx
loc_675209:
    pop ebx
loc_67520a:
    ret 0ch
impact_point ENDP
END

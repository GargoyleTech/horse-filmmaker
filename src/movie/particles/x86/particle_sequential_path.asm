; C_INIT_CreateSequentialPath scalar initializer, RVA 0x615e70.
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN calculate_path_values:NEAR
EXTERN check_cookie:NEAR
EXTERN security_cookie:DWORD
EXTERN float_negative_one:DWORD
EXTERN float_two:DWORD
EXTERN negative_float_mask:DWORD
EXTERN float_one_plus_epsilon:DWORD
EXTERN random_float_table:DWORD
.code
PUBLIC sequential_path_init
sequential_path_init PROC
L615e70:
    push ebp
L615e71:
    mov ebp, esp
L615e73:
    sub esp, 070h
L615e76:
    mov eax, dword ptr [security_cookie]
L615e7b:
    xor eax, ebp
L615e7d:
    mov dword ptr [ebp - 4], eax
L615e80:
    cmp dword ptr [ebp + 010h], 0
L615e84:
    mov eax, dword ptr [ebp + 018h]
L615e87:
    push esi
L615e88:
    mov esi, dword ptr [ebp + 8]
L615e8b:
    push edi
L615e8c:
    mov edi, ecx
L615e8e:
    mov ecx, dword ptr [ebp + 0ch]
L615e91:
    mov dword ptr [ebp - 020h], ecx
L615e94:
    mov dword ptr [ebp - 01ch], eax
L615e97:
    je near ptr L61621a
L615e9d:
    push ebx
L615e9e:
    jmp short L615ea3
L615ea0:
    mov ecx, dword ptr [ebp - 020h]
L615ea3:
    mov eax, ecx
L615ea5:
    cdq
L615ea6:
    and edx, 3
L615ea9:
    lea ebx, [edx + eax*1]
L615eac:
    mov edx, dword ptr [esi + 0f8h]
L615eb2:
    mov eax, ecx
L615eb4:
    mov ecx, dword ptr [esi + 0158h]
L615eba:
    sar ebx, 2
L615ebd:
    imul ecx, ebx
L615ec0:
    and eax, 3
L615ec3:
    add ecx, eax
L615ec5:
    lea ecx, [edx + ecx*4]
L615ec8:
    mov edx, dword ptr [esi + 0178h]
L615ece:
    movq xmm0, qword ptr [edi + 07ch]
L615ed3:
    imul edx, ebx
L615ed6:
    dec dword ptr [ebp + 010h]
L615ed9:
    movss xmm1, dword ptr [float_negative_one]
L615ee1:
    movss xmm3, dword ptr [float_two]
L615ee9:
    mov dword ptr [ebp - 058h], ecx
L615eec:
    mov ecx, dword ptr [esi + 0118h]
L615ef2:
    add edx, eax
L615ef4:
    lea edx, [ecx + edx*4]
L615ef7:
    mov ecx, dword ptr [esi + 0160h]
L615efd:
    imul ecx, ebx
L615f00:
    add ecx, eax
L615f02:
    cmp byte ptr [edi + 079h], 0
L615f06:
    mov dword ptr [ebp - 054h], edx
L615f09:
    mov edx, dword ptr [esi + 0100h]
L615f0f:
    mov dword ptr [ebp - 048h], eax
L615f12:
    lea eax, [edx + ecx*4]
L615f15:
    mov ecx, dword ptr [edi + 08ch]
L615f1b:
    movq qword ptr [ebp - 018h], xmm0
L615f20:
    movq xmm0, qword ptr [edi + 084h]
L615f28:
    mov dword ptr [ebp - 04ch], eax
L615f2b:
    mov eax, dword ptr [ebp - 01ch]
L615f2e:
    movq qword ptr [ebp - 010h], xmm0
L615f33:
    mov dword ptr [ebp - 8], ecx
L615f36:
    je near ptr L615fc9
L615f3c:
    mov ecx, dword ptr [edi + 07ch]
L615f3f:
    mov edx, dword ptr [edi + 080h]
L615f45:
    movss xmm2, dword ptr [eax + 0ch]
L615f4a:
    sub edx, ecx
L615f4c:
    xorps xmm0, xmm0
L615f4f:
    cvtsi2ss xmm0, edx
L615f53:
    comiss xmm2, xmm0
L615f56:
    ja short L615f64
L615f58:
    xorps xmm0, xmm0
L615f5b:
    cvtsi2ss xmm0, ecx
L615f5f:
    comiss xmm0, xmm2
L615f62:
    jbe short L615fbd
L615f64:
    cmp byte ptr [edi + 078h], 0
L615f68:
    je short L615f78
L615f6a:
    xorps xmm0, xmm0
L615f6d:
    cvtsi2ss xmm0, ecx
L615f71:
    movss dword ptr [eax + 0ch], xmm0
L615f76:
    jmp short L615fbd
L615f78:
    movss xmm0, dword ptr [eax + 014h]
L615f7d:
    mulss xmm0, xmm1
L615f81:
    movss dword ptr [eax + 014h], xmm0
L615f86:
    mulss xmm0, xmm3
L615f8a:
    addss xmm0, xmm2
L615f8e:
    movss xmm2, dword ptr [eax + 8]
L615f93:
    movss dword ptr [eax + 0ch], xmm0
L615f98:
    movss xmm0, dword ptr [eax + 010h]
L615f9d:
    mulss xmm0, xmm1
L615fa1:
    movss dword ptr [eax + 010h], xmm0
L615fa6:
    mulss xmm0, xmm3
L615faa:
    addss xmm0, dword ptr [eax + 4]
L615faf:
    mulss xmm2, xmm1
L615fb3:
    movss dword ptr [eax + 8], xmm2
L615fb8:
    movss dword ptr [eax + 4], xmm0
L615fbd:
    cvttss2si ecx, dword ptr [eax + 0ch]
L615fc2:
    mov dword ptr [ebp - 018h], ecx
L615fc5:
    inc ecx
L615fc6:
    mov dword ptr [ebp - 014h], ecx
L615fc9:
    movss xmm2, dword ptr [eax + 4]
L615fce:
    comiss xmm2, dword ptr [float_one_plus_epsilon]
L615fd5:
    ja short L615fdf
L615fd7:
    xorps xmm0, xmm0
L615fda:
    comiss xmm0, xmm2
L615fdd:
    jbe short L61601b
L615fdf:
    cmp byte ptr [edi + 078h], 0
L615fe3:
    jne short L61600d
L615fe5:
    cmp byte ptr [edi + 079h], 0
L615fe9:
    jne short L61600d
L615feb:
    movss xmm0, dword ptr [eax + 010h]
L615ff0:
    movss xmm4, dword ptr [eax + 8]
L615ff5:
    mulss xmm0, xmm1
L615ff9:
    movss dword ptr [eax + 010h], xmm0
L615ffe:
    mulss xmm4, xmm1
L616002:
    movss dword ptr [eax + 8], xmm4
L616007:
    mulss xmm0, xmm3
L61600b:
    jmp short L616012
L61600d:
    movss xmm0, dword ptr [eax + 8]
L616012:
    addss xmm0, xmm2
L616016:
    movss dword ptr [eax + 4], xmm0
L61601b:
    movss xmm0, dword ptr [eax + 4]
L616020:
    lea eax, [ebp - 064h]
L616023:
    push eax
L616024:
    mov eax, dword ptr [ebp - 054h]
L616027:
    lea ecx, [ebp - 02ch]
L61602a:
    push ecx
L61602b:
    lea edx, [ebp - 038h]
L61602e:
    push edx
L61602f:
    push ecx
L616030:
    movss dword ptr [ebp - 050h], xmm0
L616035:
    movss xmm0, dword ptr [eax]
L616039:
    lea ecx, [ebp - 018h]
L61603c:
    movss dword ptr [esp], xmm0
L616041:
    push ecx
L616042:
    mov ecx, esi
L616044:
    call calculate_path_values
L616049:
    mov ecx, dword ptr [esi + 0364h]
L61604f:
    mov eax, dword ptr [esi + 0368h]
L616055:
    movss xmm1, dword ptr [edi + 070h]
L61605a:
    movss xmm5, dword ptr [ebp - 028h]
L61605f:
    subss xmm5, dword ptr [ebp - 034h]
L616064:
    movss xmm6, dword ptr [ebp - 024h]
L616069:
    subss xmm6, dword ptr [ebp - 030h]
L61606e:
    movss xmm7, dword ptr [ebp - 05ch]
L616073:
    subss xmm7, dword ptr [ebp - 024h]
L616078:
    add eax, ecx
L61607a:
    movaps xmm0, xmm1
L61607d:
    xorps xmm0, xmmword ptr [negative_float_mask]
L616084:
    subss xmm1, xmm0
L616088:
    movaps xmm4, xmm1
L61608b:
    mov edx, eax
L61608d:
    and edx, 0fffh
L616093:
    movss xmm1, dword ptr [edx*4 + random_float_table]
L61609c:
    lea edx, [eax + 1]
L61609f:
    add eax, 2
L6160a2:
    mulss xmm1, xmm4
L6160a6:
    and edx, 0fffh
L6160ac:
    movss xmm2, dword ptr [edx*4 + random_float_table]
L6160b5:
    mulss xmm2, xmm4
L6160b9:
    and eax, 0fffh
L6160be:
    movss xmm3, dword ptr [eax*4 + random_float_table]
L6160c7:
    mulss xmm3, xmm4
L6160cb:
    movss xmm4, dword ptr [ebp - 02ch]
L6160d0:
    subss xmm4, dword ptr [ebp - 038h]
L6160d5:
    addss xmm1, xmm0
L6160d9:
    addss xmm2, xmm0
L6160dd:
    addss xmm3, xmm0
L6160e1:
    movss xmm0, dword ptr [ebp - 064h]
L6160e6:
    subss xmm0, dword ptr [ebp - 02ch]
L6160eb:
    movss dword ptr [ebp - 070h], xmm0
L6160f0:
    movss xmm0, dword ptr [ebp - 060h]
L6160f5:
    subss xmm0, dword ptr [ebp - 028h]
L6160fa:
    movss dword ptr [ebp - 06ch], xmm0
L6160ff:
    movss xmm0, dword ptr [ebp - 050h]
L616104:
    mulss xmm5, xmm0
L616108:
    addss xmm5, dword ptr [ebp - 034h]
L61610d:
    mulss xmm6, xmm0
L616111:
    addss xmm6, dword ptr [ebp - 030h]
L616116:
    movss dword ptr [ebp - 040h], xmm5
L61611b:
    movss xmm5, dword ptr [ebp - 070h]
L616120:
    movss dword ptr [ebp - 03ch], xmm6
L616125:
    movss xmm6, dword ptr [ebp - 06ch]
L61612a:
    mulss xmm5, xmm0
L61612e:
    addss xmm5, dword ptr [ebp - 02ch]
L616133:
    mulss xmm6, xmm0
L616137:
    addss xmm6, dword ptr [ebp - 028h]
L61613c:
    subss xmm6, dword ptr [ebp - 040h]
L616141:
    mulss xmm7, xmm0
L616145:
    addss xmm7, dword ptr [ebp - 024h]
L61614a:
    subss xmm7, dword ptr [ebp - 03ch]
L61614f:
    mulss xmm4, xmm0
L616153:
    addss xmm4, dword ptr [ebp - 038h]
L616158:
    subss xmm5, xmm4
L61615c:
    add ecx, 3
L61615f:
    mulss xmm5, xmm0
L616163:
    mulss xmm6, xmm0
L616167:
    addss xmm6, dword ptr [ebp - 040h]
L61616c:
    mov dword ptr [esi + 0364h], ecx
L616172:
    movss dword ptr [ebp - 044h], xmm4
L616177:
    mulss xmm7, xmm0
L61617b:
    addss xmm5, xmm4
L61617f:
    mov eax, dword ptr [ebp - 058h]
L616182:
    addss xmm7, dword ptr [ebp - 03ch]
L616187:
    addss xmm1, xmm5
L61618b:
    movss dword ptr [eax], xmm1
L61618f:
    addss xmm2, xmm6
L616193:
    movss dword ptr [eax + 010h], xmm2
L616198:
    addss xmm3, xmm7
L61619c:
    movss dword ptr [eax + 020h], xmm3
L6161a1:
    mov eax, dword ptr [ebp - 04ch]
L6161a4:
    movss dword ptr [eax], xmm1
L6161a8:
    movss dword ptr [eax + 010h], xmm2
L6161ad:
    movss dword ptr [eax + 020h], xmm3
L6161b2:
    cmp byte ptr [edi + 07ah], 0
L6161b6:
    je short L6161eb
L6161b8:
    mov eax, dword ptr [esi + 0194h]
L6161be:
    mov ecx, dword ptr [esi + 0134h]
L6161c4:
    imul eax, ebx
L6161c7:
    add eax, dword ptr [ebp - 048h]
L6161ca:
    movd xmm1, dword ptr [ebp - 018h]
L6161cf:
    movd xmm2, dword ptr [ebp - 014h]
L6161d4:
    cvtdq2ps xmm1, xmm1
L6161d7:
    lea eax, [ecx + eax*4]
L6161da:
    cvtdq2ps xmm2, xmm2
L6161dd:
    movss dword ptr [eax], xmm0
L6161e1:
    movss dword ptr [eax + 010h], xmm1
L6161e6:
    movss dword ptr [eax + 020h], xmm2
L6161eb:
    mov eax, dword ptr [ebp - 01ch]
L6161ee:
    movss xmm0, dword ptr [eax + 010h]
L6161f3:
    addss xmm0, dword ptr [eax + 4]
L6161f8:
    inc dword ptr [ebp - 020h]
L6161fb:
    cmp dword ptr [ebp + 010h], 0
L6161ff:
    movss dword ptr [eax + 4], xmm0
L616204:
    movss xmm0, dword ptr [eax + 014h]
L616209:
    addss xmm0, dword ptr [eax + 0ch]
L61620e:
    movss dword ptr [eax + 0ch], xmm0
L616213:
    jne near ptr L615ea0
L616219:
    pop ebx
L61621a:
    mov ecx, dword ptr [ebp - 4]
L61621d:
    pop edi
L61621e:
    xor ecx, ebp
L616220:
    pop esi
L616221:
    call check_cookie
L616226:
    mov esp, ebp
L616228:
    pop ebp
L616229:
    ret 014h
sequential_path_init ENDP
END


.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ?Grow@?$CUtlMemory@VVector4D@@H@@QAEXH@Z:NEAR
EXTERN ?Set@?$CDmaArrayBase@VQuaternion@@V?$CDmaDataInternal@V?$CUtlVector@VQuaternion@@V?$CUtlMemory@VQuaternion@@H@@@@@@@@QAEXHABVQuaternion@@@Z:NEAR
EXTERN ?QuaternionNormalize@@YAMAAVQuaternion@@@Z:NEAR
EXTERN ?QuaternionAverageExponential@@YAXAAVQuaternion@@HPBV1@PBM@Z:NEAR
EXTERN ?QuaternionSlerp@@YAXABVQuaternion@@0MAAV1@@Z:NEAR
EXTERN movieobjects_generate_binomial_kernel:NEAR
EXTERN ?_V_memset@@YAXPAXHH@Z:NEAR
EXTERN ?_V_memmove@@YAXPAXPBXH@Z:NEAR
EXTERN @__security_check_cookie@4:NEAR
EXTERN __alloca_probe_16:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN __real@3f800000:DWORD
EXTERN movieobjects_binomial_kernel_table:DWORD
EXTERN movieobjects_binomial_kernel_table_end:DWORD
EXTERN ___security_cookie:DWORD
.code
PUBLIC ?GaussianFilter@?$CDmeTypedLogLayer@VQuaternion@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z
?GaussianFilter@?$CDmeTypedLogLayer@VQuaternion@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z PROC
L552ec0:
    push ebp
L552ec1:
    mov ebp, esp
L552ec3:
    sub esp, 064h
L552ec6:
    mov eax, dword ptr [___security_cookie]
L552ecb:
    xor eax, ebp
L552ecd:
    mov dword ptr [ebp - 4], eax
L552ed0:
    mov eax, dword ptr [ecx]
L552ed2:
    mov edx, dword ptr [eax + 0cch]
L552ed8:
    push ebx
L552ed9:
    push esi
L552eda:
    push edi
L552edb:
    mov dword ptr [ebp - 01ch], ecx
L552ede:
    call edx
L552ee0:
    mov ebx, dword ptr [ebp + 010h]
L552ee3:
    mov eax, ebx
L552ee5:
    imul eax, ebx
L552ee8:
    lea eax, [eax*4 + movieobjects_binomial_kernel_table]
L552eef:
    mov dword ptr [ebp - 8], eax
L552ef2:
    cmp eax, OFFSET movieobjects_binomial_kernel_table_end
L552ef7:
    jb short L552f1b
L552ef9:
    lea esi, [ebx + ebx + 1]
L552efd:
    lea eax, [esi*4 + 0fh]
L552f04:
    and eax, 0fffffff0h
L552f07:
    call __alloca_probe_16
L552f0c:
    mov eax, esp
L552f0e:
    push esi
L552f0f:
    push eax
L552f10:
    mov dword ptr [ebp - 8], eax
L552f13:
    call movieobjects_generate_binomial_kernel
L552f18:
    add esp, 8
L552f1b:
    mov eax, dword ptr [ebp + 0ch]
L552f1e:
    mov edi, dword ptr [ebp + 8]
L552f21:
    sub eax, edi
L552f23:
    xor esi, esi
L552f25:
    inc eax
L552f26:
    mov dword ptr [ebp - 030h], esi
L552f29:
    mov dword ptr [ebp - 018h], eax
L552f2c:
    mov dword ptr [ebp - 02ch], eax
L552f2f:
    mov dword ptr [ebp - 028h], esi
L552f32:
    cmp eax, esi
L552f34:
    je short L552f4c
L552f36:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L552f3c:
    mov ecx, dword ptr [ecx]
L552f3e:
    mov edx, dword ptr [ecx]
L552f40:
    shl eax, 4
L552f43:
    push eax
L552f44:
    mov eax, dword ptr [edx + 4]
L552f47:
    call eax
L552f49:
    mov dword ptr [ebp - 030h], eax
L552f4c:
    mov ecx, dword ptr [ebp - 030h]
L552f4f:
    lea eax, [ebx + ebx + 1]
L552f53:
    mov dword ptr [ebp - 044h], eax
L552f56:
    lea eax, [eax*4 + 0fh]
L552f5d:
    and eax, 0fffffff0h
L552f60:
    mov dword ptr [ebp - 024h], esi
L552f63:
    mov dword ptr [ebp - 020h], ecx
L552f66:
    call __alloca_probe_16
L552f6b:
    mov esi, esp
L552f6d:
    cmp edi, dword ptr [ebp + 0ch]
L552f70:
    jg near ptr L5531e2
L552f76:
    mov ecx, dword ptr [ebp - 018h]
L552f79:
    mov eax, edi
L552f7b:
    sub eax, ebx
L552f7d:
    mov dword ptr [ebp - 014h], eax
L552f80:
    db 08dh, 014h, 01fh
L552f83:
    shl eax, 4
L552f86:
    mov dword ptr [ebp - 0ch], edx
L552f89:
    mov dword ptr [ebp - 038h], eax
L552f8c:
    mov dword ptr [ebp - 018h], ecx
L552f8f:
    mov ecx, dword ptr [ebp - 01ch]
L552f92:
    mov edx, dword ptr [ebp - 8]
L552f95:
    mov ecx, dword ptr [ecx + 098h]
L552f9b:
    mov dword ptr [ebp - 034h], edx
L552f9e:
    mov edx, dword ptr [ebp + 0ch]
L552fa1:
    db 08dh, 01ch, 001h
L552fa4:
    mov eax, dword ptr [ebp - 044h]
L552fa7:
    cmp dword ptr [ebp - 014h], edi
L552faa:
    jl short L552fb8
L552fac:
    mov edi, dword ptr [ebp + 8]
L552faf:
    cmp dword ptr [ebp - 0ch], edx
L552fb2:
    jle near ptr L553114
L552fb8:
    mov eax, dword ptr [ebp - 014h]
L552fbb:
    mov dword ptr [ebp - 034h], esi
L552fbe:
    cmp eax, edx
L552fc0:
    jle short L552fc6
L552fc2:
    mov edi, edx
L552fc4:
    jmp short L552fcc
L552fc6:
    cmp eax, edi
L552fc8:
    jl short L552fcc
L552fca:
    mov edi, eax
L552fcc:
    mov eax, dword ptr [ebp + 0ch]
L552fcf:
    mov edx, dword ptr [ebp - 0ch]
L552fd2:
    cmp edx, eax
L552fd4:
    jg short L552fdf
L552fd6:
    mov eax, dword ptr [ebp + 8]
L552fd9:
    cmp edx, eax
L552fdb:
    jl short L552fdf
L552fdd:
    mov eax, edx
L552fdf:
    sub eax, edi
L552fe1:
    inc eax
L552fe2:
    lea edx, [eax*4]
L552fe9:
    push edx
L552fea:
    mov ebx, edi
L552fec:
    shl ebx, 4
L552fef:
    add ebx, ecx
L552ff1:
    push 0
L552ff3:
    push esi
L552ff4:
    mov dword ptr [ebp - 03ch], eax
L552ff7:
    mov dword ptr [ebp - 040h], ebx
L552ffa:
    call ?_V_memset@@YAXPAXHH@Z
L552fff:
    mov eax, dword ptr [ebp - 014h]
L553002:
    mov ecx, dword ptr [ebp - 0ch]
L553005:
    add esp, 0ch
L553008:
    mov edx, eax
L55300a:
    cmp eax, ecx
L55300c:
    jg near ptr L55310e
L553012:
    sub ecx, eax
L553014:
    inc ecx
L553015:
    cmp ecx, 4
L553018:
    jl near ptr L5530d6
L55301e:
    mov ecx, dword ptr [ebp - 8]
L553021:
    add eax, 2
L553024:
    mov dword ptr [ebp - 010h], eax
L553027:
    add ecx, 8
L55302a:
    mov ebx, dword ptr [ebp + 0ch]
L55302d:
    cmp edx, ebx
L55302f:
    jle short L553035
L553031:
    mov eax, ebx
L553033:
    jmp short L55303e
L553035:
    mov eax, dword ptr [ebp + 8]
L553038:
    cmp edx, eax
L55303a:
    jl short L55303e
L55303c:
    mov eax, edx
L55303e:
    movss xmm0, dword ptr [ecx - 8]
L553043:
    sub eax, edi
L553045:
    addss xmm0, dword ptr [esi + eax*4]
L55304a:
    movss dword ptr [esi + eax*4], xmm0
L55304f:
    mov eax, dword ptr [ebp - 010h]
L553052:
    dec eax
L553053:
    cmp eax, ebx
L553055:
    jg short L55305e
L553057:
    mov ebx, dword ptr [ebp + 8]
L55305a:
    cmp eax, ebx
L55305c:
    jge short L553060
L55305e:
    mov eax, ebx
L553060:
    movss xmm0, dword ptr [ecx - 4]
L553065:
    mov ebx, dword ptr [ebp - 010h]
L553068:
    sub eax, edi
L55306a:
    addss xmm0, dword ptr [esi + eax*4]
L55306f:
    movss dword ptr [esi + eax*4], xmm0
L553074:
    mov eax, dword ptr [ebp + 0ch]
L553077:
    cmp ebx, eax
L553079:
    jg short L553084
L55307b:
    mov eax, dword ptr [ebp + 8]
L55307e:
    cmp ebx, eax
L553080:
    jl short L553084
L553082:
    mov eax, ebx
L553084:
    movss xmm0, dword ptr [ecx]
L553088:
    sub eax, edi
L55308a:
    addss xmm0, dword ptr [esi + eax*4]
L55308f:
    movss dword ptr [esi + eax*4], xmm0
L553094:
    lea eax, [ebx + 1]
L553097:
    mov ebx, dword ptr [ebp + 0ch]
L55309a:
    cmp eax, ebx
L55309c:
    jg short L5530a5
L55309e:
    mov ebx, dword ptr [ebp + 8]
L5530a1:
    cmp eax, ebx
L5530a3:
    jge short L5530a7
L5530a5:
    mov eax, ebx
L5530a7:
    movss xmm0, dword ptr [ecx + 4]
L5530ac:
    add dword ptr [ebp - 010h], 4
L5530b0:
    sub eax, edi
L5530b2:
    addss xmm0, dword ptr [esi + eax*4]
L5530b7:
    movss dword ptr [esi + eax*4], xmm0
L5530bc:
    mov eax, dword ptr [ebp - 0ch]
L5530bf:
    add edx, 4
L5530c2:
    add eax, -3
L5530c5:
    add ecx, 010h
L5530c8:
    cmp edx, eax
L5530ca:
    jle near ptr L55302a
L5530d0:
    mov ebx, dword ptr [ebp - 040h]
L5530d3:
    mov eax, dword ptr [ebp - 014h]
L5530d6:
    cmp edx, dword ptr [ebp - 0ch]
L5530d9:
    jg short L55310e
L5530db:
    mov ecx, edx
L5530dd:
    sub ecx, eax
L5530df:
    mov eax, dword ptr [ebp - 8]
L5530e2:
    lea ecx, [eax + ecx*4]
L5530e5:
    mov eax, dword ptr [ebp + 0ch]
L5530e8:
    cmp edx, eax
L5530ea:
    jg short L5530f5
L5530ec:
    mov eax, dword ptr [ebp + 8]
L5530ef:
    cmp edx, eax
L5530f1:
    jl short L5530f5
L5530f3:
    mov eax, edx
L5530f5:
    movss xmm0, dword ptr [ecx]
L5530f9:
    sub eax, edi
L5530fb:
    addss xmm0, dword ptr [esi + eax*4]
L553100:
    inc edx
L553101:
    add ecx, 4
L553104:
    movss dword ptr [esi + eax*4], xmm0
L553109:
    cmp edx, dword ptr [ebp - 0ch]
L55310c:
    jle short L5530e5
L55310e:
    mov edi, dword ptr [ebp + 8]
L553111:
    mov eax, dword ptr [ebp - 03ch]
L553114:
    test eax, eax
L553116:
    jg short L553139
L553118:
    xorps xmm0, xmm0
L55311b:
    movss dword ptr [ebp - 054h], xmm0
L553120:
    movss dword ptr [ebp - 050h], xmm0
L553125:
    movss dword ptr [ebp - 04ch], xmm0
L55312a:
    movss xmm0, dword ptr [__real@3f800000]
L553132:
    movss dword ptr [ebp - 048h], xmm0
L553137:
    jmp short L55315f
L553139:
    mov ecx, dword ptr [ebp - 034h]
L55313c:
    push ecx
L55313d:
    push ebx
L55313e:
    push eax
L55313f:
    lea edx, [ebp - 064h]
L553142:
    push edx
L553143:
    call ?QuaternionAverageExponential@@YAXAAVQuaternion@@HPBV1@PBM@Z
L553148:
    movq xmm0, qword ptr [ebp - 064h]
L55314d:
    movq qword ptr [ebp - 054h], xmm0
L553152:
    movq xmm0, qword ptr [ebp - 05ch]
L553157:
    add esp, 010h
L55315a:
    movq qword ptr [ebp - 04ch], xmm0
L55315f:
    mov eax, dword ptr [ebp - 024h]
L553162:
    mov ecx, dword ptr [ebp - 02ch]
L553165:
    lea edx, [eax + 1]
L553168:
    mov ebx, eax
L55316a:
    cmp edx, ecx
L55316c:
    jle short L55317d
L55316e:
    sub eax, ecx
L553170:
    inc eax
L553171:
    push eax
L553172:
    lea ecx, [ebp - 030h]
L553175:
    call ?Grow@?$CUtlMemory@VVector4D@@H@@QAEXH@Z
L55317a:
    mov eax, dword ptr [ebp - 024h]
L55317d:
    mov ecx, dword ptr [ebp - 030h]
L553180:
    inc eax
L553181:
    mov dword ptr [ebp - 024h], eax
L553184:
    sub eax, ebx
L553186:
    dec eax
L553187:
    mov dword ptr [ebp - 020h], ecx
L55318a:
    test eax, eax
L55318c:
    jle short L5531a9
L55318e:
    mov edx, ebx
L553190:
    shl edx, 4
L553193:
    shl eax, 4
L553196:
    add ecx, edx
L553198:
    push eax
L553199:
    push ecx
L55319a:
    add ecx, 010h
L55319d:
    push ecx
L55319e:
    call ?_V_memmove@@YAXPAXPBXH@Z
L5531a3:
    mov ecx, dword ptr [ebp - 030h]
L5531a6:
    add esp, 0ch
L5531a9:
    shl ebx, 4
L5531ac:
    add ebx, ecx
L5531ae:
    je short L5531c3
L5531b0:
    movq xmm0, qword ptr [ebp - 054h]
L5531b5:
    movq qword ptr [ebx], xmm0
L5531b9:
    movq xmm0, qword ptr [ebp - 04ch]
L5531be:
    movq qword ptr [ebx + 8], xmm0
L5531c3:
    mov eax, dword ptr [ebp - 038h]
L5531c6:
    mov edx, 1
L5531cb:
    add dword ptr [ebp - 014h], edx
L5531ce:
    add dword ptr [ebp - 0ch], edx
L5531d1:
    add eax, 010h
L5531d4:
    sub dword ptr [ebp - 018h], edx
L5531d7:
    mov dword ptr [ebp - 038h], eax
L5531da:
    jne near ptr L552f8f
L5531e0:
    jmp short L5531e5
L5531e2:
    mov ecx, dword ptr [ebp - 030h]
L5531e5:
    mov ebx, edi
L5531e7:
    cmp edi, dword ptr [ebp + 0ch]
L5531ea:
    jg near ptr L5532ab
L5531f0:
    movss xmm1, dword ptr [ebp + 018h]
L5531f5:
    shl edi, 4
L5531f8:
    mov dword ptr [ebp - 8], edi
L5531fb:
    mov edi, dword ptr [ebp + 014h]
L5531fe:
    mov dword ptr [ebp - 010h], ecx
L553201:
    mov eax, dword ptr [ebp - 01ch]
L553204:
    mov edx, dword ptr [eax + 068h]
L553207:
    mov eax, dword ptr [edx + ebx*4]
L55320a:
    mov edx, dword ptr [edi]
L55320c:
    cmp eax, edx
L55320e:
    jl near ptr L553296
L553214:
    mov esi, dword ptr [edi + 0ch]
L553217:
    cmp eax, esi
L553219:
    jg short L553296
L55321b:
    mov ecx, dword ptr [edi + 4]
L55321e:
    movaps xmm0, xmm1
L553221:
    cmp eax, ecx
L553223:
    jge short L55322b
L553225:
    sub eax, edx
L553227:
    sub ecx, edx
L553229:
    jmp short L553236
L55322b:
    mov ecx, dword ptr [edi + 8]
L55322e:
    cmp eax, ecx
L553230:
    jle short L553250
L553232:
    sub eax, esi
L553234:
    sub ecx, esi
L553236:
    xorps xmm0, xmm0
L553239:
    cvtsi2sd xmm0, eax
L55323d:
    xorps xmm2, xmm2
L553240:
    cvtsi2sd xmm2, ecx
L553244:
    divsd xmm0, xmm2
L553248:
    cvtpd2ps xmm0, xmm0
L55324c:
    mulss xmm0, xmm1
L553250:
    mov esi, dword ptr [ebp - 01ch]
L553253:
    mov edx, dword ptr [esi + 098h]
L553259:
    add edx, dword ptr [ebp - 8]
L55325c:
    lea eax, [ebp - 064h]
L55325f:
    push eax
L553260:
    push ecx
L553261:
    mov ecx, dword ptr [ebp - 010h]
L553264:
    movss dword ptr [esp], xmm0
L553269:
    push ecx
L55326a:
    push edx
L55326b:
    call ?QuaternionSlerp@@YAXABVQuaternion@@0MAAV1@@Z
L553270:
    lea eax, [ebp - 064h]
L553273:
    push eax
L553274:
    call ?QuaternionNormalize@@YAMAAVQuaternion@@@Z
L553279:
    fstp st(0)
L55327b:
    add esp, 014h
L55327e:
    lea ecx, [ebp - 064h]
L553281:
    push ecx
L553282:
    push ebx
L553283:
    lea ecx, [esi + 098h]
L553289:
    call ?Set@?$CDmaArrayBase@VQuaternion@@V?$CDmaDataInternal@V?$CUtlVector@VQuaternion@@V?$CUtlMemory@VQuaternion@@H@@@@@@@@QAEXHABVQuaternion@@@Z
L55328e:
    movss xmm1, dword ptr [ebp + 018h]
L553293:
    mov ecx, dword ptr [ebp - 030h]
L553296:
    mov eax, 010h
L55329b:
    add dword ptr [ebp - 8], eax
L55329e:
    add dword ptr [ebp - 010h], eax
L5532a1:
    inc ebx
L5532a2:
    cmp ebx, dword ptr [ebp + 0ch]
L5532a5:
    jle near ptr L553201
L5532ab:
    cmp dword ptr [ebp - 028h], 0
L5532af:
    jl short L5532c7
L5532b1:
    test ecx, ecx
L5532b3:
    je short L5532c7
L5532b5:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L5532bb:
    mov eax, dword ptr [edx]
L5532bd:
    mov edx, dword ptr [eax]
L5532bf:
    push ecx
L5532c0:
    mov ecx, eax
L5532c2:
    mov eax, dword ptr [edx + 014h]
L5532c5:
    call eax
L5532c7:
    lea esp, [ebp - 070h]
L5532ca:
    pop edi
L5532cb:
    pop esi
L5532cc:
    pop ebx
L5532cd:
    mov ecx, dword ptr [ebp - 4]
L5532d0:
    xor ecx, ebp
L5532d2:
    call @__security_check_cookie@4
L5532d7:
    mov esp, ebp
L5532d9:
    pop ebp
L5532da:
    ret 018h
?GaussianFilter@?$CDmeTypedLogLayer@VQuaternion@@@@UAEXHHHABUTimeSelection_t@@MW4LogComponents_t@@@Z ENDP
END

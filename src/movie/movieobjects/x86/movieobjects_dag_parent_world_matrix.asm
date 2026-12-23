; CDmeDag::GetParentWorldMatrix, RVA 004c6100
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN security_cookie:DWORD
EXTERN children_cache_initialized:DWORD
EXTERN data_model:DWORD
EXTERN children_literal:DWORD
EXTERN children_symbol_cache:DWORD
EXTERN find_referring_dag:NEAR
EXTERN override_parent_literal:DWORD
EXTERN get_dag_element:NEAR
EXTERN override_position_literal:DWORD
EXTERN find_attribute:NEAR
EXTERN attribute_get_bool:NEAR
EXTERN override_rotation_literal:DWORD
EXTERN dag_get_abs_transform:NEAR
EXTERN check_cookie:NEAR
EXTERN different_parents_warning:DWORD
EXTERN __imp__Warning:DWORD
EXTERN transform_get_matrix:NEAR
EXTERN set_identity_matrix:NEAR
EXTERN dag_compute_world_transform:NEAR
EXTERN transform_get_position:NEAR
EXTERN transform_get_orientation:NEAR
EXTERN matrix_angles_with_scale:NEAR
EXTERN quaternion_mult:NEAR
EXTERN dag_get_abs_position:NEAR
EXTERN quaternion_matrix:NEAR
EXTERN matrix_invert_with_scale:NEAR
EXTERN concat_transforms:NEAR
EXTERN dag_get_abs_orientation:NEAR
.code
PUBLIC dag_get_parent_world_matrix
dag_get_parent_world_matrix PROC
L0000:
    push ebp
L0001:
    mov ebp, esp
L0003:
    sub esp, 011ch
L0009:
    mov eax, dword ptr [security_cookie]
L000e:
    xor eax, ebp
L0010:
    mov dword ptr [ebp - 4], eax
L0013:
    push ebx
L0014:
    mov ebx, dword ptr [ebp + 8]
L0017:
    push esi
L0018:
    mov eax, 1
L001d:
    push edi
L001e:
    mov esi, ecx
L0020:
    mov dword ptr [ebp - 09ch], ebx
L0026:
    test byte ptr [children_cache_initialized], al
L002c:
    jne short L004e
L002e:
    mov ecx, dword ptr [data_model]
L0034:
    or dword ptr [children_cache_initialized], eax
L003a:
    mov eax, dword ptr [ecx]
L003c:
    mov edx, dword ptr [eax + 0c8h]
L0042:
    push OFFSET children_literal
L0047:
    push OFFSET children_symbol_cache
L004c:
    call edx
L004e:
    push 0
L0050:
    push 0
L0052:
    push ecx
L0053:
    mov ecx, dword ptr [children_symbol_cache]
L0059:
    mov eax, esp
L005b:
    push esi
L005c:
    mov dword ptr [eax], ecx
L005e:
    call find_referring_dag
L0063:
    add esp, 010h
L0066:
    cmp byte ptr [esi + 064h], 0
L006a:
    mov edi, eax
L006c:
    mov dword ptr [ebp - 0a0h], edi
L0072:
    jne near ptr L037c
L0078:
    push OFFSET override_parent_literal
L007d:
    mov ecx, esi
L007f:
    call get_dag_element
L0084:
    test eax, eax
L0086:
    setne al
L0089:
    test al, al
L008b:
    je near ptr L037c
L0091:
    xor bl, bl
L0093:
    mov byte ptr [ebp - 095h], bl
L0099:
    cmp byte ptr [esi + 064h], bl
L009c:
    jne near ptr L0143
L00a2:
    push OFFSET override_parent_literal
L00a7:
    mov ecx, esi
L00a9:
    call get_dag_element
L00ae:
    mov edi, eax
L00b0:
    test edi, edi
L00b2:
    je near ptr L0143
L00b8:
    push OFFSET override_position_literal
L00bd:
    mov ecx, esi
L00bf:
    mov byte ptr [ebp - 095h], bl
L00c5:
    call find_attribute
L00ca:
    test eax, eax
L00cc:
    je short L00d7
L00ce:
    mov ecx, eax
L00d0:
    call attribute_get_bool
L00d5:
    jmp short L00dd
L00d7:
    lea eax, [ebp - 095h]
L00dd:
    mov bl, byte ptr [eax]
L00df:
    push OFFSET override_rotation_literal
L00e4:
    mov ecx, esi
L00e6:
    mov byte ptr [ebp - 095h], 0
L00ed:
    call find_attribute
L00f2:
    test eax, eax
L00f4:
    je short L00ff
L00f6:
    mov ecx, eax
L00f8:
    call attribute_get_bool
L00fd:
    jmp short L0105
L00ff:
    lea eax, [ebp - 095h]
L0105:
    mov al, byte ptr [eax]
L0107:
    mov byte ptr [ebp - 095h], al
L010d:
    test bl, bl
L010f:
    jne short L0119
L0111:
    test al, al
L0113:
    je short L0143
L0115:
    test bl, bl
L0117:
    je short L0145
L0119:
    cmp byte ptr [ebp - 095h], 0
L0120:
    je short L0145
L0122:
    mov edx, dword ptr [ebp - 09ch]
L0128:
    push edx
L0129:
    mov ecx, edi
L012b:
    call dag_get_abs_transform
L0130:
    pop edi
L0131:
    pop esi
L0132:
    pop ebx
L0133:
    mov ecx, dword ptr [ebp - 4]
L0136:
    xor ecx, ebp
L0138:
    call check_cookie
L013d:
    mov esp, ebp
L013f:
    pop ebp
L0140:
    ret 4
L0143:
    xor edi, edi
L0145:
    push OFFSET different_parents_warning
L014a:
    call dword ptr [__imp__Warning]
L0150:
    mov eax, dword ptr [ebp - 0a0h]
L0156:
    add esp, 4
L0159:
    test eax, eax
L015b:
    je short L01a3
L015d:
    mov ecx, dword ptr [data_model]
L0163:
    mov edx, dword ptr [ecx]
L0165:
    mov eax, dword ptr [eax + 06ch]
L0168:
    mov edx, dword ptr [edx + 048h]
L016b:
    push eax
L016c:
    call edx
L016e:
    test eax, eax
L0170:
    je short L017f
L0172:
    lea ecx, [ebp - 034h]
L0175:
    push ecx
L0176:
    mov ecx, eax
L0178:
    call transform_get_matrix
L017d:
    jmp short L018b
L017f:
    lea edx, [ebp - 034h]
L0182:
    push edx
L0183:
    call set_identity_matrix
L0188:
    add esp, 4
L018b:
    mov eax, dword ptr [ebp - 09ch]
L0191:
    push eax
L0192:
    lea ecx, [ebp - 034h]
L0195:
    push ecx
L0196:
    mov ecx, dword ptr [ebp - 0a0h]
L019c:
    call dag_compute_world_transform
L01a1:
    jmp short L01b2
L01a3:
    mov edx, dword ptr [ebp - 09ch]
L01a9:
    push edx
L01aa:
    call set_identity_matrix
L01af:
    add esp, 4
L01b2:
    test bl, bl
L01b4:
    je near ptr L030a
L01ba:
    mov ecx, dword ptr [data_model]
L01c0:
    mov eax, dword ptr [ecx]
L01c2:
    mov edx, dword ptr [esi + 06ch]
L01c5:
    mov eax, dword ptr [eax + 048h]
L01c8:
    push edx
L01c9:
    call eax
L01cb:
    mov esi, eax
L01cd:
    test esi, esi
L01cf:
    je near ptr L03f3
L01d5:
    mov ecx, esi
L01d7:
    call transform_get_position
L01dc:
    movq xmm0, qword ptr [eax]
L01e0:
    movq qword ptr [ebp - 0ach], xmm0
L01e8:
    mov ecx, dword ptr [eax + 8]
L01eb:
    mov dword ptr [ebp - 0a4h], ecx
L01f1:
    mov ecx, esi
L01f3:
    call transform_get_orientation
L01f8:
    movq xmm0, qword ptr [eax]
L01fc:
    mov esi, dword ptr [ebp - 09ch]
L0202:
    movq qword ptr [ebp - 0e0h], xmm0
L020a:
    movq xmm0, qword ptr [eax + 8]
L020f:
    lea edx, [ebp - 0a0h]
L0215:
    push edx
L0216:
    lea eax, [ebp - 011ch]
L021c:
    push eax
L021d:
    lea ecx, [ebp - 0100h]
L0223:
    push ecx
L0224:
    push esi
L0225:
    movq qword ptr [ebp - 0d8h], xmm0
L022d:
    call matrix_angles_with_scale
L0232:
    lea edx, [ebp - 0f0h]
L0238:
    push edx
L0239:
    lea eax, [ebp - 0e0h]
L023f:
    push eax
L0240:
    lea ecx, [ebp - 0100h]
L0246:
    push ecx
L0247:
    call quaternion_mult
L024c:
    add esp, 01ch
L024f:
    lea edx, [ebp - 0c4h]
L0255:
    push edx
L0256:
    mov ecx, edi
L0258:
    call dag_get_abs_position
L025d:
    movss xmm0, dword ptr [ebp - 0ach]
L0265:
    addss xmm0, dword ptr [ebp - 0c4h]
L026d:
    movss dword ptr [ebp - 0d0h], xmm0
L0275:
    movss xmm0, dword ptr [ebp - 0c0h]
L027d:
    addss xmm0, dword ptr [ebp - 0a8h]
L0285:
    lea eax, [ebp - 064h]
L0288:
    push eax
L0289:
    lea ecx, [ebp - 0d0h]
L028f:
    movss dword ptr [ebp - 0cch], xmm0
L0297:
    movss xmm0, dword ptr [ebp - 0a4h]
L029f:
    addss xmm0, dword ptr [ebp - 0bch]
L02a7:
    push ecx
L02a8:
    lea edx, [ebp - 0f0h]
L02ae:
    push edx
L02af:
    movss dword ptr [ebp - 0c8h], xmm0
L02b7:
    call quaternion_matrix
L02bc:
    lea eax, [ebp - 034h]
L02bf:
    push eax
L02c0:
    lea ecx, [ebp - 0ach]
L02c6:
    push ecx
L02c7:
    lea edx, [ebp - 0e0h]
L02cd:
    push edx
L02ce:
    call quaternion_matrix
L02d3:
    lea eax, [ebp - 094h]
L02d9:
    push eax
L02da:
    lea ecx, [ebp - 034h]
L02dd:
    push ecx
L02de:
    call matrix_invert_with_scale
L02e3:
    push esi
L02e4:
    lea edx, [ebp - 094h]
L02ea:
    push edx
L02eb:
    lea eax, [ebp - 064h]
L02ee:
    push eax
L02ef:
    call concat_transforms
L02f4:
    add esp, 02ch
L02f7:
    pop edi
L02f8:
    pop esi
L02f9:
    pop ebx
L02fa:
    mov ecx, dword ptr [ebp - 4]
L02fd:
    xor ecx, ebp
L02ff:
    call check_cookie
L0304:
    mov esp, ebp
L0306:
    pop ebp
L0307:
    ret 4
L030a:
    cmp byte ptr [ebp - 095h], 0
L0311:
    je near ptr L03f3
L0317:
    lea ecx, [ebp - 0110h]
L031d:
    push ecx
L031e:
    mov ecx, edi
L0320:
    call dag_get_abs_orientation
L0325:
    mov eax, dword ptr [ebp - 09ch]
L032b:
    movss xmm0, dword ptr [eax + 0ch]
L0330:
    movss dword ptr [ebp - 0b8h], xmm0
L0338:
    movss xmm0, dword ptr [eax + 01ch]
L033d:
    push eax
L033e:
    movss dword ptr [ebp - 0b4h], xmm0
L0346:
    movss xmm0, dword ptr [eax + 02ch]
L034b:
    lea edx, [ebp - 0b8h]
L0351:
    push edx
L0352:
    lea eax, [ebp - 0110h]
L0358:
    push eax
L0359:
    movss dword ptr [ebp - 0b0h], xmm0
L0361:
    call quaternion_matrix
L0366:
    add esp, 0ch
L0369:
    pop edi
L036a:
    pop esi
L036b:
    pop ebx
L036c:
    mov ecx, dword ptr [ebp - 4]
L036f:
    xor ecx, ebp
L0371:
    call check_cookie
L0376:
    mov esp, ebp
L0378:
    pop ebp
L0379:
    ret 4
L037c:
    test edi, edi
L037e:
    je short L03ea
L0380:
    mov ecx, dword ptr [data_model]
L0386:
    mov edx, dword ptr [ecx]
L0388:
    mov eax, dword ptr [edi + 06ch]
L038b:
    mov edx, dword ptr [edx + 048h]
L038e:
    push eax
L038f:
    call edx
L0391:
    test eax, eax
L0393:
    je short L03bf
L0395:
    lea ecx, [ebp - 034h]
L0398:
    push ecx
L0399:
    mov ecx, eax
L039b:
    call transform_get_matrix
L03a0:
    push ebx
L03a1:
    lea eax, [ebp - 034h]
L03a4:
    push eax
L03a5:
    mov ecx, edi
L03a7:
    call dag_compute_world_transform
L03ac:
    pop edi
L03ad:
    pop esi
L03ae:
    pop ebx
L03af:
    mov ecx, dword ptr [ebp - 4]
L03b2:
    xor ecx, ebp
L03b4:
    call check_cookie
L03b9:
    mov esp, ebp
L03bb:
    pop ebp
L03bc:
    ret 4
L03bf:
    lea edx, [ebp - 034h]
L03c2:
    push edx
L03c3:
    call set_identity_matrix
L03c8:
    add esp, 4
L03cb:
    push ebx
L03cc:
    lea eax, [ebp - 034h]
L03cf:
    push eax
L03d0:
    mov ecx, edi
L03d2:
    call dag_compute_world_transform
L03d7:
    pop edi
L03d8:
    pop esi
L03d9:
    pop ebx
L03da:
    mov ecx, dword ptr [ebp - 4]
L03dd:
    xor ecx, ebp
L03df:
    call check_cookie
L03e4:
    mov esp, ebp
L03e6:
    pop ebp
L03e7:
    ret 4
L03ea:
    push ebx
L03eb:
    call set_identity_matrix
L03f0:
    add esp, 4
L03f3:
    mov ecx, dword ptr [ebp - 4]
L03f6:
    pop edi
L03f7:
    pop esi
L03f8:
    xor ecx, ebp
L03fa:
    pop ebx
L03fb:
    call check_cookie
L0400:
    mov esp, ebp
L0402:
    pop ebp
L0403:
    ret 4
dag_get_parent_world_matrix ENDP
END

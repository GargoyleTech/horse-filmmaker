; CDmVariant::Set: destroy the previous representation on type change,
; construct the new representation, then copy the typed value.
; External helpers are bound by independently checked symbols.
.686p
.xmm
.model flat
EXTERN destroy_binary_array:NEAR
EXTERN assign_time_array:NEAR
EXTERN assign_float_array:NEAR
EXTERN destroy_binary:NEAR
EXTERN assign_string_array:NEAR
EXTERN assign_bool_array:NEAR
EXTERN assign_color_array:NEAR
EXTERN assign_vector2_array:NEAR
EXTERN assign_vector4_array:NEAR
EXTERN assign_vector3_array:NEAR
EXTERN assign_quaternion_array:NEAR
EXTERN assign_matrix_array:NEAR
EXTERN assign_binary_array:NEAR
EXTERN construct_value:NEAR
EXTERN assign_integer_array:NEAR
EXTERN assign_matrix:NEAR
EXTERN assign_binary:NEAR
EXTERN destroy_array:NEAR
.code
PUBLIC variant_set_exact
variant_set_exact PROC
L000:
    push ebp
L001:
    mov ebp, esp
L003:
    push esi
L004:
    mov esi, ecx
L006:
    mov eax, dword ptr [esi]
L008:
    push edi
L009:
    mov edi, dword ptr [ebp + 8]
L00C:
    cmp edi, eax
L00E:
    je near ptr L0D3
L014:
    dec eax
L015:
    cmp eax, 01bh
L018:
    ja near ptr L0CA
L01E:
    movzx eax, byte ptr [eax + destroy_case_map]
L025:
    jmp dword ptr [eax*4 + destroy_jump_table]
L02C:
    lea eax, [esi + 4]
L02F:
    push eax
L030:
    call destroy_binary
L035:
    add esp, 4
L038:
    jmp near ptr L0CA
L03D:
    lea ecx, [esi + 4]
L040:
    call destroy_array
L045:
    jmp near ptr L0CA
L04A:
    lea ecx, [esi + 4]
L04D:
    call destroy_array
L052:
    jmp short L0CA
L054:
    lea ecx, [esi + 4]
L057:
    call destroy_array
L05C:
    jmp short L0CA
L05E:
    lea ecx, [esi + 4]
L061:
    call destroy_array
L066:
    jmp short L0CA
L068:
    lea ecx, [esi + 4]
L06B:
    call destroy_array
L070:
    jmp short L0CA
L072:
    lea ecx, [esi + 4]
L075:
    call destroy_array
L07A:
    jmp short L0CA
L07C:
    lea ecx, [esi + 4]
L07F:
    call destroy_array
L084:
    jmp short L0CA
L086:
    lea ecx, [esi + 4]
L089:
    call destroy_array
L08E:
    jmp short L0CA
L090:
    lea ecx, [esi + 4]
L093:
    call destroy_array
L098:
    jmp short L0CA
L09A:
    lea ecx, [esi + 4]
L09D:
    call destroy_array
L0A2:
    jmp short L0CA
L0A4:
    lea ecx, [esi + 4]
L0A7:
    call destroy_array
L0AC:
    jmp short L0CA
L0AE:
    lea ecx, [esi + 4]
L0B1:
    call destroy_binary_array
L0B6:
    jmp short L0CA
L0B8:
    lea ecx, [esi + 4]
L0BB:
    call destroy_array
L0C0:
    jmp short L0CA
L0C2:
    lea ecx, [esi + 4]
L0C5:
    call destroy_array
L0CA:
    mov ecx, esi
L0CC:
    mov dword ptr [esi], edi
L0CE:
    call construct_value
L0D3:
    mov eax, dword ptr [esi]
L0D5:
    dec eax
L0D6:
    cmp eax, 01bh
L0D9:
    ja near ptr L2B0
L0DF:
    jmp dword ptr [eax*4 + copy_jump_table]
L0E6:
    mov ecx, dword ptr [ebp + 0ch]
L0E9:
    mov edx, dword ptr [ecx]
L0EB:
    pop edi
L0EC:
    mov dword ptr [esi + 4], edx
L0EF:
    pop esi
L0F0:
    pop ebp
L0F1:
    ret 8
L0F4:
    mov eax, dword ptr [ebp + 0ch]
L0F7:
    fld dword ptr [eax]
L0F9:
    pop edi
L0FA:
    fstp dword ptr [esi + 4]
L0FD:
    pop esi
L0FE:
    pop ebp
L0FF:
    ret 8
L102:
    mov ecx, dword ptr [ebp + 0ch]
L105:
    mov dl, byte ptr [ecx]
L107:
    pop edi
L108:
    mov byte ptr [esi + 4], dl
L10B:
    pop esi
L10C:
    pop ebp
L10D:
    ret 8
L110:
    mov eax, dword ptr [ebp + 0ch]
L113:
    mov ecx, dword ptr [eax]
L115:
    pop edi
L116:
    mov dword ptr [esi + 4], ecx
L119:
    pop esi
L11A:
    pop ebp
L11B:
    ret 8
L11E:
    mov eax, dword ptr [ebp + 0ch]
L121:
    fld dword ptr [eax]
L123:
    pop edi
L124:
    fstp dword ptr [esi + 4]
L127:
    fld dword ptr [eax + 4]
L12A:
    fstp dword ptr [esi + 8]
L12D:
    pop esi
L12E:
    pop ebp
L12F:
    ret 8
L132:
    mov eax, dword ptr [ebp + 0ch]
L135:
    fld dword ptr [eax]
L137:
    pop edi
L138:
    fstp dword ptr [esi + 4]
L13B:
    fld dword ptr [eax + 4]
L13E:
    fstp dword ptr [esi + 8]
L141:
    fld dword ptr [eax + 8]
L144:
    fstp dword ptr [esi + 0ch]
L147:
    pop esi
L148:
    pop ebp
L149:
    ret 8
L14C:
    mov eax, dword ptr [ebp + 0ch]
L14F:
    fld dword ptr [eax]
L151:
    pop edi
L152:
    fstp dword ptr [esi + 4]
L155:
    fld dword ptr [eax + 4]
L158:
    fstp dword ptr [esi + 8]
L15B:
    fld dword ptr [eax + 8]
L15E:
    fstp dword ptr [esi + 0ch]
L161:
    fld dword ptr [eax + 0ch]
L164:
    fstp dword ptr [esi + 010h]
L167:
    pop esi
L168:
    pop ebp
L169:
    ret 8
L16C:
    mov eax, dword ptr [ebp + 0ch]
L16F:
    movq xmm0, qword ptr [eax]
L173:
    movq qword ptr [esi + 4], xmm0
L178:
    movq xmm0, qword ptr [eax + 8]
L17D:
    pop edi
L17E:
    movq qword ptr [esi + 0ch], xmm0
L183:
    pop esi
L184:
    pop ebp
L185:
    ret 8
L188:
    mov edx, dword ptr [ebp + 0ch]
L18B:
    lea ecx, [esi + 4]
L18E:
    push edx
L18F:
    call assign_matrix
L194:
    pop edi
L195:
    pop esi
L196:
    pop ebp
L197:
    ret 8
L19A:
    mov edx, dword ptr [ebp + 0ch]
L19D:
    lea ecx, [esi + 4]
L1A0:
    push edx
L1A1:
    call assign_binary
L1A6:
    pop edi
L1A7:
    pop esi
L1A8:
    pop ebp
L1A9:
    ret 8
L1AC:
    mov edx, dword ptr [ebp + 0ch]
L1AF:
    mov eax, dword ptr [edx]
L1B1:
    pop edi
L1B2:
    mov dword ptr [esi + 4], eax
L1B5:
    pop esi
L1B6:
    pop ebp
L1B7:
    ret 8
L1BA:
    mov edx, dword ptr [ebp + 0ch]
L1BD:
    lea ecx, [esi + 4]
L1C0:
    push edx
L1C1:
    call assign_integer_array
L1C6:
    pop edi
L1C7:
    pop esi
L1C8:
    pop ebp
L1C9:
    ret 8
L1CC:
    mov eax, dword ptr [ebp + 0ch]
L1CF:
    lea ecx, [esi + 4]
L1D2:
    push eax
L1D3:
    call assign_float_array
L1D8:
    pop edi
L1D9:
    pop esi
L1DA:
    pop ebp
L1DB:
    ret 8
L1DE:
    mov edx, dword ptr [ebp + 0ch]
L1E1:
    lea ecx, [esi + 4]
L1E4:
    push edx
L1E5:
    call assign_bool_array
L1EA:
    pop edi
L1EB:
    pop esi
L1EC:
    pop ebp
L1ED:
    ret 8
L1F0:
    mov eax, dword ptr [ebp + 0ch]
L1F3:
    lea ecx, [esi + 4]
L1F6:
    push eax
L1F7:
    call assign_color_array
L1FC:
    pop edi
L1FD:
    pop esi
L1FE:
    pop ebp
L1FF:
    ret 8
L202:
    mov edx, dword ptr [ebp + 0ch]
L205:
    lea ecx, [esi + 4]
L208:
    push edx
L209:
    call assign_vector2_array
L20E:
    pop edi
L20F:
    pop esi
L210:
    pop ebp
L211:
    ret 8
L214:
    mov eax, dword ptr [ebp + 0ch]
L217:
    lea ecx, [esi + 4]
L21A:
    push eax
L21B:
    call assign_vector3_array
L220:
    pop edi
L221:
    pop esi
L222:
    pop ebp
L223:
    ret 8
L226:
    mov edx, dword ptr [ebp + 0ch]
L229:
    lea ecx, [esi + 4]
L22C:
    push edx
L22D:
    call assign_vector4_array
L232:
    pop edi
L233:
    pop esi
L234:
    pop ebp
L235:
    ret 8
L238:
    mov eax, dword ptr [ebp + 0ch]
L23B:
    lea ecx, [esi + 4]
L23E:
    push eax
L23F:
    call assign_vector3_array
L244:
    pop edi
L245:
    pop esi
L246:
    pop ebp
L247:
    ret 8
L24A:
    mov edx, dword ptr [ebp + 0ch]
L24D:
    lea ecx, [esi + 4]
L250:
    push edx
L251:
    call assign_quaternion_array
L256:
    pop edi
L257:
    pop esi
L258:
    pop ebp
L259:
    ret 8
L25C:
    mov eax, dword ptr [ebp + 0ch]
L25F:
    lea ecx, [esi + 4]
L262:
    push eax
L263:
    call assign_matrix_array
L268:
    pop edi
L269:
    pop esi
L26A:
    pop ebp
L26B:
    ret 8
L26E:
    mov edx, dword ptr [ebp + 0ch]
L271:
    lea ecx, [esi + 4]
L274:
    push edx
L275:
    call assign_string_array
L27A:
    pop edi
L27B:
    pop esi
L27C:
    pop ebp
L27D:
    ret 8
L280:
    mov eax, dword ptr [ebp + 0ch]
L283:
    lea ecx, [esi + 4]
L286:
    push eax
L287:
    call assign_binary_array
L28C:
    pop edi
L28D:
    pop esi
L28E:
    pop ebp
L28F:
    ret 8
L292:
    mov edx, dword ptr [ebp + 0ch]
L295:
    lea ecx, [esi + 4]
L298:
    push edx
L299:
    call assign_time_array
L29E:
    pop edi
L29F:
    pop esi
L2A0:
    pop ebp
L2A1:
    ret 8
L2A4:
    mov eax, dword ptr [ebp + 0ch]
L2A7:
    lea ecx, [esi + 4]
L2AA:
    push eax
L2AB:
    call assign_integer_array
L2B0:
    pop edi
L2B1:
    pop esi
L2B2:
    pop ebp
L2B3:
    ret 8
L2B6:
    mov edi, edi
destroy_jump_table LABEL DWORD
    DD L0CA
    DD L02C
    DD L0C2
    DD L03D
    DD L04A
    DD L054
    DD L0A4
    DD L0AE
    DD L0B8
    DD L05E
    DD L068
    DD L072
    DD L07C
    DD L086
    DD L090
    DD L09A
destroy_case_map LABEL BYTE
    DB 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0
    DB 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
copy_jump_table LABEL DWORD
    DD L1AC
    DD L0E6
    DD L0F4
    DD L102
    DD L110
    DD L19A
    DD L110
    DD L110
    DD L11E
    DD L132
    DD L14C
    DD L132
    DD L16C
    DD L188
    DD L2A4
    DD L1BA
    DD L1CC
    DD L1DE
    DD L26E
    DD L280
    DD L292
    DD L1F0
    DD L202
    DD L214
    DD L226
    DD L238
    DD L24A
    DD L25C
variant_set_exact ENDP
END

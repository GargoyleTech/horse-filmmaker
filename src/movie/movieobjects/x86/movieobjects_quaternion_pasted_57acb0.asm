.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_2bdbd0:NEAR
EXTERN fn_2e46c0:NEAR
EXTERN fn_499870:NEAR
EXTERN fn_49dd00:NEAR
EXTERN helper_time_splice:NEAR
EXTERN helper_quat_splice:NEAR
EXTERN helper_quat_resample:NEAR
EXTERN fn_5166e0:NEAR
EXTERN fn_5518e0:NEAR
EXTERN fn_974fe0:NEAR
EXTERN fn_97b780:NEAR
EXTERN fn_a38ec0:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC quaternion_pasted
quaternion_pasted PROC
L57acb0:
    push ebp
L57acb1:
    mov ebp, esp
L57acb3:
    sub esp, 09ch
L57acb9:
    push ebx
L57acba:
    push esi
L57acbb:
    mov esi, ecx
L57acbd:
    mov eax, dword ptr [esi + 074h]
L57acc0:
    xor ebx, ebx
L57acc2:
    mov dword ptr [ebp - 8], esi
L57acc5:
    mov dword ptr [ebp - 044h], eax
L57acc8:
    cmp eax, ebx
L57acca:
    je near ptr L57af8a
L57acd0:
    mov eax, dword ptr [ebp + 0ch]
L57acd3:
    push edi
L57acd4:
    mov edi, dword ptr [eax + 0ch]
L57acd7:
    mov dword ptr [ebp - 028h], edi
L57acda:
    cmp edi, ebx
L57acdc:
    je near ptr L57af89
L57ace2:
    mov ecx, dword ptr [__imp__g_pMemAlloc]
L57ace8:
    mov ecx, dword ptr [ecx]
L57acea:
    mov edx, dword ptr [ecx]
L57acec:
    mov edx, dword ptr [edx + 4]
L57acef:
    lea eax, [edi*4]
L57acf6:
    push eax
L57acf7:
    mov dword ptr [ebp - 038h], edi
L57acfa:
    mov dword ptr [ebp - 034h], ebx
L57acfd:
    call edx
L57acff:
    mov dword ptr [ebp - 03ch], eax
L57ad02:
    mov dword ptr [ebp - 02ch], eax
L57ad05:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L57ad0a:
    mov ecx, dword ptr [eax]
L57ad0c:
    mov edx, dword ptr [ecx]
L57ad0e:
    mov eax, dword ptr [edx + 4]
L57ad11:
    mov dword ptr [ebp - 058h], edi
L57ad14:
    shl edi, 4
L57ad17:
    push edi
L57ad18:
    mov dword ptr [ebp - 030h], ebx
L57ad1b:
    mov dword ptr [ebp - 054h], ebx
L57ad1e:
    call eax
L57ad20:
    mov ecx, dword ptr [ebp + 8]
L57ad23:
    mov edx, dword ptr [ecx]
L57ad25:
    push edx
L57ad26:
    mov ecx, esi
L57ad28:
    mov dword ptr [ebp - 05ch], eax
L57ad2b:
    mov dword ptr [ebp - 050h], ebx
L57ad2e:
    mov dword ptr [ebp - 04ch], eax
L57ad31:
    call fn_5166e0
L57ad36:
    mov ecx, dword ptr [ebp + 8]
L57ad39:
    mov edi, eax
L57ad3b:
    mov dword ptr [ebp - 0ch], eax
L57ad3e:
    test edi, edi
L57ad40:
    js short L57ad4c
L57ad42:
    mov eax, dword ptr [esi + 068h]
L57ad45:
    mov edx, dword ptr [eax + edi*4]
L57ad48:
    cmp edx, dword ptr [ecx]
L57ad4a:
    jge short L57ad50
L57ad4c:
    inc edi
L57ad4d:
    mov dword ptr [ebp - 0ch], edi
L57ad50:
    xor edx, edx
L57ad52:
    mov eax, edi
L57ad54:
    shl eax, 4
L57ad57:
    mov dword ptr [ebp - 014h], edi
L57ad5a:
    mov dword ptr [ebp - 4], edx
L57ad5d:
    mov dword ptr [ebp - 020h], edx
L57ad60:
    mov dword ptr [ebp - 01ch], eax
L57ad63:
    jmp short L57ad70
L57ad65:
    mov esi, dword ptr [ebp - 8]
L57ad68:
    mov edi, dword ptr [ebp - 0ch]
L57ad6b:
    jmp short L57ad70
L57ad6d:
    db 08dh,049h,0 ; alignment nop
L57ad70:
    mov eax, dword ptr [ebp - 014h]
L57ad73:
    cmp eax, dword ptr [ebp - 044h]
L57ad76:
    jl short L57ad9f
L57ad78:
    cmp edx, dword ptr [ebp - 028h]
L57ad7b:
    jge near ptr L57af3a
L57ad81:
    mov dword ptr [ebp - 040h], 07fffffffh
L57ad88:
    lea eax, [ebp - 040h]
L57ad8b:
    mov edi, dword ptr [eax]
L57ad8d:
    mov dword ptr [ebp - 010h], edi
L57ad90:
    cmp edx, dword ptr [ebp - 028h]
L57ad93:
    jge short L57ada7
L57ad95:
    mov eax, dword ptr [ebp + 0ch]
L57ad98:
    mov eax, dword ptr [eax]
L57ad9a:
    lea eax, [eax + edx*4]
L57ad9d:
    jmp short L57adb1
L57ad9f:
    mov esi, dword ptr [esi + 068h]
L57ada2:
    lea eax, [esi + eax*4]
L57ada5:
    jmp short L57ad8b
L57ada7:
    mov dword ptr [ebp - 048h], 07fffffffh
L57adae:
    lea eax, [ebp - 048h]
L57adb1:
    mov esi, dword ptr [eax]
L57adb3:
    mov dword ptr [ebp - 024h], esi
L57adb6:
    lea eax, [ebp - 010h]
L57adb9:
    cmp edi, esi
L57adbb:
    jl short L57adc0
L57adbd:
    lea eax, [ebp - 024h]
L57adc0:
    mov edi, dword ptr [eax]
L57adc2:
    cmp edi, dword ptr [ecx]
L57adc4:
    jl near ptr L57af14
L57adca:
    cmp edi, dword ptr [ecx + 0ch]
L57adcd:
    jg near ptr L57af37
L57add3:
    movss xmm0, dword ptr [ebp + 014h]
L57add8:
    movss dword ptr [ebp - 018h], xmm0
L57addd:
    cmp edi, dword ptr [ecx + 4]
L57ade0:
    jge short L57ade9
L57ade2:
    mov edx, dword ptr [ecx + 4]
L57ade5:
    mov eax, dword ptr [ecx]
L57ade7:
    jmp short L57adf4
L57ade9:
    cmp edi, dword ptr [ecx + 8]
L57adec:
    jle short L57ae0a
L57adee:
    mov edx, dword ptr [ecx + 8]
L57adf1:
    mov eax, dword ptr [ecx + 0ch]
L57adf4:
    push 0
L57adf6:
    push edx
L57adf7:
    push eax
L57adf8:
    push edi
L57adf9:
    call fn_97b780
L57adfe:
    fmul dword ptr [ebp + 014h]
L57ae01:
    mov edx, dword ptr [ebp - 4]
L57ae04:
    add esp, 010h
L57ae07:
    fstp dword ptr [ebp - 018h]
L57ae0a:
    mov ecx, dword ptr [ebp - 8]
L57ae0d:
    cmp dword ptr [ebp - 010h], esi
L57ae10:
    jg short L57ae1d
L57ae12:
    mov eax, dword ptr [ecx + 098h]
L57ae18:
    add eax, dword ptr [ebp - 01ch]
L57ae1b:
    jmp short L57ae26
L57ae1d:
    push edi
L57ae1e:
    call fn_5518e0
L57ae23:
    mov edx, dword ptr [ebp - 4]
L57ae26:
    movq xmm0, qword ptr [eax]
L57ae2a:
    movq qword ptr [ebp - 07ch], xmm0
L57ae2f:
    movq xmm0, qword ptr [eax + 8]
L57ae34:
    movq qword ptr [ebp - 074h], xmm0
L57ae39:
    cmp esi, dword ptr [ebp - 010h]
L57ae3c:
    jg short L57ae48
L57ae3e:
    mov edx, dword ptr [ebp + 010h]
L57ae41:
    mov eax, dword ptr [edx]
L57ae43:
    add eax, dword ptr [ebp - 020h]
L57ae46:
    jmp short L57ae63
L57ae48:
    mov eax, dword ptr [ebp + 010h]
L57ae4b:
    mov ecx, dword ptr [ebp + 0ch]
L57ae4e:
    push eax
L57ae4f:
    push ecx
L57ae50:
    push edx
L57ae51:
    dec edx
L57ae52:
    push edx
L57ae53:
    lea edx, [ebp - 09ch]
L57ae59:
    push edi
L57ae5a:
    push edx
L57ae5b:
    call helper_quat_resample
L57ae60:
    add esp, 018h
L57ae63:
    movq xmm0, qword ptr [eax]
L57ae67:
    movq qword ptr [ebp - 06ch], xmm0
L57ae6c:
    movq xmm0, qword ptr [eax + 8]
L57ae71:
    lea eax, [ebp - 08ch]
L57ae77:
    push eax
L57ae78:
    push ecx
L57ae79:
    movq qword ptr [ebp - 064h], xmm0
L57ae7e:
    movss xmm0, dword ptr [ebp - 018h]
L57ae83:
    movss dword ptr [esp], xmm0
L57ae88:
    lea ecx, [ebp - 06ch]
L57ae8b:
    push ecx
L57ae8c:
    lea edx, [ebp - 07ch]
L57ae8f:
    push edx
L57ae90:
    call fn_49dd00
L57ae95:
    lea eax, [ebp - 08ch]
L57ae9b:
    push eax
L57ae9c:
    call fn_499870
L57aea1:
    fstp st(0)
L57aea3:
    mov eax, dword ptr [ebp - 038h]
L57aea6:
    lea ecx, [ebx + 1]
L57aea9:
    add esp, 014h
L57aeac:
    mov esi, ebx
L57aeae:
    cmp ecx, eax
L57aeb0:
    jle short L57aec1
L57aeb2:
    sub ebx, eax
L57aeb4:
    inc ebx
L57aeb5:
    push ebx
L57aeb6:
    lea ecx, [ebp - 03ch]
L57aeb9:
    call fn_2bdbd0
L57aebe:
    mov ebx, dword ptr [ebp - 030h]
L57aec1:
    mov ecx, dword ptr [ebp - 03ch]
L57aec4:
    inc ebx
L57aec5:
    mov eax, ebx
L57aec7:
    sub eax, esi
L57aec9:
    dec eax
L57aeca:
    mov dword ptr [ebp - 030h], ebx
L57aecd:
    mov dword ptr [ebp - 02ch], ecx
L57aed0:
    test eax, eax
L57aed2:
    jle short L57aeef
L57aed4:
    lea edx, [eax*4]
L57aedb:
    lea ecx, [ecx + esi*4]
L57aede:
    push edx
L57aedf:
    push ecx
L57aee0:
    add ecx, 4
L57aee3:
    push ecx
L57aee4:
    call fn_974fe0
L57aee9:
    mov ecx, dword ptr [ebp - 03ch]
L57aeec:
    add esp, 0ch
L57aeef:
    lea eax, [ecx + esi*4]
L57aef2:
    test eax, eax
L57aef4:
    je short L57aef8
L57aef6:
    mov dword ptr [eax], edi
L57aef8:
    mov ecx, dword ptr [ebp - 050h]
L57aefb:
    lea eax, [ebp - 08ch]
L57af01:
    push eax
L57af02:
    push ecx
L57af03:
    lea ecx, [ebp - 05ch]
L57af06:
    call fn_2e46c0
L57af0b:
    mov esi, dword ptr [ebp - 024h]
L57af0e:
    mov edx, dword ptr [ebp - 4]
L57af11:
    mov ecx, dword ptr [ebp + 8]
L57af14:
    mov eax, dword ptr [ebp - 010h]
L57af17:
    cmp esi, eax
L57af19:
    jl short L57af2a
L57af1b:
    inc dword ptr [ebp - 014h]
L57af1e:
    add dword ptr [ebp - 01ch], 010h
L57af22:
    cmp esi, eax
L57af24:
    jg near ptr L57ad65
L57af2a:
    inc edx
L57af2b:
    add dword ptr [ebp - 020h], 010h
L57af2f:
    mov dword ptr [ebp - 4], edx
L57af32:
    jmp near ptr L57ad65
L57af37:
    mov edi, dword ptr [ebp - 0ch]
L57af3a:
    mov eax, dword ptr [ebp - 014h]
L57af3d:
    dec eax
L57af3e:
    xor edx, edx
L57af40:
    test eax, eax
L57af42:
    setle dl
L57af45:
    push ebx
L57af46:
    mov ebx, dword ptr [ebp - 8]
L57af49:
    lea ecx, [ebx + 068h]
L57af4c:
    lea esi, [edx - 1]
L57af4f:
    and esi, eax
L57af51:
    mov eax, dword ptr [ebp - 03ch]
L57af54:
    push eax
L57af55:
    sub esi, edi
L57af57:
    inc esi
L57af58:
    push esi
L57af59:
    push edi
L57af5a:
    push ecx
L57af5b:
    call helper_time_splice
L57af60:
    mov edx, dword ptr [ebp - 050h]
L57af63:
    mov eax, dword ptr [ebp - 05ch]
L57af66:
    push edx
L57af67:
    push eax
L57af68:
    push esi
L57af69:
    push edi
L57af6a:
    add ebx, 098h
L57af70:
    push ebx
L57af71:
    call helper_quat_splice
L57af76:
    add esp, 028h
L57af79:
    lea ecx, [ebp - 05ch]
L57af7c:
    call fn_a38ec0
L57af81:
    lea ecx, [ebp - 03ch]
L57af84:
    call fn_a38ec0
L57af89:
    pop edi
L57af8a:
    pop esi
L57af8b:
    pop ebx
L57af8c:
    mov esp, ebp
L57af8e:
    pop ebp
L57af8f:
    ret 014h
quaternion_pasted ENDP
END

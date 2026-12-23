.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN ext_0 :NEAR
EXTERN ext_1 :NEAR
EXTERN ext_2 :NEAR
EXTERN ext_3 :NEAR
EXTERN ext_4 :NEAR
EXTERN ext_5 :NEAR
EXTERN ext_6 :NEAR
.code
PUBLIC vector_get_keys_range
vector_get_keys_range PROC
L10578C20:
    push ebp
L10578C21:
    mov ebp, esp
L10578C23:
    push ecx
L10578C24:
    push ebx
L10578C25:
    push esi
L10578C26:
    mov esi, dword ptr [ebp + 010h]
L10578C29:
    xor eax, eax
L10578C2B:
    push edi
L10578C2C:
    mov edi, dword ptr [ebp + 014h]
L10578C2F:
    mov dword ptr [esi + 0ch], eax
L10578C32:
    mov ebx, ecx
L10578C34:
    mov dword ptr [edi + 0ch], eax
L10578C37:
    cmp dword ptr [ebx + 074h], eax
L10578C3A:
    je near ptr L10578E28
L10578C40:
    mov edx, dword ptr [ebp + 0ch]
L10578C43:
    lea eax, [ebp + 010h]
L10578C46:
    push eax
L10578C47:
    mov eax, dword ptr [ebp + 8]
L10578C4A:
    lea ecx, [ebp - 4]
L10578C4D:
    push ecx
L10578C4E:
    push edx
L10578C4F:
    push eax
L10578C50:
    mov ecx, ebx
L10578C52:
    call ext_0
L10578C57:
    cmp byte ptr [ebp + 018h], 0
L10578C5B:
    je near ptr L10578CE2
L10578C61:
    mov eax, dword ptr [ebp + 8]
L10578C64:
    cmp eax, 080000001h
L10578C69:
    je short L10578CE2
L10578C6B:
    cmp dword ptr [ebp + 010h], 0
L10578C6F:
    je short L10578C7C
L10578C71:
    mov ecx, dword ptr [ebx + 068h]
L10578C74:
    mov edx, dword ptr [ebp - 4]
L10578C77:
    cmp eax, dword ptr [ecx + edx*4]
L10578C7A:
    jge short L10578CE2
L10578C7C:
    push eax
L10578C7D:
    mov ecx, ebx
L10578C7F:
    call ext_1
L10578C84:
    push eax
L10578C85:
    mov eax, dword ptr [edi + 0ch]
L10578C88:
    push eax
L10578C89:
    mov ecx, edi
L10578C8B:
    call ext_2
L10578C90:
    mov edi, dword ptr [esi + 0ch]
L10578C93:
    mov eax, dword ptr [esi + 4]
L10578C96:
    lea ecx, [edi + 1]
L10578C99:
    cmp ecx, eax
L10578C9B:
    jle short L10578CAA
L10578C9D:
    mov edx, edi
L10578C9F:
    sub edx, eax
L10578CA1:
    inc edx
L10578CA2:
    push edx
L10578CA3:
    mov ecx, esi
L10578CA5:
    call ext_3
L10578CAA:
    inc dword ptr [esi + 0ch]
L10578CAD:
    mov eax, dword ptr [esi + 0ch]
L10578CB0:
    mov ecx, dword ptr [esi]
L10578CB2:
    sub eax, edi
L10578CB4:
    dec eax
L10578CB5:
    mov dword ptr [esi + 010h], ecx
L10578CB8:
    test eax, eax
L10578CBA:
    jle short L10578CD1
L10578CBC:
    add eax, eax
L10578CBE:
    add eax, eax
L10578CC0:
    lea ecx, [ecx + edi*4]
L10578CC3:
    push eax
L10578CC4:
    push ecx
L10578CC5:
    add ecx, 4
L10578CC8:
    push ecx
L10578CC9:
    call ext_4
L10578CCE:
    add esp, 0ch
L10578CD1:
    mov ecx, dword ptr [esi]
L10578CD3:
    lea edi, [ecx + edi*4]
L10578CD6:
    test edi, edi
L10578CD8:
    je short L10578CDF
L10578CDA:
    mov edx, dword ptr [ebp + 8]
L10578CDD:
    mov dword ptr [edi], edx
L10578CDF:
    mov edi, dword ptr [ebp + 014h]
L10578CE2:
    mov eax, dword ptr [ebp - 4]
L10578CE5:
    mov ecx, dword ptr [ebx + 098h]
L10578CEB:
    lea eax, [eax + eax*2]
L10578CEE:
    lea edx, [ecx + eax*4]
L10578CF1:
    mov eax, dword ptr [ebp + 010h]
L10578CF4:
    mov ecx, dword ptr [edi + 0ch]
L10578CF7:
    push edx
L10578CF8:
    push eax
L10578CF9:
    push ecx
L10578CFA:
    mov ecx, edi
L10578CFC:
    call ext_5
L10578D01:
    mov edx, dword ptr [ebx + 068h]
L10578D04:
    mov eax, dword ptr [ebp - 4]
L10578D07:
    lea ecx, [edx + eax*4]
L10578D0A:
    mov edx, dword ptr [ebp + 010h]
L10578D0D:
    mov eax, dword ptr [esi + 0ch]
L10578D10:
    push ecx
L10578D11:
    push edx
L10578D12:
    push eax
L10578D13:
    mov ecx, esi
L10578D15:
    call ext_6
L10578D1A:
    cmp byte ptr [ebp + 018h], 0
L10578D1E:
    je near ptr L10578E28
L10578D24:
    mov eax, dword ptr [ebp + 0ch]
L10578D27:
    cmp eax, 07fffffffh
L10578D2C:
    je short L10578DAC
L10578D2E:
    mov ecx, dword ptr [ebp + 010h]
L10578D31:
    test ecx, ecx
L10578D33:
    je short L10578D43
L10578D35:
    mov edx, dword ptr [ebp - 4]
L10578D38:
    add edx, ecx
L10578D3A:
    mov ecx, dword ptr [ebx + 068h]
L10578D3D:
    cmp eax, dword ptr [ecx + edx*4 - 4]
L10578D41:
    jle short L10578DAC
L10578D43:
    push eax
L10578D44:
    mov ecx, ebx
L10578D46:
    call ext_1
L10578D4B:
    mov edx, dword ptr [edi + 0ch]
L10578D4E:
    push eax
L10578D4F:
    push edx
L10578D50:
    mov ecx, edi
L10578D52:
    call ext_2
L10578D57:
    mov edi, dword ptr [esi + 0ch]
L10578D5A:
    mov eax, dword ptr [esi + 4]
L10578D5D:
    lea ecx, [edi + 1]
L10578D60:
    cmp ecx, eax
L10578D62:
    jle short L10578D71
L10578D64:
    mov edx, edi
L10578D66:
    sub edx, eax
L10578D68:
    inc edx
L10578D69:
    push edx
L10578D6A:
    mov ecx, esi
L10578D6C:
    call ext_3
L10578D71:
    inc dword ptr [esi + 0ch]
L10578D74:
    mov eax, dword ptr [esi + 0ch]
L10578D77:
    mov ecx, dword ptr [esi]
L10578D79:
    sub eax, edi
L10578D7B:
    dec eax
L10578D7C:
    mov dword ptr [esi + 010h], ecx
L10578D7F:
    test eax, eax
L10578D81:
    jle short L10578D98
L10578D83:
    add eax, eax
L10578D85:
    add eax, eax
L10578D87:
    lea ecx, [ecx + edi*4]
L10578D8A:
    push eax
L10578D8B:
    push ecx
L10578D8C:
    add ecx, 4
L10578D8F:
    push ecx
L10578D90:
    call ext_4
L10578D95:
    add esp, 0ch
L10578D98:
    mov ecx, dword ptr [esi]
L10578D9A:
    lea edi, [ecx + edi*4]
L10578D9D:
    test edi, edi
L10578D9F:
    je short L10578DA6
L10578DA1:
    mov edx, dword ptr [ebp + 0ch]
L10578DA4:
    mov dword ptr [edi], edx
L10578DA6:
    mov edi, dword ptr [ebp + 014h]
L10578DA9:
    mov eax, dword ptr [ebp + 0ch]
L10578DAC:
    cmp dword ptr [ebp + 010h], 0
L10578DB0:
    jne short L10578E28
L10578DB2:
    cmp dword ptr [ebp + 8], 080000001h
L10578DB9:
    jne short L10578E28
L10578DBB:
    cmp eax, 07fffffffh
L10578DC0:
    jne short L10578E28
L10578DC2:
    xor eax, eax
L10578DC4:
    push eax
L10578DC5:
    mov ecx, ebx
L10578DC7:
    call ext_1
L10578DCC:
    push eax
L10578DCD:
    mov eax, dword ptr [edi + 0ch]
L10578DD0:
    push eax
L10578DD1:
    mov ecx, edi
L10578DD3:
    call ext_2
L10578DD8:
    mov edi, dword ptr [esi + 0ch]
L10578DDB:
    mov eax, dword ptr [esi + 4]
L10578DDE:
    lea ecx, [edi + 1]
L10578DE1:
    cmp ecx, eax
L10578DE3:
    jle short L10578DF2
L10578DE5:
    mov edx, edi
L10578DE7:
    sub edx, eax
L10578DE9:
    inc edx
L10578DEA:
    push edx
L10578DEB:
    mov ecx, esi
L10578DED:
    call ext_3
L10578DF2:
    inc dword ptr [esi + 0ch]
L10578DF5:
    mov eax, dword ptr [esi + 0ch]
L10578DF8:
    mov ecx, dword ptr [esi]
L10578DFA:
    sub eax, edi
L10578DFC:
    dec eax
L10578DFD:
    mov dword ptr [esi + 010h], ecx
L10578E00:
    test eax, eax
L10578E02:
    jle short L10578E19
L10578E04:
    add eax, eax
L10578E06:
    add eax, eax
L10578E08:
    lea ecx, [ecx + edi*4]
L10578E0B:
    push eax
L10578E0C:
    push ecx
L10578E0D:
    add ecx, 4
L10578E10:
    push ecx
L10578E11:
    call ext_4
L10578E16:
    add esp, 0ch
L10578E19:
    mov ecx, dword ptr [esi]
L10578E1B:
    lea edi, [ecx + edi*4]
L10578E1E:
    test edi, edi
L10578E20:
    je short L10578E28
L10578E22:
    mov dword ptr [edi], 0
L10578E28:
    pop edi
L10578E29:
    pop esi
L10578E2A:
    pop ebx
L10578E2B:
    mov esp, ebp
L10578E2D:
    pop ebp
L10578E2E:
    ret 014h
vector_get_keys_range ENDP
END

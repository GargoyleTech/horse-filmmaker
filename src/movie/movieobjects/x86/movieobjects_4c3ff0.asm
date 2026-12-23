.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN fn_1e3170:NEAR
EXTERN fn_223170:NEAR
EXTERN fn_2bdbd0:NEAR
EXTERN fn_335830:NEAR
EXTERN fn_5d1990:NEAR
EXTERN fn_974fe0:NEAR
EXTERN data_a8a7d4:BYTE
EXTERN data_b8e468:BYTE
EXTERN data_e9a51c:BYTE
EXTERN data_eb6384:BYTE
EXTERN data_eb63a4:BYTE
EXTERN data_f5eac4:BYTE
EXTERN data_f5eac8:BYTE
.code
PUBLIC dag_helper_4c3ff0
dag_helper_4c3ff0 PROC
loc_4c3ff0:
     push ebp
     mov ebp, esp
     sub esp, 0ch
     push ebx
     push esi
     mov esi, dword ptr [ebp + 8]
     push edi
     mov edi, ecx
     cmp byte ptr [edi + 064h], 0
     mov dword ptr [ebp - 4], edi
     jne near ptr loc_4c408d
     push OFFSET data_b8e468
     call fn_1e3170
     mov ebx, eax
     test ebx, ebx
     je short loc_4c408d
     mov edi, dword ptr [esi + 0ch]
     xor eax, eax
     test edi, edi
     jle short loc_4c4039
     mov ecx, dword ptr [esi]
loc_4c4026:
     cmp dword ptr [ecx], ebx
     je short loc_4c4034
     inc eax
     add ecx, 4
     cmp eax, edi
     jl short loc_4c4026
     jmp short loc_4c4039
loc_4c4034:
     cmp eax, -1
     jne short loc_4c408a
loc_4c4039:
     mov eax, dword ptr [esi + 4]
     lea ecx, [edi + 1]
     cmp ecx, eax
     jle short loc_4c4050
     mov edx, edi
     sub edx, eax
     inc edx
     push edx
     mov ecx, esi
     call fn_2bdbd0
loc_4c4050:
     inc dword ptr [esi + 0ch]
     mov eax, dword ptr [esi + 0ch]
     mov ecx, dword ptr [esi]
     sub eax, edi
     dec eax
     mov dword ptr [esi + 010h], ecx
     test eax, eax
     jle short loc_4c4077
     add eax, eax
     add eax, eax
     lea ecx, [ecx + edi*4]
     push eax
     push ecx
     add ecx, 4
     push ecx
     call fn_974fe0
     add esp, 0ch
loc_4c4077:
     mov ecx, dword ptr [esi]
     lea eax, [ecx + edi*4]
     test eax, eax
     je short loc_4c4082
     mov dword ptr [eax], ebx
loc_4c4082:
     push esi
     mov ecx, ebx
     call near ptr loc_4c3ff0
loc_4c408a:
     mov edi, dword ptr [ebp - 4]
loc_4c408d:
     test byte ptr [data_f5eac8], 1
     jne short loc_4c40b7
     mov ecx, dword ptr [data_e9a51c]
     mov edx, dword ptr [ecx]
     mov eax, dword ptr [edx + 0c8h]
     or dword ptr [data_f5eac8], 1
     push OFFSET data_a8a7d4
     push OFFSET data_f5eac4
     call eax
loc_4c40b7:
     push 0
     push 0
     push ecx
     mov ecx, dword ptr [data_f5eac4]
     mov eax, esp
     push edi
     mov dword ptr [eax], ecx
     call fn_223170
     mov ebx, eax
     add esp, 010h
     test ebx, ebx
     je short loc_4c4147
     mov edi, dword ptr [esi + 0ch]
     xor eax, eax
     test edi, edi
     jle short loc_4c40f3
     mov ecx, dword ptr [esi]
loc_4c40e0:
     cmp dword ptr [ecx], ebx
     je short loc_4c40ee
     inc eax
     add ecx, 4
     cmp eax, edi
     jl short loc_4c40e0
     jmp short loc_4c40f3
loc_4c40ee:
     cmp eax, -1
     jne short loc_4c4147
loc_4c40f3:
     mov eax, dword ptr [esi + 4]
     lea edx, [edi + 1]
     cmp edx, eax
     jle short loc_4c410a
     mov ecx, edi
     sub ecx, eax
     inc ecx
     push ecx
     mov ecx, esi
     call fn_2bdbd0
loc_4c410a:
     inc dword ptr [esi + 0ch]
     mov eax, dword ptr [esi + 0ch]
     mov ecx, dword ptr [esi]
     sub eax, edi
     dec eax
     mov dword ptr [esi + 010h], ecx
     test eax, eax
     jle short loc_4c4134
     lea edx, [eax*4]
     lea ecx, [ecx + edi*4]
     push edx
     push ecx
     add ecx, 4
     push ecx
     call fn_974fe0
     add esp, 0ch
loc_4c4134:
     mov eax, dword ptr [esi]
     lea eax, [eax + edi*4]
     test eax, eax
     je short loc_4c413f
     mov dword ptr [eax], ebx
loc_4c413f:
     push esi
     mov ecx, ebx
     call near ptr loc_4c3ff0
loc_4c4147:
     mov ecx, dword ptr [data_e9a51c]
     mov edi, dword ptr [ecx]
     mov ecx, dword ptr [ebp - 4]
     call fn_335830
     mov ecx, dword ptr [data_e9a51c]
     mov edx, dword ptr [edi + 01cch]
     push eax
     call edx
     mov dword ptr [ebp + 8], eax
     test eax, eax
     je near ptr loc_4c42f3
loc_4c4171:
     mov ecx, dword ptr [data_e9a51c]
     mov eax, dword ptr [ecx]
     mov edx, dword ptr [ebp + 8]
     mov eax, dword ptr [eax + 0164h]
     push edx
     call eax
     test eax, eax
     je near ptr loc_4c42d4
     mov edi, dword ptr [eax + 8]
     test edi, edi
     je near ptr loc_4c42d4
     mov ecx, dword ptr [data_e9a51c]
     mov ebx, dword ptr [ecx]
     mov ecx, edi
     call fn_335830
     mov ecx, dword ptr [data_e9a51c]
     mov edx, dword ptr [ebx + 048h]
     push eax
     call edx
     test eax, eax
     je near ptr loc_4c42d4
     push ecx
     mov ecx, dword ptr [data_eb63a4]
     mov eax, esp
     mov dword ptr [eax], ecx
     mov edx, dword ptr [edi]
     mov eax, dword ptr [edx + 010h]
     mov ecx, edi
     call eax
     test al, al
     je near ptr loc_4c42d4
     mov ecx, edi
     call fn_5d1990
     mov dword ptr [ebp - 8], eax
     test eax, eax
     je near ptr loc_4c42d4
     mov edx, dword ptr [eax + 070h]
     xor ecx, ecx
     mov dword ptr [ebp - 0ch], edx
     mov dword ptr [ebp - 4], ecx
     test edx, edx
     jle near ptr loc_4c42d4
     jmp short loc_4c4203
     mov edi, edi
loc_4c4200:
     mov eax, dword ptr [ebp - 8]
loc_4c4203:
     mov edx, dword ptr [eax + 064h]
     mov eax, dword ptr [edx + ecx*4]
     mov ecx, dword ptr [data_e9a51c]
     mov edx, dword ptr [ecx]
     push eax
     mov eax, dword ptr [edx + 048h]
     call eax
     mov edi, eax
     test edi, edi
     je near ptr loc_4c42c4
     push ecx
     mov ecx, dword ptr [data_eb6384]
     mov eax, esp
     mov dword ptr [eax], ecx
     mov edx, dword ptr [edi]
     mov eax, dword ptr [edx + 010h]
     mov ecx, edi
     call eax
     test al, al
     je near ptr loc_4c42c4
     mov ecx, dword ptr [data_e9a51c]
     mov edx, dword ptr [ecx]
     mov eax, dword ptr [edi + 05ch]
     mov edx, dword ptr [edx + 048h]
     push eax
     call edx
     mov ebx, eax
     test ebx, ebx
     je short loc_4c42c4
     mov edi, dword ptr [esi + 0ch]
     xor eax, eax
     test edi, edi
     jle short loc_4c4273
     mov ecx, dword ptr [esi]
     nop 
loc_4c4260:
     cmp dword ptr [ecx], ebx
     je short loc_4c426e
     inc eax
     add ecx, 4
     cmp eax, edi
     jl short loc_4c4260
     jmp short loc_4c4273
loc_4c426e:
     cmp eax, -1
     jne short loc_4c42c4
loc_4c4273:
     mov eax, dword ptr [esi + 4]
     lea ecx, [edi + 1]
     cmp ecx, eax
     jle short loc_4c428a
     mov edx, edi
     sub edx, eax
     inc edx
     push edx
     mov ecx, esi
     call fn_2bdbd0
loc_4c428a:
     inc dword ptr [esi + 0ch]
     mov eax, dword ptr [esi + 0ch]
     mov ecx, dword ptr [esi]
     sub eax, edi
     dec eax
     mov dword ptr [esi + 010h], ecx
     test eax, eax
     jle short loc_4c42b1
     add eax, eax
     add eax, eax
     lea ecx, [ecx + edi*4]
     push eax
     push ecx
     add ecx, 4
     push ecx
     call fn_974fe0
     add esp, 0ch
loc_4c42b1:
     mov ecx, dword ptr [esi]
     lea eax, [ecx + edi*4]
     test eax, eax
     je short loc_4c42bc
     mov dword ptr [eax], ebx
loc_4c42bc:
     push esi
     mov ecx, ebx
     call near ptr loc_4c3ff0
loc_4c42c4:
     mov ecx, dword ptr [ebp - 4]
     inc ecx
     mov dword ptr [ebp - 4], ecx
     cmp ecx, dword ptr [ebp - 0ch]
     jl near ptr loc_4c4200
loc_4c42d4:
     mov ecx, dword ptr [data_e9a51c]
     mov edx, dword ptr [ecx]
     mov eax, dword ptr [ebp + 8]
     mov edx, dword ptr [edx + 01d0h]
     push eax
     call edx
     mov dword ptr [ebp + 8], eax
     test eax, eax
     jne near ptr loc_4c4171
loc_4c42f3:
     pop edi
     pop esi
     pop ebx
     mov esp, ebp
     pop ebp
     ret 4
dag_helper_4c3ff0 ENDP
END


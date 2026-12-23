.686p
.xmm
.model flat
EXTERN cookie:DWORD
EXTERN set_cp:PROC, get_transform:PROC, matrix_quat:PROC, quat_matrix:PROC, matrix_vectors:PROC, set_orientation:PROC, cookie_check:PROC
.code
PUBLIC set_parent_cps
set_parent_cps PROC
 push ebp
 mov ebp, esp
 sub esp, 0a4h
 mov eax, cookie
 xor eax, ebp
 mov dword ptr [ebp - 4], eax
 mov edx, dword ptr [ebp + 8]
 push esi
 mov esi, dword ptr [edx + 0a4h]
 push edi
 mov edi, ecx
 mov eax, esi
 xor ecx, ecx
 mov dword ptr [ebp - 06ch], edx
 test eax, eax
 je L67837b
 jmp L678370
 db 08dh,049h,0
L678370:
 mov eax, dword ptr [eax + 088h]
 inc ecx
 test eax, eax
 jne L678370
L67837b:
 mov eax, dword ptr [edi + 074h]
 cmp eax, ecx
 jge L678387
 mov dword ptr [ebp - 068h], eax
 jmp L67839e
L678387:
 mov eax, esi
 xor ecx, ecx
 test eax, eax
 je L67839b
 nop 
L678390:
 mov eax, dword ptr [eax + 088h]
 inc ecx
 test eax, eax
 jne L678390
L67839b:
 mov dword ptr [ebp - 068h], ecx
L67839e:
 cmp dword ptr [ebp - 068h], 0
 je L67847c
 push ebx
 mov ebx, dword ptr [edi + 078h]
 test esi, esi
 je L67847b
L6783b4:
 mov eax, dword ptr [esi + 060h]
 mov ecx, dword ptr [eax + 03b8h]
 cmp ecx, dword ptr [edi + 06ch]
 jne L67846d
 cmp dword ptr [ebp - 068h], 0
 je L67846d
 mov eax, dword ptr [edx + 07ch]
 dec eax
 cmp ebx, eax
 jge L6783da
 mov eax, ebx
L6783da:
 mov ecx, dword ptr [edi + 070h]
 lea eax, [eax + eax*4]
 shl eax, 5
 add eax, dword ptr [edx + 080h]
 push eax
 push ecx
 mov ecx, esi
 call set_cp
 cmp byte ptr [edi + 07ch], 0
 je L678466
 mov ecx, dword ptr [ebp - 06ch]
 lea edx, [ebp - 034h]
 push edx
 push ebx
 call get_transform
 lea eax, [ebp - 0a4h]
 push eax
 lea ecx, [ebp - 034h]
 push ecx
 call matrix_quat
 mov edx, dword ptr [edi + 070h]
 lea eax, [ebp - 064h]
 push eax
 lea ecx, [ebp - 0a4h]
 push ecx
 mov dword ptr [ebp - 070h], edx
 call quat_matrix
 lea edx, [ebp - 088h]
 push edx
 lea eax, [ebp - 07ch]
 push eax
 lea ecx, [ebp - 094h]
 push ecx
 lea edx, [ebp - 064h]
 push edx
 call matrix_vectors
 add esp, 020h
 lea eax, [ebp - 088h]
 push eax
 mov eax, dword ptr [ebp - 070h]
 lea ecx, [ebp - 07ch]
 push ecx
 lea edx, [ebp - 094h]
 push edx
 push eax
 mov ecx, esi
 call set_orientation
L678466:
 dec dword ptr [ebp - 068h]
 mov edx, dword ptr [ebp - 06ch]
 inc ebx
L67846d:
 mov esi, dword ptr [esi + 088h]
 test esi, esi
 jne L6783b4
L67847b:
 pop ebx
L67847c:
 mov ecx, dword ptr [ebp - 4]
 pop edi
 xor ecx, ebp
 pop esi
 call cookie_check
 mov esp, ebp
 pop ebp
 ret 0ch
set_parent_cps ENDP
END


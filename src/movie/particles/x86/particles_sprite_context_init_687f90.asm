.686p
.xmm
.model flat
EXTERN zero_float:DWORD, outline_literal:BYTE, get_material:PROC
.code
PUBLIC sprite_context_init
sprite_context_init PROC
 push ebp
 mov ebp, esp
 push esi
 mov esi, dword ptr [ebp + 0ch]
 mov dword ptr [esi], 0
 mov dword ptr [esi + 4], 0
 cmp dword ptr [ecx + 09ch], 0
 push edi
 jge L687fc5
 movss xmm0, dword ptr [ecx + 084h]
 comiss xmm0, zero_float
 ja L687fc5
 mov byte ptr [esi + 010h], 0
 jmp L687fc9
L687fc5:
 mov byte ptr [esi + 010h], 1
L687fc9:
 mov edi, dword ptr [ebp + 8]
 mov byte ptr [esi + 018h], 0
 mov ecx, dword ptr [edi + 060h]
 call get_material
 test eax, eax
 je L68801b
 mov ecx, dword ptr [edi + 060h]
 mov edx, dword ptr [eax]
 add ecx, 052ch
 push ecx
 mov ecx, eax
 mov eax, dword ptr [edx + 0c0h]
 push OFFSET outline_literal
 call eax
 test eax, eax
 je L688016
 mov edx, dword ptr [eax]
 mov ecx, eax
 mov eax, dword ptr [edx + 068h]
 call eax
 test eax, eax
 je L688016
 mov eax, 1
 pop edi
 mov byte ptr [esi + 019h], al
 pop esi
 pop ebp
 ret 8
L688016:
 xor eax, eax
 mov byte ptr [esi + 019h], al
L68801b:
 pop edi
 pop esi
 pop ebp
 ret 8
sprite_context_init ENDP
END

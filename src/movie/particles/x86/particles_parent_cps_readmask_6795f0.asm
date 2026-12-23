.686p
.xmm
.model flat
EXTERN shift_left:PROC
.code
PUBLIC parent_cps_readmask
parent_cps_readmask PROC
 push ebp
 mov ebp, esp
 sub esp, 8
 push ebx
 mov ebx, ecx
 push esi
 mov esi, dword ptr [ebx + 078h]
 push edi
 mov eax, 1
 xor edx, edx
 mov ecx, esi
 call shift_left
 mov edi, dword ptr [ebx + 074h]
 add edi, esi
 mov dword ptr [ebp - 8], eax
 mov dword ptr [ebp - 4], edx
 cmp esi, edi
 jge L67963f
 jmp L679620
 db 08dh,049h,0
L679620:
 mov eax, 1
 xor edx, edx
 mov ecx, esi
 call shift_left
 or dword ptr [ebp - 8], eax
 or dword ptr [ebp - 4], edx
 inc esi
 cmp esi, edi
 jl L679620
 mov eax, dword ptr [ebp - 8]
 mov edx, dword ptr [ebp - 4]
L67963f:
 pop edi
 pop esi
 pop ebx
 mov esp, ebp
 pop ebp
 ret 
parent_cps_readmask ENDP
END

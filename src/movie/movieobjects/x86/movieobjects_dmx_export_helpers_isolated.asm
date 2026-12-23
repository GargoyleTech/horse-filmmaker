.686p
.model flat
option casemap:none
EXTERN Grow:PROC
EXTERN MoveMemory:PROC
EXTERN StringCtor:PROC
EXTERN StringSet:PROC
EXTERN SecurityCookie:DWORD
EXTERN @__security_check_cookie@4:PROC
EXTERN __imp__GetUserNameA@8:DWORD
EXTERN __imp__GetComputerNameA@8:DWORD
.code
PUBLIC InsertHierarchyRecord
InsertHierarchyRecord PROC
 push ebp
 mov ebp,esp
 push ebx
 push esi
 mov esi,ecx
 mov eax,[esi+0ch]
 mov ecx,[esi+4]
 lea edx,[eax+1]
 push edi
 cmp edx,ecx
 jle short insert_ready
 sub eax,ecx
 inc eax
 push eax
 mov ecx,esi
 call Grow
insert_ready:
 inc dword ptr [esi+0ch]
 mov eax,[esi+0ch]
 mov edi,[ebp+8]
 mov ecx,[esi]
 sub eax,edi
 dec eax
 xor ebx,ebx
 mov [esi+10h],ecx
 cmp eax,ebx
 jle short insert_empty
 lea eax,[eax+eax*8]
 add eax,eax
 lea edx,[edi+edi*8]
 add eax,eax
 lea ecx,[ecx+edx*4]
 push eax
 push ecx
 add ecx,24h
 push ecx
 call MoveMemory
 add esp,0ch
insert_empty:
 mov edx,[esi]
 lea ecx,[edi+edi*8]
 lea eax,[edx+ecx*4]
 cmp eax,ebx
 je short insert_done
 lea ecx,[eax+14h]
 mov [eax],ebx
 mov [eax+4],ebx
 mov [eax+8],ebx
 mov [eax+0ch],ebx
 mov [eax+10h],ebx
 call StringCtor
insert_done:
 mov eax,edi
 pop edi
 pop esi
 pop ebx
 pop ebp
 ret 4
InsertHierarchyRecord ENDP
PUBLIC GetExportUser
GetExportUser PROC
 push ebp
 mov ebp,esp
 sub esp,108h
 mov eax,SecurityCookie
 xor eax,ebp
 mov [ebp-4],eax
 push esi
 mov esi,[ebp+8]
 lea eax,[ebp-108h]
 push eax
 lea ecx,[ebp-104h]
 push ecx
 mov dword ptr [ebp-108h],100h
 call dword ptr [__imp__GetUserNameA@8]
 lea edx,[ebp-104h]
 push edx
 mov ecx,esi
 call StringSet
 mov ecx,[ebp-4]
 xor ecx,ebp
 pop esi
 call @__security_check_cookie@4
 mov esp,ebp
 pop ebp
 ret
GetExportUser ENDP
PUBLIC GetExportMachine
GetExportMachine PROC
 push ebp
 mov ebp,esp
 sub esp,108h
 mov eax,SecurityCookie
 xor eax,ebp
 mov [ebp-4],eax
 push esi
 mov esi,[ebp+8]
 lea eax,[ebp-108h]
 push eax
 lea ecx,[ebp-104h]
 push ecx
 mov dword ptr [ebp-108h],100h
 call dword ptr [__imp__GetComputerNameA@8]
 lea edx,[ebp-104h]
 push edx
 mov ecx,esi
 call StringSet
 mov ecx,[ebp-4]
 xor ecx,ebp
 pop esi
 call @__security_check_cookie@4
 mov esp,ebp
 pop ebp
 ret
GetExportMachine ENDP
END

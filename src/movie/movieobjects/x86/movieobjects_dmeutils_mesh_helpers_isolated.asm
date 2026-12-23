.686p
.xmm
.model flat
option casemap:none
EXTERN GetChannel:PROC
EXTERN DataModel:DWORD
EXTERN SetupToAttribute:PROC
EXTERN RemoveDagConstraints:PROC
EXTERN LoadDMX:PROC
EXTERN LoaderMeshes:PROC
EXTERN VectorDtor:PROC
EXTERN AppendVector:PROC
.code
PUBLIC AnimUtilsGetTargetAttribute
AnimUtilsGetTargetAttribute PROC
 push ebp
 mov ebp,esp
 mov eax,[ebp+0ch]
 mov ecx,[ebp+8]
 push esi
 push eax
 call GetChannel
 mov esi,eax
 test esi,esi
 je short attr_none
 mov ecx,DataModel
 mov edx,[ecx]
 mov eax,[esi+0b4h]
 mov edx,[edx+168h]
 push eax
 call edx
 test eax,eax
 jne short attr_done
 mov ecx,esi
 pop esi
 pop ebp
 jmp SetupToAttribute
attr_none:
 xor eax,eax
attr_done:
 pop esi
 pop ebp
 ret
AnimUtilsGetTargetAttribute ENDP
PUBLIC AnimUtilsRemoveConstraints
AnimUtilsRemoveConstraints PROC
 push ebp
 mov ebp,esp
 pop ebp
 jmp RemoveDagConstraints
AnimUtilsRemoveConstraints ENDP
PUBLIC DmeUtilsLoadMeshesFromDMX
DmeUtilsLoadMeshesFromDMX PROC
 push ebp
 mov ebp,esp
 sub esp,14h
 xor eax,eax
 mov [ebp-14h],eax
 mov [ebp-10h],eax
 mov [ebp-0ch],eax
 mov [ebp-8],eax
 mov [ebp-4],eax
 mov eax,[ebp+0ch]
 push eax
 lea ecx,[ebp-14h]
 call LoadDMX
 lea ecx,[ebp-14h]
 test al,al
 jne short dmx_loaded
 call VectorDtor
 xor al,al
 mov esp,ebp
 pop ebp
 ret
dmx_loaded:
 push ecx
 mov ecx,[ebp+8]
 call AppendVector
 lea ecx,[ebp-14h]
 call VectorDtor
 mov al,1
 mov esp,ebp
 pop ebp
 ret
DmeUtilsLoadMeshesFromDMX ENDP
PUBLIC DmeUtilsLoadMeshes
DmeUtilsLoadMeshes PROC
 push ebp
 mov ebp,esp
 sub esp,14h
 movss xmm0,dword ptr [ebp+10h]
 xor eax,eax
 mov [ebp-14h],eax
 mov [ebp-10h],eax
 mov [ebp-0ch],eax
 mov [ebp-8],eax
 mov [ebp-4],eax
 mov eax,[ebp+14h]
 push eax
 push ecx
 mov ecx,[ebp+0ch]
 movss dword ptr [esp],xmm0
 push ecx
 lea ecx,[ebp-14h]
 call LoaderMeshes
 test al,al
 jne short meshes_loaded
 lea ecx,[ebp-14h]
 call VectorDtor
 xor al,al
 mov esp,ebp
 pop ebp
 ret
meshes_loaded:
 mov ecx,[ebp+8]
 lea edx,[ebp-14h]
 push edx
 call AppendVector
 lea ecx,[ebp-14h]
 call VectorDtor
 mov al,1
 mov esp,ebp
 pop ebp
 ret
DmeUtilsLoadMeshes ENDP
END

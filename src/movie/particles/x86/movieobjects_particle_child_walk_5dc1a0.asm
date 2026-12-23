.386
.model flat
EXTERN grow_vector:PROC, move_memory:PROC
EXTERN data_model:DWORD, particle_function_type:DWORD, particle_child_type:DWORD
.code
PUBLIC particle_child_walk
particle_child_walk PROC
 push ebp
 mov ebp,esp
 push ecx
 push ebx
 mov ebx,[ebp+8]
 push esi
 push edi
 test ebx,ebx
 jz done
 mov edi,[ebp+0ch]
 mov esi,[edi+0ch]
 mov eax,[edi+4]
 lea ecx,[esi+1]
 cmp ecx,eax
 jle grown
 mov edx,esi
 sub edx,eax
 inc edx
 push edx
 mov ecx,edi
 call grow_vector
grown:
 inc dword ptr [edi+0ch]
 mov eax,[edi+0ch]
 mov ecx,[edi]
 sub eax,esi
 dec eax
 mov [edi+10h],ecx
 test eax,eax
 jle moved
 add eax,eax
 add eax,eax
 lea ecx,[ecx+esi*4]
 push eax
 push ecx
 add ecx,4
 push ecx
 call move_memory
 add esp,0ch
moved:
 mov ecx,[edi]
 lea esi,[ecx+esi*4]
 test esi,esi
 jz inserted
 mov [esi],ebx
inserted:
 mov eax,[ebx+0d8h]
 xor ebx,ebx
 mov [ebp-4],eax
 test eax,eax
 jle done
again:
 mov edx,[ebp+8]
 mov eax,[edx+0cch]
 mov eax,[eax+ebx*4]
 mov ecx,data_model
 mov edx,[ecx]
 push eax
 mov eax,[edx+48h]
 call eax
 mov esi,eax
 test esi,esi
 jz no_child
 push ecx
 mov ecx,particle_function_type
 mov eax,esp
 mov [eax],ecx
 mov edx,[esi]
 mov eax,[edx+10h]
 mov ecx,esi
 call eax
 test al,al
 jz no_child
 push ecx
 mov ecx,particle_child_type
 mov eax,esp
 mov [eax],ecx
 mov edx,[esi]
 mov eax,[edx+10h]
 mov ecx,esi
 call eax
 test al,al
 jnz child
no_child:
 xor eax,eax
 jmp recurse
child:
 mov ecx,data_model
 mov edx,[ecx]
 mov eax,[esi+6ch]
 mov edx,[edx+48h]
 push eax
 call edx
recurse:
 push edi
 push eax
 call particle_child_walk
 inc ebx
 add esp,8
 cmp ebx,[ebp-4]
 jl again
done:
 pop edi
 pop esi
 pop ebx
 mov esp,ebp
 pop ebp
 ret
particle_child_walk ENDP
END

; CDmeCombinationOperator wrinkle-delta overload, registered by three SWIG wrappers.
.686p
.xmm
.model flat
option casemap:none
EXTERN CollectMeshes:PROC
EXTERN GenerateShapeWrinkles:PROC
EXTERN __imp__g_pMemAlloc:DWORD
.code
PUBLIC GenerateWrinklesForMeshes
GenerateWrinklesForMeshes PROC
 push ebp
 mov ebp,esp
 sub esp,14h
 push ebx
 push esi
 push edi
 mov edi,ecx
 xor esi,esi
 lea eax,[ebp-14h]
 push edi
 push eax
 mov [ebp-14h],esi
 mov [ebp-10h],esi
 mov [ebp-0ch],esi
 mov [ebp-8],esi
 mov [ebp-4],esi
 call CollectMeshes
 mov ebx,[ebp-8]
 add esp,8
 test ebx,ebx
 jle short release
loop_next:
 movss xmm0,dword ptr [ebp+10h]
 mov edx,[ebp+8]
 mov eax,[ebp-14h]
 push ecx
 mov ecx,[ebp+0ch]
 movss dword ptr [esp],xmm0
 push ecx
 mov ecx,[eax+esi*4]
 push edx
 push ecx
 mov ecx,edi
 call GenerateShapeWrinkles
 inc esi
 cmp esi,ebx
 jl short loop_next
release:
 cmp dword ptr [ebp-0ch],0
 pop edi
 pop esi
 pop ebx
 jl short done
 mov eax,[ebp-14h]
 test eax,eax
 je short done
 mov edx,__imp__g_pMemAlloc
 mov ecx,[edx]
 mov edx,[ecx]
 push eax
 mov eax,[edx+14h]
 call eax
done:
 mov esp,ebp
 pop ebp
 ret 0ch
GenerateWrinklesForMeshes ENDP
END


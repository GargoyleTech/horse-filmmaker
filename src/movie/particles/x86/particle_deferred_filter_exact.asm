.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN SecurityCookie:DWORD
EXTERN BaseVtable:DWORD
EXTERN __imp__g_pMemAlloc:DWORD
EXTERN StringCtor:NEAR
EXTERN GetFilter:NEAR
EXTERN CheckCookie:NEAR
EXTERN Vtable_ba7d3c:DWORD
.code
PUBLIC DeferredLightDefinitionFilter
DeferredLightDefinitionFilter PROC
 push ebp
 mov ebp,esp
 sub esp,0dch
 mov eax,dword ptr [SecurityCookie]
 xor eax,ebp
 mov [ebp-4],eax
 push esi
 lea ecx,[ebp-94h]
 mov dword ptr [ebp-0dch],OFFSET BaseVtable
 call StringCtor
 lea ecx,[ebp-0dch]
 mov dword ptr [ebp-0dch],OFFSET Vtable_ba7d3c
 mov dword ptr [ebp-20h],0
 call GetFilter
 cmp dword ptr [ebp-8ch],0
 mov esi,eax
 mov dword ptr [ebp-0dch],OFFSET BaseVtable
 jl filter_done
 mov eax,[ebp-94h]
 test eax,eax
 je filter_copy
 mov ecx,dword ptr [__imp__g_pMemAlloc]
 mov ecx,[ecx]
 mov edx,[ecx]
 push eax
 mov eax,[edx+14h]
 call eax
filter_copy:
 mov eax,esi
filter_done:
 mov ecx,[ebp-4]
 xor ecx,ebp
 pop esi
 call CheckCookie
 mov esp,ebp
 pop ebp
 ret
DeferredLightDefinitionFilter ENDP
END

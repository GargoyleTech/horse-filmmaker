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
EXTERN Vtable_ba233c:DWORD
EXTERN Vtable_ba3d7c:DWORD
.code
PUBLIC FilterFadeOut
FilterFadeOut PROC
 push ebx
 mov ebx,esp
 sub esp,8
 and esp,0fffffff0h
 add esp,4
 push ebp
 mov ebp,[ebx+4]
 mov [esp+4],ebp
 mov ebp,esp
 sub esp,0bch
 mov eax,dword ptr [SecurityCookie]
 xor eax,ebp
 mov [ebp-4],eax
 push esi
 lea ecx,[ebp-68h]
 mov dword ptr [ebp-0b0h],OFFSET BaseVtable
 call StringCtor
 lea ecx,[ebp-0b0h]
 mov dword ptr [ebp-0b0h],OFFSET Vtable_ba233c
 call GetFilter
 cmp dword ptr [ebp-60h],0
 mov esi,eax
 mov dword ptr [ebp-0b0h],OFFSET BaseVtable
 jl FilterFadeOut_done
 mov eax,[ebp-68h]
 test eax,eax
 je FilterFadeOut_copy
 mov ecx,dword ptr [__imp__g_pMemAlloc]
 mov ecx,[ecx]
 mov edx,[ecx]
 push eax
 mov eax,[edx+14h]
 call eax
FilterFadeOut_copy:
 mov eax,esi
FilterFadeOut_done:
 mov ecx,[ebp-4]
 xor ecx,ebp
 pop esi
 call CheckCookie
 mov esp,ebp
 pop ebp
 mov esp,ebx
 pop ebx
 ret
FilterFadeOut ENDP
PUBLIC FilterInterpolateRadius
FilterInterpolateRadius PROC
 push ebx
 mov ebx,esp
 sub esp,8
 and esp,0fffffff0h
 add esp,4
 push ebp
 mov ebp,[ebx+4]
 mov [esp+4],ebp
 mov ebp,esp
 sub esp,0bch
 mov eax,dword ptr [SecurityCookie]
 xor eax,ebp
 mov [ebp-4],eax
 push esi
 lea ecx,[ebp-68h]
 mov dword ptr [ebp-0b0h],OFFSET BaseVtable
 call StringCtor
 lea ecx,[ebp-0b0h]
 mov dword ptr [ebp-0b0h],OFFSET Vtable_ba3d7c
 call GetFilter
 cmp dword ptr [ebp-60h],0
 mov esi,eax
 mov dword ptr [ebp-0b0h],OFFSET BaseVtable
 jl FilterInterpolateRadius_done
 mov eax,[ebp-68h]
 test eax,eax
 je FilterInterpolateRadius_copy
 mov ecx,dword ptr [__imp__g_pMemAlloc]
 mov ecx,[ecx]
 mov edx,[ecx]
 push eax
 mov eax,[edx+14h]
 call eax
FilterInterpolateRadius_copy:
 mov eax,esi
FilterInterpolateRadius_done:
 mov ecx,[ebp-4]
 xor ecx,ebp
 pop esi
 call CheckCookie
 mov esp,ebp
 pop ebp
 mov esp,ebx
 pop ebx
 ret
FilterInterpolateRadius ENDP
END

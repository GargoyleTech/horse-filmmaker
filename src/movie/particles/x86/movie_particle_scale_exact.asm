.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN flag:DWORD, symbol:DWORD, datamodel:DWORD, typename:BYTE, attrname:BYTE, one:DWORD
EXTERN find_attr:NEAR, get_value:NEAR, create_attr:NEAR, set_value:NEAR, child_count:NEAR, get_child:NEAR
.code
PUBLIC bake_particle_scale
bake_particle_scale PROC
 push ebp
 mov ebp,esp
 test byte ptr [flag],1
 jne short initialized
 mov ecx,[datamodel]
 mov eax,[ecx]
 mov edx,[eax+0c8h]
 or dword ptr [flag],1
 push OFFSET typename
 push OFFSET symbol
 call edx
initialized:
 push edi
 mov edi,[ebp+8]
 test edi,edi
 je near ptr done
 mov eax,[edi+34h]
 cmp eax,[symbol]
 jne short children
 movss xmm0,[one]
 push OFFSET attrname
 mov ecx,edi
 movss dword ptr [ebp+8],xmm0
 call find_attr
 test eax,eax
 je short default_value
 mov ecx,eax
 call get_value
 jmp short got_value
default_value:
 lea eax,[ebp+8]
got_value:
 movss xmm0,dword ptr [eax]
 mulss xmm0,dword ptr [ebp+0ch]
 push OFFSET attrname
 mov ecx,edi
 movss dword ptr [ebp+8],xmm0
 call find_attr
 test eax,eax
 jne short set_attr
 push 3
 push OFFSET attrname
 mov ecx,edi
 call create_attr
 test eax,eax
 je short children
set_attr:
 lea ecx,[ebp+8]
 push ecx
 mov ecx,eax
 call set_value
children:
 push ebx
 push esi
 mov ecx,edi
 call child_count
 mov ebx,eax
 xor esi,esi
 test ebx,ebx
 jle short children_done
 db 08dh,0a4h,024h,000h,000h,000h,000h
child_loop:
 movss xmm0,dword ptr [ebp+0ch]
 push ecx
 movss dword ptr [esp],xmm0
 push esi
 mov ecx,edi
 call get_child
 push eax
 call bake_particle_scale
 inc esi
 add esp,8
 cmp esi,ebx
 jl short child_loop
children_done:
 pop esi
 pop ebx
done:
 pop edi
 pop ebp
 ret
bake_particle_scale ENDP
END

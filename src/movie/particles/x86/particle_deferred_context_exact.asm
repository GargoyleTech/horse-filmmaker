.686p
.model flat
OPTION CASEMAP:NONE
EXTERN RuntimeMemset:NEAR
EXTERN GetMaterial:NEAR
EXTERN BaseTextureName:BYTE
EXTERN BaseTextureCache:DWORD
.code
PUBLIC DeferredLightInitializeContext
DeferredLightInitializeContext PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,ecx
 mov eax,[esi]
 mov edx,[eax+4]
 push edi
 call edx
 mov edi,[ebp+0ch]
 push eax
 push 0
 push edi
 call RuntimeMemset
 add esp,0ch
 mov byte ptr [edi+404h],0
 cmp byte ptr [esi+0a1h],0
 je no_material
 mov eax,[ebp+8]
 mov ecx,[eax+60h]
 call GetMaterial
 mov esi,eax
 test esi,esi
 je done
 mov edx,[esi]
 mov eax,[edx+0c0h]
 push OFFSET BaseTextureCache
 push OFFSET BaseTextureName
 mov ecx,esi
 call eax
 test eax,eax
 je done
 mov edx,[eax]
 mov ecx,eax
 mov eax,[edx+44h]
 call eax
 test al,al
 je done
 mov [edi+400h],esi
 pop edi
 pop esi
 pop ebp
 ret 8
no_material:
 mov dword ptr [edi+400h],0
done:
 pop edi
 pop esi
 pop ebp
 ret 8
DeferredLightInitializeContext ENDP
END

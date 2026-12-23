.686p
.model flat
option casemap:none
EXTERN UpdateHMDL:PROC
EXTERN ModelCache:DWORD
.code
PUBLIC GameModelGetSkinCount
GameModelGetSkinCount PROC
 push esi
 mov esi,ecx
 cmp byte ptr [esi+12ah],0
 je short skin_ready
 call UpdateHMDL
skin_ready:
 movzx eax,word ptr [esi+128h]
 mov ecx,ModelCache
 mov edx,[ecx]
 push eax
 mov eax,[edx+34h]
 call eax
 pop esi
 test eax,eax
 je short skin_zero
 mov eax,[eax+0e0h]
 ret
skin_zero:
 xor eax,eax
 ret
GameModelGetSkinCount ENDP
PUBLIC GameModelGetBodyPartCount
GameModelGetBodyPartCount PROC
 push esi
 mov esi,ecx
 cmp byte ptr [esi+12ah],0
 je short count_ready
 call UpdateHMDL
count_ready:
 movzx eax,word ptr [esi+128h]
 mov ecx,ModelCache
 mov edx,[ecx]
 push eax
 mov eax,[edx+34h]
 call eax
 pop esi
 test eax,eax
 je short count_zero
 mov eax,[eax+0e8h]
 ret
count_zero:
 xor eax,eax
 ret
GameModelGetBodyPartCount ENDP
PUBLIC GameModelGetBodyPart
GameModelGetBodyPart PROC
 push ebp
 mov ebp,esp
 push esi
 mov esi,ecx
 cmp byte ptr [esi+12ah],0
 je short part_ready
 call UpdateHMDL
part_ready:
 movzx eax,word ptr [esi+128h]
 mov ecx,ModelCache
 mov edx,[ecx]
 push eax
 mov eax,[edx+34h]
 call eax
 mov ecx,eax
 pop esi
 test ecx,ecx
 je short part_zero
 mov edx,[ebp+8]
 cmp edx,[ecx+0e8h]
 jge short part_zero
 mov eax,[ecx+0ech]
 shl edx,4
 add eax,edx
 add eax,ecx
 pop ebp
 ret 4
part_zero:
 xor eax,eax
 pop ebp
 ret 4
GameModelGetBodyPart ENDP
END

.686p
.model flat
option casemap:none
EXTERN BaseDirty:PROC
EXTERN VguiInput:DWORD
EXTERN KeyCodes:BYTE
.code
PUBLIC KeyboardInputIsDirty
KeyboardInputIsDirty PROC
 push ebx
 mov ebx,ecx
 call BaseDirty
 test al,al
 je short dirty_scan
 mov al,1
 pop ebx
 ret
dirty_scan:
 push edi
 xor edi,edi
 push esi
 jmp short dirty_loop
 db 08dh,0a4h,024h,000h,000h,000h,000h
 db 08dh,049h,000h
dirty_loop:
 mov ecx,VguiInput
 mov eax,[ecx]
 mov edx,dword ptr KeyCodes[edi]
 mov eax,[eax+40h]
 mov esi,[ebx+64h]
 push edx
 call eax
 db 038h,004h,03eh
 jne short dirty_yes
 add edi,8
 cmp edi,180h
 jb short dirty_loop
 pop esi
 pop edi
 xor al,al
 pop ebx
 ret
dirty_yes:
 pop esi
 pop edi
 mov al,1
 pop ebx
 ret
KeyboardInputIsDirty ENDP
END


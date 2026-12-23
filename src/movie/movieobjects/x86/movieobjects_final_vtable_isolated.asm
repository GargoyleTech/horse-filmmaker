.686p
.model flat
option casemap:none
EXTERN DataModel:DWORD
EXTERN DescriptionFormat:BYTE
EXTERN DescriptionBuffer:BYTE
EXTERN Printf:PROC
.code
PUBLIC FlattenUndoDescription
FlattenUndoDescription PROC
 mov eax,ecx
 mov ecx,[eax+34h]
 mov eax,[eax+14h]
 inc ecx
 push ecx
 mov ecx,DataModel
 mov edx,[ecx]
 mov edx,[edx+48h]
 push eax
 call edx
 push eax
 push OFFSET DescriptionFormat
 push 200h
 push OFFSET DescriptionBuffer
 call Printf
 add esp,14h
 mov eax,OFFSET DescriptionBuffer
 ret
FlattenUndoDescription ENDP
END

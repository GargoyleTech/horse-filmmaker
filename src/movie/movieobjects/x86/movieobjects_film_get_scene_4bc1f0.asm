.686p
.model flat
OPTION CASEMAP:NONE
EXTERN DataModel:DWORD
.code
PUBLIC FilmGetScene
FilmGetScene PROC
    mov eax, dword ptr [ecx+0e8h]
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx+048h]
    push eax
    call edx
    ret
FilmGetScene ENDP
END

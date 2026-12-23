.386
.model flat
option casemap:none
EXTERN FrameVtable:BYTE
EXTERN FrameDtor:PROC
EXTERN FreeMemory:PROC
.code
PUBLIC dme_controls_particle_frame_dtor
dme_controls_particle_frame_dtor PROC
    push ebp
    mov ebp, esp
    push esi
    mov esi, ecx
    mov dword ptr [esi], OFFSET FrameVtable
    call FrameDtor
    test byte ptr [ebp + 8], 1
    je short done
    push esi
    call FreeMemory
    add esp, 4
done:
    mov eax, esi
    pop esi
    pop ebp
    ret 4
dme_controls_particle_frame_dtor ENDP
END

.386
.model flat
option casemap:none
.code
PUBLIC dme_controls_particle_frame_slot305
dme_controls_particle_frame_slot305 PROC
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 04c0h]
    jmp edx
dme_controls_particle_frame_slot305 ENDP
END

.686p
.model flat
OPTION CASEMAP:NONE
EXTERN InstantSchema:DWORD
EXTERN ContinuousSchema:DWORD
EXTERN NoiseSchema:DWORD
EXTERN MaintainSchema:DWORD
.code
PUBLIC InstantAccessor
InstantAccessor PROC
    mov eax, dword ptr [InstantSchema]
    ret
InstantAccessor ENDP
PUBLIC ContinuousAccessor
ContinuousAccessor PROC
    mov eax, dword ptr [ContinuousSchema]
    ret
ContinuousAccessor ENDP
PUBLIC NoiseAccessor
NoiseAccessor PROC
    mov eax, dword ptr [NoiseSchema]
    ret
NoiseAccessor ENDP
PUBLIC MaintainAccessor
MaintainAccessor PROC
    mov eax, dword ptr [MaintainSchema]
    ret
MaintainAccessor ENDP
END

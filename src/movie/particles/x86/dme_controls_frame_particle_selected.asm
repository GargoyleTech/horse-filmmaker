.386
.model flat
option casemap:none
EXTERN FunctionName:BYTE
EXTERN KVGetInt:PROC
EXTERN DataModel:DWORD
EXTERN ParticleType:DWORD
EXTERN SetParticleFunction:PROC
.code
PUBLIC dme_controls_frame_particle_selected
dme_controls_frame_particle_selected PROC
    push ebp
    mov ebp, esp
    push esi
    push edi
    push -1
    mov edi, ecx
    mov ecx, dword ptr [ebp + 8]
    push OFFSET FunctionName
    call KVGetInt
    mov ecx, dword ptr [DataModel]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 048h]
    call eax
    mov esi, eax
    test esi, esi
    je short invalid_element
    push ecx
    mov ecx, dword ptr [ParticleType]
    mov eax, esp
    mov dword ptr [eax], ecx
    mov edx, dword ptr [esi]
    mov eax, dword ptr [edx + 010h]
    mov ecx, esi
    call eax
    test al, al
    jne short set_particle
invalid_element:
    xor esi, esi
set_particle:
    mov ecx, dword ptr [edi + 02ech]
    push esi
    call SetParticleFunction
    pop edi
    pop esi
    pop ebp
    ret 4
dme_controls_frame_particle_selected ENDP
END

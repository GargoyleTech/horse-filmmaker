.686p
.xmm
.model flat
option prologue:none
option epilogue:none

EXTERN material_system:DWORD

.code
PUBLIC ?LabelTextureUsage@CParticleCollection@@AAEXXZ
?LabelTextureUsage@CParticleCollection@@AAEXXZ PROC

    ; Record material flags for this collection and then recurse into its children.
L0000:
    push      esi ; +0000
    mov       esi, ecx ; +0001
    mov       eax, dword ptr [esi + 060h] ; +0003
    test      eax, eax ; +0006
    je        near ptr L00A4 ; +0008
    cmp       dword ptr [material_system], 0 ; +000e
    je        short L0038 ; +0015
    mov       ecx, dword ptr [eax + 024ch] ; +0017
    test      ecx, ecx ; +001d
    je        short L0038 ; +001f
    mov       eax, dword ptr [ecx] ; +0021
    mov       edx, dword ptr [eax + 078h] ; +0023
    push      080000h ; +0026
    call      edx ; +002b
    test      al, al ; +002d
    je        short L0038 ; +002f
    mov       eax, 1 ; +0031
    jmp       short L003A ; +0036

L0038:
    xor       eax, eax ; +0038

L003A:
    mov       byte ptr [esi + 0356h], al ; +003a
    cmp       dword ptr [material_system], 0 ; +0040
    mov       eax, dword ptr [esi + 060h] ; +0047
    je        short L006A ; +004a
    mov       ecx, dword ptr [eax + 024ch] ; +004c
    test      ecx, ecx ; +0052
    je        short L006A ; +0054
    mov       eax, dword ptr [ecx] ; +0056
    mov       edx, dword ptr [eax + 060h] ; +0058
    push      0 ; +005b
    call      edx ; +005d
    test      al, al ; +005f
    je        short L006A ; +0061
    mov       eax, 1 ; +0063
    jmp       short L006C ; +0068

L006A:
    xor       eax, eax ; +006a

L006C:
    mov       byte ptr [esi + 0357h], al ; +006c
    cmp       dword ptr [material_system], 0 ; +0072
    mov       eax, dword ptr [esi + 060h] ; +0079
    je        short L009C ; +007c
    mov       ecx, dword ptr [eax + 024ch] ; +007e
    test      ecx, ecx ; +0084
    je        short L009C ; +0086
    mov       eax, dword ptr [ecx] ; +0088
    mov       edx, dword ptr [eax + 064h] ; +008a
    push      0 ; +008d
    call      edx ; +008f
    test      al, al ; +0091
    je        short L009C ; +0093
    mov       eax, 1 ; +0095
    jmp       short L009E ; +009a

L009C:
    xor       eax, eax ; +009c

L009E:
    mov       byte ptr [esi + 0358h], al ; +009e

L00A4:
    mov       esi, dword ptr [esi + 0a4h] ; +00a4
    test      esi, esi ; +00aa
    je        short L00C1 ; +00ac
    mov       edi, edi ; +00ae

L00B0:
    mov       ecx, esi ; +00b0
    call      L0000 ; +00b2
    mov       esi, dword ptr [esi + 088h] ; +00b7
    test      esi, esi ; +00bd
    jne       short L00B0 ; +00bf

L00C1:
    pop       esi ; +00c1
    ret ; +00c2
?LabelTextureUsage@CParticleCollection@@AAEXXZ ENDP
END

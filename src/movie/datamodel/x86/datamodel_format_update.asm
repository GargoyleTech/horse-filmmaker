.686p
.model flat
OPTION CASEMAP:NONE

EXTERN SessionMigrations:DWORD
EXTERN ParticleMigrations:DWORD
EXTERN PresetMigrations:DWORD
EXTERN SharedMigrations:DWORD
EXTERN EmptyMigrations:DWORD

FORMAT_UPDATE MACRO entry, migrations
    LOCAL reject, select_migration, run_migration, finished, migration_failed
    PUBLIC entry
entry PROC
    push ebp
    mov ebp, esp
    push edi
    mov edi, dword ptr [ebp + 8]
    test edi, edi
    je short reject
    cmp dword ptr [edi], 0
    je short reject
    mov eax, dword ptr [ecx]
    mov edx, dword ptr [eax + 0ch]
    call edx
    mov ecx, dword ptr [ebp + 0ch]
    cmp ecx, eax
    jle short select_migration
reject:
    xor al, al
    pop edi
    pop ebp
    ret 8
select_migration:
    ; Clamp version minus one to zero, and start this pass with parity set.
    lea eax, [ecx - 1]
    xor ecx, ecx
    test eax, eax
    sets cl
    push ebx
    push esi
    mov bl, 1
    mov byte ptr [ebp + 8], bl
    lea esi, [ecx - 1]
    and esi, eax
    mov eax, dword ptr [esi*4 + migrations]
    test eax, eax
    je short finished
run_migration:
    mov edx, dword ptr [ebp + 8]
    push edx
    push edi
    call eax
    add esp, 8
    test al, al
    je short migration_failed
    mov eax, dword ptr [esi*4 + migrations + 4]
    test bl, bl
    sete bl
    inc esi
    mov byte ptr [ebp + 8], bl
    test eax, eax
    jne short run_migration
finished:
    pop esi
    pop ebx
    mov al, 1
    pop edi
    pop ebp
    ret 8
migration_failed:
    pop esi
    pop ebx
    xor al, al
    pop edi
    pop ebp
    ret 8
entry ENDP
ENDM

.code
FORMAT_UPDATE _IfmUpdateSessionFormat, SessionMigrations
FORMAT_UPDATE _IfmUpdateParticleFormat, ParticleMigrations
FORMAT_UPDATE _IfmUpdatePresetFormat, PresetMigrations
FORMAT_UPDATE _IfmUpdateSharedFormat, SharedMigrations
FORMAT_UPDATE _IfmUpdateEmptyFormat, EmptyMigrations
END

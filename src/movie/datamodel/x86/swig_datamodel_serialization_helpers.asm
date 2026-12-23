.686p
.xmm
.model flat
OPTION CASEMAP:NONE
ASSUME FS:NOTHING

EXTERN __imp_PyCapsule_Import:DWORD
EXTERN __imp_PyErr_Clear:DWORD
EXTERN __imp_PyErr_Format:DWORD
EXTERN __imp_PyErr_Occurred:DWORD
EXTERN __imp_PyExc_RuntimeError:DWORD
EXTERN __imp_PyString_AsStringAndSize:DWORD
EXTERN __imp_PyString_FromStringAndSize:DWORD
EXTERN __imp_g_pMemAlloc:DWORD
EXTERN data_model:DWORD
EXTERN restore_exception_handler:DWORD
EXTERN save_exception_handler:DWORD
EXTERN security_cookie:DWORD
EXTERN type_table_cache:DWORD
EXTERN construct_read_buffer:NEAR
EXTERN construct_write_buffer:NEAR
EXTERN destroy_buffer:NEAR
EXTERN get_element_handle:NEAR
EXTERN mangled_type_query:NEAR

EXTERN referrers_exception_handler:DWORD
EXTERN __imp_PyList_New:DWORD
EXTERN wrapper_none_cache_guard:DWORD
EXTERN __imp_Py_BuildValue:DWORD
EXTERN none_format:DWORD
EXTERN wrapper_none_cache:DWORD
EXTERN __imp_PyList_Append:DWORD
EXTERN collect_referring_elements:NEAR
EXTERN destroy_element_vector:NEAR
EXTERN new_python_element:NEAR
EXTERN free_element_buffer:NEAR

.const
PUBLIC type_pointer_capsule_name
type_pointer_capsule_name BYTE "swig_runtime_data4.type_pointer_capsule", 0
PUBLIC restore_requires_string
restore_requires_string BYTE "RestoreFromString: Requires a string to be passed", 0
PUBLIC restore_unserialize_failed
restore_unserialize_failed BYTE "RestoreFromString: Unserialize failed", 0
PUBLIC restore_string_failed
restore_string_failed BYTE "RestoreFromString: Couldn't get python string", 0
PUBLIC default_encoding
default_encoding BYTE "keyvalues2", 0
PUBLIC save_serialize_failed
save_serialize_failed BYTE "SaveToString: Serialize failed", 0

.code

PUBLIC _SWIG_Datamodel_TypeQuery
_SWIG_Datamodel_TypeQuery PROC
    push ebp
    mov ebp, esp
    mov eax, dword ptr [type_table_cache]
    test eax, eax
    jne short block_798e80_04b
    push eax
    push OFFSET type_pointer_capsule_name
    call dword ptr [__imp_PyCapsule_Import]
    add esp, 8
    mov dword ptr [type_table_cache], eax
    call dword ptr [__imp_PyErr_Occurred]
    test eax, eax
    je short block_798e80_046
    call dword ptr [__imp_PyErr_Clear]
    mov ecx, dword ptr [ebp + 8]
    xor eax, eax
    push ecx
    push eax
    mov dword ptr [type_table_cache], eax
    call mangled_type_query
    add esp, 8
    pop ebp
    ret
block_798e80_046:
    mov eax, dword ptr [type_table_cache]
block_798e80_04b:
    mov ecx, dword ptr [ebp + 8]
    push ecx
    push eax
    call mangled_type_query
    add esp, 8
    pop ebp
    ret
_SWIG_Datamodel_TypeQuery ENDP

PUBLIC ?RestoreFromString@@YAPAVCDmElement@@PAU_object@@PBDW4DmConflictResolution_t@@@Z
?RestoreFromString@@YAPAVCDmElement@@PAU_object@@PBDW4DmConflictResolution_t@@@Z PROC
    push ebp
    mov ebp, esp
    push -1
    push OFFSET restore_exception_handler
    mov eax, dword ptr fs:[0]
    push eax
    sub esp, 38h
    push esi
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    push eax
    lea eax, [ebp - 0ch]
    mov dword ptr fs:[0], eax
    mov eax, dword ptr [ebp + 8]
    xor esi, esi
    cmp eax, esi
    jne short block_79a240_041
    mov eax, dword ptr [__imp_PyExc_RuntimeError]
    mov ecx, dword ptr [eax]
    push OFFSET restore_requires_string
    push ecx
    jmp near ptr block_79a240_14a
block_79a240_041:
    mov edx, dword ptr [eax + 4]
    test dword ptr [edx + 54h], 8000000h
    je near ptr block_79a240_13c
    lea ecx, [ebp - 10h]
    push ecx
    lea edx, [ebp + 8]
    push edx
    push eax
    mov dword ptr [ebp + 8], esi
    mov dword ptr [ebp - 10h], esi
    call dword ptr [__imp_PyString_AsStringAndSize]
    mov ecx, dword ptr [ebp + 8]
    add esp, 0ch
    cmp ecx, esi
    je near ptr block_79a240_12d
    mov eax, dword ptr [ebp - 10h]
    cmp eax, esi
    jle near ptr block_79a240_12d
    push 9
    push eax
    push ecx
    lea ecx, [ebp - 44h]
    call construct_read_buffer
    mov ecx, dword ptr [data_model]
    lea edx, [ebp - 14h]
    push edx
    mov edx, dword ptr [ebp + 10h]
    push edx
    mov edx, dword ptr [ebp + 0ch]
    push edx
    push esi
    push esi
    mov dword ptr [ebp - 14h], 0ffffffffh
    mov eax, dword ptr [ecx]
    mov eax, dword ptr [eax + 0a0h]
    push esi
    lea edx, [ebp - 44h]
    push edx
    mov dword ptr [ebp - 4], esi
    call eax
    test al, al
    je short block_79a240_0f5
    mov eax, dword ptr [ebp - 14h]
    cmp eax, -1
    je short block_79a240_0f5
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 48h]
    call eax
    lea ecx, [ebp - 44h]
    mov esi, eax
    mov dword ptr [ebp - 4], 0ffffffffh
    call destroy_buffer
    mov eax, esi
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr fs:[0], ecx
    pop ecx
    pop esi
    mov esp, ebp
    pop ebp
    ret
block_79a240_0f5:
    mov ecx, dword ptr [__imp_PyExc_RuntimeError]
    mov edx, dword ptr [ecx]
    push OFFSET restore_unserialize_failed
    push edx
    call dword ptr [__imp_PyErr_Format]
    add esp, 8
    lea ecx, [ebp - 44h]
    mov dword ptr [ebp - 4], 0ffffffffh
    call destroy_buffer
    xor eax, eax
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr fs:[0], ecx
    pop ecx
    pop esi
    mov esp, ebp
    pop ebp
    ret
block_79a240_12d:
    mov eax, dword ptr [__imp_PyExc_RuntimeError]
    mov ecx, dword ptr [eax]
    push OFFSET restore_string_failed
    push ecx
    jmp short block_79a240_14a
block_79a240_13c:
    mov edx, dword ptr [__imp_PyExc_RuntimeError]
    mov eax, dword ptr [edx]
    push OFFSET restore_requires_string
    push eax
block_79a240_14a:
    call dword ptr [__imp_PyErr_Format]
    add esp, 8
    xor eax, eax
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr fs:[0], ecx
    pop ecx
    pop esi
    mov esp, ebp
    pop ebp
    ret
?RestoreFromString@@YAPAVCDmElement@@PAU_object@@PBDW4DmConflictResolution_t@@@Z ENDP

PUBLIC ?SaveToString@@YAPAU_object@@PBDPAVCDmElement@@@Z
?SaveToString@@YAPAU_object@@PBDPAVCDmElement@@@Z PROC
    push ebp
    mov ebp, esp
    push -1
    push OFFSET save_exception_handler
    mov eax, dword ptr fs:[0]
    push eax
    sub esp, 30h
    push esi
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    push eax
    lea eax, [ebp - 0ch]
    mov dword ptr fs:[0], eax
    push 1
    push 0
    push 0
    lea ecx, [ebp - 3ch]
    call construct_write_buffer
    mov eax, dword ptr [data_model]
    mov ecx, dword ptr [ebp + 0ch]
    mov esi, dword ptr [eax]
    mov dword ptr [ebp - 4], 0
    call get_element_handle
    mov ecx, dword ptr [ebp + 8]
    push eax
    mov eax, dword ptr [esi + 9ch]
    push ecx
    mov ecx, dword ptr [data_model]
    push OFFSET default_encoding
    lea edx, [ebp - 3ch]
    push edx
    call eax
    test al, al
    jne short block_79aab0_0b7
    mov ecx, dword ptr [__imp_PyExc_RuntimeError]
    mov edx, dword ptr [ecx]
    push OFFSET save_serialize_failed
    push edx
    call dword ptr [__imp_PyErr_Format]
    add esp, 8
    cmp dword ptr [ebp - 34h], 0
    mov dword ptr [ebp - 4], 0ffffffffh
    jl short block_79aab0_0a5
    mov eax, dword ptr [ebp - 3ch]
    test eax, eax
    je short block_79aab0_0a5
    mov ecx, dword ptr [__imp_g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 14h]
    call eax
block_79aab0_0a5:
    xor eax, eax
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr fs:[0], ecx
    pop ecx
    pop esi
    mov esp, ebp
    pop ebp
    ret
block_79aab0_0b7:
    mov ecx, dword ptr [ebp - 2ch]
    mov edx, dword ptr [ebp - 3ch]
    push ecx
    push edx
    call dword ptr [__imp_PyString_FromStringAndSize]
    add esp, 8
    cmp dword ptr [ebp - 34h], 0
    mov esi, eax
    mov dword ptr [ebp - 4], 0ffffffffh
    jl short block_79aab0_0ee
    mov eax, dword ptr [ebp - 3ch]
    test eax, eax
    je short block_79aab0_0ee
    mov ecx, dword ptr [__imp_g_pMemAlloc]
    mov ecx, dword ptr [ecx]
    mov edx, dword ptr [ecx]
    push eax
    mov eax, dword ptr [edx + 14h]
    call eax
block_79aab0_0ee:
    mov eax, esi
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr fs:[0], ecx
    pop ecx
    pop esi
    mov esp, ebp
    pop ebp
    ret
?SaveToString@@YAPAU_object@@PBDPAVCDmElement@@@Z ENDP


PUBLIC ?FindReferringElements@@YAPAU_object@@PAVCDmElement@@PBD_N@Z
?FindReferringElements@@YAPAU_object@@PAVCDmElement@@PBD_N@Z PROC
    push ebp
    mov ebp, esp
    push -1
    push OFFSET referrers_exception_handler
    mov eax, dword ptr fs:[0]
    push eax
    sub esp, 1ch
    push ebx
    push esi
    push edi
    mov eax, dword ptr [security_cookie]
    xor eax, ebp
    push eax
    lea eax, [ebp - 0ch]
    mov dword ptr fs:[0], eax
    xor esi, esi
    push esi
    call dword ptr [__imp_PyList_New]
    mov ebx, eax
    add esp, 4
    mov dword ptr [ebp - 10h], ebx
    cmp ebx, esi
    jne near ptr referrers_0c9
    test byte ptr [wrapper_none_cache_guard], 1
    mov edi, dword ptr [__imp_Py_BuildValue]
    jne short referrers_07b
    or dword ptr [wrapper_none_cache_guard], 1
    push OFFSET none_format
    call edi
    mov esi, eax
    add esp, 4
    dec dword ptr [esi]
    jne short referrers_073
    mov eax, dword ptr [esi + 4]
    mov ecx, dword ptr [eax + 18h]
    push esi
    call ecx
    add esp, 4
referrers_073:
    mov dword ptr [wrapper_none_cache], esi
    jmp short referrers_081
referrers_07b:
    mov esi, dword ptr [wrapper_none_cache]
referrers_081:
    inc dword ptr [esi]
    test byte ptr [wrapper_none_cache_guard], 1
    jne short referrers_0b5
    or dword ptr [wrapper_none_cache_guard], 1
    push OFFSET none_format
    call edi
    mov esi, eax
    add esp, 4
    dec dword ptr [esi]
    jne short referrers_0af
    mov edx, dword ptr [esi + 4]
    mov eax, dword ptr [edx + 18h]
    push esi
    call eax
    add esp, 4
referrers_0af:
    mov dword ptr [wrapper_none_cache], esi
referrers_0b5:
    mov eax, esi
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr fs:[0], ecx
    pop ecx
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
referrers_0c9:
    mov dword ptr [ebp - 28h], esi
    mov dword ptr [ebp - 24h], esi
    mov dword ptr [ebp - 20h], esi
    mov dword ptr [ebp - 1ch], esi
    mov dword ptr [ebp - 18h], esi
    mov ecx, dword ptr [ebp + 10h]
    mov edi, dword ptr [ebp + 0ch]
    push esi
    push ecx
    mov ecx, dword ptr [data_model]
    mov edx, dword ptr [ecx]
    mov edx, dword ptr [edx + 0c8h]
    push ecx
    mov eax, esp
    mov dword ptr [ebp - 14h], esp
    push edi
    push eax
    mov dword ptr [ebp - 4], esi
    call edx
    mov eax, dword ptr [ebp + 8]
    push eax
    lea ecx, [ebp - 28h]
    push ecx
    call collect_referring_elements
    add esp, 14h
    test al, al
    jne short referrers_12b
referrers_10f:
    lea ecx, [ebp - 28h]
    call destroy_element_vector
    mov eax, ebx
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr fs:[0], ecx
    pop ecx
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
referrers_12b:
    mov edi, dword ptr [ebp - 1ch]
    cmp edi, esi
    jle short referrers_10f
    mov ebx, dword ptr [ebp - 28h]
referrers_135:
    mov eax, dword ptr [ebx + esi*4]
    test eax, eax
    je short referrers_150
    push eax
    call new_python_element
    mov edx, dword ptr [ebp - 10h]
    push eax
    push edx
    call dword ptr [__imp_PyList_Append]
    add esp, 0ch
referrers_150:
    inc esi
    cmp esi, edi
    jl short referrers_135
    cmp dword ptr [ebp - 20h], 0
    jl short referrers_168
    test ebx, ebx
    je short referrers_168
    push ebx
    call free_element_buffer
    add esp, 4
referrers_168:
    mov eax, dword ptr [ebp - 10h]
    mov ecx, dword ptr [ebp - 0ch]
    mov dword ptr fs:[0], ecx
    pop ecx
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret
?FindReferringElements@@YAPAU_object@@PAVCDmElement@@PBD_N@Z ENDP
END

.686p
.xmm
.model flat
OPTION CASEMAP:NONE
EXTERN GetMaterial:NEAR
EXTERN GetSampleForSequence:NEAR
EXTERN FloatHalf:DWORD
EXTERN DefaultSequenceSample:DWORD
EXTERN ParticleSystemManager:DWORD
.code
PUBLIC ParticleProjectedContextUpdate
ParticleProjectedContextUpdate PROC
loc_000:
    push ebp
loc_001:
    mov ebp, esp
loc_003:
    sub esp, 054h
loc_006:
    push esi
loc_007:
    mov esi, dword ptr [ebp + 8]
loc_00a:
    mov dword ptr [ebp - 014h], ecx
loc_00d:
    mov ecx, dword ptr [esi + 060h]
loc_010:
    call GetMaterial
loc_015:
    mov dword ptr [ebp - 024h], eax
loc_018:
    mov eax, dword ptr [esi + 8]
loc_01b:
    mov dword ptr [ebp - 8], eax
loc_01e:
    mov eax, dword ptr [ebp + 0ch]
loc_021:
    xor ecx, ecx
loc_023:
    cmp byte ptr [eax + 010h], cl
loc_026:
    je near ptr loc_25f
loc_02c:
    xorps xmm0, xmm0
loc_02f:
    movss xmm4, dword ptr [FloatHalf]
loc_037:
    push ebx
loc_038:
    push edi
loc_039:
    xor edx, edx
loc_03b:
    mov edi, eax
loc_03d:
    mov dword ptr [ebp + 8], edx
loc_040:
    mov dword ptr [ebp - 4], edi
loc_043:
    cmp edx, dword ptr [esi + 044h]
loc_046:
    jl short loc_04f
loc_048:
    mov dword ptr [edi], ecx
loc_04a:
    jmp near ptr loc_240
loc_04f:
    mov eax, dword ptr [esi + 0158h]
loc_055:
    mov edi, dword ptr [esi + 0f8h]
loc_05b:
    mov ecx, edx
loc_05d:
    shr ecx, 2
loc_060:
    imul eax, ecx
loc_063:
    and edx, 3
loc_066:
    add eax, edx
loc_068:
    movss xmm1, dword ptr [edi + eax*4]
loc_06d:
    lea eax, [edi + eax*4]
loc_070:
    mov edi, dword ptr [esi + 0124h]
loc_076:
    movss dword ptr [ebp - 034h], xmm1
loc_07b:
    movss xmm1, dword ptr [eax + 010h]
loc_080:
    movss dword ptr [ebp - 030h], xmm1
loc_085:
    movss xmm1, dword ptr [eax + 020h]
loc_08a:
    mov eax, dword ptr [esi + 0184h]
loc_090:
    imul eax, ecx
loc_093:
    add eax, edx
loc_095:
    lea eax, [edi + eax*4]
loc_098:
    mov dword ptr [ebp - 028h], eax
loc_09b:
    mov eax, dword ptr [esi + 0174h]
loc_0a1:
    imul eax, ecx
loc_0a4:
    mov edi, dword ptr [esi + 0114h]
loc_0aa:
    add eax, edx
loc_0ac:
    lea eax, [edi + eax*4]
loc_0af:
    mov dword ptr [ebp - 010h], eax
loc_0b2:
    mov eax, dword ptr [esi + 0198h]
loc_0b8:
    mov edi, dword ptr [esi + 0138h]
loc_0be:
    imul eax, ecx
loc_0c1:
    add eax, edx
loc_0c3:
    lea eax, [edi + eax*4]
loc_0c6:
    mov edi, dword ptr [esi + 0110h]
loc_0cc:
    mov dword ptr [ebp - 0ch], eax
loc_0cf:
    mov eax, dword ptr [esi + 0170h]
loc_0d5:
    imul eax, ecx
loc_0d8:
    mov ebx, dword ptr [esi + 0104h]
loc_0de:
    add eax, edx
loc_0e0:
    lea edi, [edi + eax*4]
loc_0e3:
    mov eax, dword ptr [esi + 0164h]
loc_0e9:
    imul eax, ecx
loc_0ec:
    add eax, edx
loc_0ee:
    lea eax, [ebx + eax*4]
loc_0f1:
    mov ebx, dword ptr [esi + 0108h]
loc_0f7:
    mov dword ptr [ebp - 020h], eax
loc_0fa:
    mov eax, dword ptr [esi + 0168h]
loc_100:
    imul eax, ecx
loc_103:
    add eax, edx
loc_105:
    lea eax, [ebx + eax*4]
loc_108:
    mov ebx, dword ptr [esi + 012ch]
loc_10e:
    mov dword ptr [ebp - 01ch], eax
loc_111:
    mov eax, dword ptr [esi + 018ch]
loc_117:
    imul eax, ecx
loc_11a:
    add eax, edx
loc_11c:
    lea eax, [ebx + eax*4]
loc_11f:
    mov ebx, dword ptr [ebp - 8]
loc_122:
    mov dword ptr [ebp - 018h], eax
loc_125:
    movss dword ptr [ebp - 02ch], xmm1
loc_12a:
    mov eax, OFFSET DefaultSequenceSample
loc_12f:
    test ebx, ebx
loc_131:
    je short loc_161
loc_133:
    mov eax, dword ptr [esi + 017ch]
loc_139:
    imul eax, ecx
loc_13c:
    mov ecx, dword ptr [esi + 011ch]
loc_142:
    add eax, edx
loc_144:
    cvttss2si edx, dword ptr [ecx + eax*4]
loc_149:
    push edx
loc_14a:
    sub esp, 8
loc_14d:
    movss dword ptr [esp + 4], xmm0
loc_153:
    movss dword ptr [esp], xmm0
loc_158:
    push ebx
loc_159:
    call GetSampleForSequence
loc_15e:
    add esp, 010h
loc_161:
    movss xmm1, dword ptr [edi + 010h]
loc_166:
    movss xmm2, dword ptr [edi + 020h]
loc_16b:
    movss xmm3, dword ptr [edi]
loc_16f:
    mov ecx, dword ptr [ebp - 0ch]
loc_172:
    movss xmm0, dword ptr [ecx]
loc_176:
    mov edx, dword ptr [ebp - 010h]
loc_179:
    mulss xmm0, dword ptr [edx]
loc_17d:
    mov edi, dword ptr [ebp - 4]
loc_180:
    movss dword ptr [ebp - 04ch], xmm2
loc_185:
    movss dword ptr [ebp - 048h], xmm0
loc_18a:
    movss dword ptr [ebp - 054h], xmm3
loc_18f:
    movss dword ptr [ebp - 050h], xmm1
loc_194:
    movss xmm1, dword ptr [eax + 8]
loc_199:
    movss xmm0, dword ptr [eax + 0ch]
loc_19e:
    subss xmm0, dword ptr [eax + 4]
loc_1a3:
    movss xmm2, dword ptr [eax]
loc_1a7:
    movaps xmm5, xmm0
loc_1aa:
    addss xmm2, xmm1
loc_1ae:
    subss xmm1, dword ptr [eax]
loc_1b2:
    mov eax, dword ptr [ParticleSystemManager]
loc_1b7:
    movss dword ptr [ebp - 044h], xmm1
loc_1bc:
    movss dword ptr [ebp - 040h], xmm5
loc_1c1:
    mulss xmm0, xmm4
loc_1c5:
    movss dword ptr [ebp - 038h], xmm0
loc_1ca:
    mulss xmm2, xmm4
loc_1ce:
    movss dword ptr [ebp - 03ch], xmm2
loc_1d3:
    mov ecx, dword ptr [eax + 013ch]
loc_1d9:
    mov eax, dword ptr [ebp - 014h]
loc_1dc:
    mov eax, dword ptr [eax + 0a4h]
loc_1e2:
    push eax
loc_1e3:
    mov eax, dword ptr [ebp - 018h]
loc_1e6:
    movss xmm0, dword ptr [eax]
loc_1ea:
    mov edx, dword ptr [ecx]
loc_1ec:
    push edi
loc_1ed:
    mov edx, dword ptr [edx + 0a8h]
loc_1f3:
    push ecx
loc_1f4:
    movss dword ptr [esp], xmm0
loc_1f9:
    lea eax, [ebp - 044h]
loc_1fc:
    push eax
loc_1fd:
    lea eax, [ebp - 054h]
loc_200:
    push eax
loc_201:
    mov eax, dword ptr [ebp - 01ch]
loc_204:
    movss xmm0, dword ptr [eax]
loc_208:
    mov eax, dword ptr [ebp - 020h]
loc_20b:
    sub esp, 8
loc_20e:
    movss dword ptr [esp + 4], xmm0
loc_214:
    movss xmm0, dword ptr [eax]
loc_218:
    movss dword ptr [esp], xmm0
loc_21d:
    lea eax, [ebp - 034h]
loc_220:
    push eax
loc_221:
    mov eax, dword ptr [ebp - 024h]
loc_224:
    push eax
loc_225:
    mov eax, dword ptr [ebp - 028h]
loc_228:
    mov eax, dword ptr [eax]
loc_22a:
    push eax
loc_22b:
    call edx
loc_22d:
    movss xmm4, dword ptr [FloatHalf]
loc_235:
    xorps xmm0, xmm0
loc_238:
    mov eax, dword ptr [ebp + 0ch]
loc_23b:
    mov edx, dword ptr [ebp + 8]
loc_23e:
    xor ecx, ecx
loc_240:
    inc edx
loc_241:
    add edi, 4
loc_244:
    mov dword ptr [ebp + 8], edx
loc_247:
    mov dword ptr [ebp - 4], edi
loc_24a:
    cmp edx, 4
loc_24d:
    jl near ptr loc_043
loc_253:
    pop edi
loc_254:
    pop ebx
loc_255:
    mov byte ptr [eax + 010h], cl
loc_258:
    pop esi
loc_259:
    mov esp, ebp
loc_25b:
    pop ebp
loc_25c:
    ret 8
loc_25f:
    mov dword ptr [eax], ecx
loc_261:
    mov dword ptr [eax + 4], ecx
loc_264:
    mov dword ptr [eax + 8], ecx
loc_267:
    mov dword ptr [eax + 0ch], ecx
loc_26a:
    mov byte ptr [eax + 010h], cl
loc_26d:
    pop esi
loc_26e:
    mov esp, ebp
loc_270:
    pop ebp
loc_271:
    ret 8
ParticleProjectedContextUpdate ENDP
END

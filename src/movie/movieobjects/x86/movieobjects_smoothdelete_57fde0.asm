; Vector SmoothDeleteUsingTimeSelection
.686p
.xmm
.model flat
OPTION CASEMAP:NONE
OPTION DOTNAME
GetVectorValue TEXTEQU <?GetValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@VDmeTime_t@@@Z>
EXTERN GetVectorValue:NEAR
SampleVectorBezier TEXTEQU <_MovieObjectsSampleVectorBezier>
EXTERN SampleVectorBezier:NEAR
InsertVectorBefore TEXTEQU <?InsertBefore@?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAEHHABVVector@@@Z>
EXTERN InsertVectorBefore:NEAR
MultiplyTimeFloat TEXTEQU <??XDmeTime_t@@QAE?AV0@M@Z>
EXTERN MultiplyTimeFloat:NEAR
GrowTimeStorage TEXTEQU <?Grow@?$CUtlMemory@VDmeTime_t@@H@@QAEXH@Z>
EXTERN GrowTimeStorage:NEAR
MoveBytes TEXTEQU <?_V_memmove@@YAXPAXPBXH@Z>
EXTERN MoveBytes:NEAR
FractionOfTime TEXTEQU <?GetFractionOfTimeBetween@@YAMVDmeTime_t@@00_N@Z>
EXTERN FractionOfTime:NEAR
CheckCookie TEXTEQU <@__security_check_cookie@4>
EXTERN CheckCookie:NEAR
SecurityCookie TEXTEQU <___security_cookie>
EXTERN SecurityCookie:DWORD
ComputeScaledTangent TEXTEQU <?ComputeScaledTangent@@YA?AVVector@@V1@00HHHH@Z>
EXTERN ComputeScaledTangent:NEAR
GetVectorKeyValue TEXTEQU <?GetKeyValue@?$CDmeTypedLogLayer@VVector@@@@QBEABVVector@@H@Z>
EXTERN GetVectorKeyValue:NEAR
GrowVectorStorage TEXTEQU <?Grow@?$CUtlMemory@VVector@@H@@QAEXH@Z>
EXTERN GrowVectorStorage:NEAR
InsertMultipleVectors TEXTEQU <?InsertMultipleBefore@?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAEHHH@Z>
EXTERN InsertMultipleVectors:NEAR
SwapVectorArray TEXTEQU <?SwapArray@?$CDmaArrayBase@VVector@@V?$CDmaDataInternal@V?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@@@@QAEXAAV?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@Z>
EXTERN SwapVectorArray:NEAR
SetAllVectorKeys TEXTEQU <?SetAllKeys@?$CDmeTypedLogLayer@VVector@@@@QAEXABV?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@ABV?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@@Z>
EXTERN SetAllVectorKeys:NEAR
DestroyVectorArray TEXTEQU <??1?$CUtlVector@VVector@@V?$CUtlMemory@VVector@@H@@@@QAE@XZ>
EXTERN DestroyVectorArray:NEAR
DestroyTimeArray TEXTEQU <??1?$CUtlVector@VDmeTime_t@@V?$CUtlMemory@VDmeTime_t@@H@@@@QAE@XZ>
EXTERN DestroyTimeArray:NEAR
EXTERN __imp__g_pMemAlloc:DWORD
real_0001 SEGMENT DWORD READONLY 'DATA'
__real@38d1b717 DD 038D1B717h
real_0001 ENDS
real_005 SEGMENT DWORD READONLY 'DATA'
__real@3d4ccccd DD 03D4CCCCDh
real_005 ENDS
real_one SEGMENT DWORD READONLY 'DATA'
__real@3f800000 DD 03F800000h
real_one ENDS
real_half_double SEGMENT DWORD READONLY 'DATA'
__real@3fe0000000000000 DQ 03FE0000000000000h
real_half_double ENDS
real_half SEGMENT DWORD READONLY 'DATA'
__real@3f000000 DD 03F000000h
real_half ENDS
real_three SEGMENT DWORD READONLY 'DATA'
__real@40400000 DD 040400000h
real_three ENDS
real_third_a SEGMENT DWORD READONLY 'DATA'
__real@3fd5555560000000 DQ 03FD5555560000000h
real_third_a ENDS
real_twothirds_a SEGMENT DWORD READONLY 'DATA'
__real@3fe5555550000000 DQ 03FE5555550000000h
real_twothirds_a ENDS
real_twothirds_b SEGMENT DWORD READONLY 'DATA'
__real@3fe5555560000000 DQ 03FE5555560000000h
real_twothirds_b ENDS
real_third_b SEGMENT DWORD READONLY 'DATA'
__real@3fd5555540000000 DQ 03FD5555540000000h
real_third_b ENDS
.code
PUBLIC _MovieObjectsVectorSmoothDelete
_MovieObjectsVectorSmoothDelete PROC
L1057FDE0:
    push ebp
L1057FDE1:
    mov ebp, esp
L1057FDE3:
    sub esp, 0f8h
L1057FDE9:
    mov eax, dword ptr [SecurityCookie]
L1057FDEE:
    xor eax, ebp
L1057FDF0:
    mov dword ptr [ebp - 4], eax
L1057FDF3:
    mov ecx, dword ptr [ebp + 014h]
L1057FDF6:
    mov eax, dword ptr [ebp + 018h]
L1057FDF9:
    push ebx
L1057FDFA:
    push esi
L1057FDFB:
    mov esi, dword ptr [ebp + 010h]
L1057FDFE:
    push edi
L1057FDFF:
    mov edi, dword ptr [ebp + 8]
L1057FE02:
    mov dword ptr [ebp - 0d4h], ecx
L1057FE08:
    mov dword ptr [ebp - 0dch], eax
L1057FE0E:
    test esi, esi
L1057FE10:
    je near ptr L10580E56
L1057FE16:
    test ecx, ecx
L1057FE18:
    je near ptr L10580E56
L1057FE1E:
    cmp dword ptr [esi + 074h], 2
L1057FE22:
    jl near ptr L10580E56
L1057FE28:
    cmp byte ptr [edi + 044h], 0
L1057FE2C:
    je short L1057FE55
L1057FE2E:
    cmp byte ptr [edi + 045h], 0
L1057FE32:
    je short L1057FE55
L1057FE34:
    test eax, eax
L1057FE36:
    je short L1057FE3A
L1057FE38:
    mov esi, eax
L1057FE3A:
    mov eax, dword ptr [ecx]
L1057FE3C:
    mov edx, dword ptr [eax + 038h]
L1057FE3F:
    push esi
L1057FE40:
    call edx
L1057FE42:
    pop edi
L1057FE43:
    pop esi
L1057FE44:
    pop ebx
L1057FE45:
    mov ecx, dword ptr [ebp - 4]
L1057FE48:
    xor ecx, ebp
L1057FE4A:
    call CheckCookie
L1057FE4F:
    mov esp, ebp
L1057FE51:
    pop ebp
L1057FE52:
    ret 01ch
L1057FE55:
    mov ecx, dword ptr [ebp + 01ch]
L1057FE58:
    mov ebx, dword ptr [edi]
L1057FE5A:
    lea eax, [edi + 0ch]
L1057FE5D:
    mov dword ptr [ebp - 0e0h], eax
L1057FE63:
    mov eax, dword ptr [eax]
L1057FE65:
    mov dword ptr [ebp - 05ch], eax
L1057FE68:
    lea eax, [ecx + ebx]
L1057FE6B:
    push eax
L1057FE6C:
    mov ecx, esi
L1057FE6E:
    call GetVectorValue
L1057FE73:
    movq xmm0, qword ptr [eax]
L1057FE77:
    mov edx, dword ptr [eax + 8]
L1057FE7A:
    mov eax, dword ptr [ebp + 01ch]
L1057FE7D:
    add eax, dword ptr [ebp - 05ch]
L1057FE80:
    mov ecx, esi
L1057FE82:
    push eax
L1057FE83:
    movq qword ptr [ebp - 0b0h], xmm0
L1057FE8B:
    mov dword ptr [ebp - 0a8h], edx
L1057FE91:
    call GetVectorValue
L1057FE96:
    movq xmm0, qword ptr [eax]
L1057FE9A:
    mov edx, dword ptr [eax + 8]
L1057FE9D:
    lea eax, [edi + 4]
L1057FEA0:
    mov dword ptr [ebp - 058h], eax
L1057FEA3:
    mov eax, dword ptr [eax]
L1057FEA5:
    add eax, dword ptr [ebp + 01ch]
L1057FEA8:
    mov ecx, esi
L1057FEAA:
    push eax
L1057FEAB:
    movq qword ptr [ebp - 0ech], xmm0
L1057FEB3:
    mov dword ptr [ebp - 0e4h], edx
L1057FEB9:
    call GetVectorValue
L1057FEBE:
    movq xmm0, qword ptr [eax]
L1057FEC2:
    mov eax, dword ptr [eax + 8]
L1057FEC5:
    mov dword ptr [ebp - 0f0h], eax
L1057FECB:
    lea eax, [edi + 8]
L1057FECE:
    mov dword ptr [ebp - 0a4h], eax
L1057FED4:
    mov eax, dword ptr [eax]
L1057FED6:
    add eax, dword ptr [ebp + 01ch]
L1057FED9:
    mov ecx, esi
L1057FEDB:
    push eax
L1057FEDC:
    movq qword ptr [ebp - 0f8h], xmm0
L1057FEE4:
    call GetVectorValue
L1057FEE9:
    mov ecx, dword ptr [eax + 8]
L1057FEEC:
    mov edx, dword ptr [__imp__g_pMemAlloc]
L1057FEF2:
    movq xmm0, qword ptr [eax]
L1057FEF6:
    mov dword ptr [ebp - 0c8h], ecx
L1057FEFC:
    mov ecx, dword ptr [edx]
L1057FEFE:
    mov eax, dword ptr [ecx]
L1057FF00:
    mov edx, dword ptr [eax + 4]
L1057FF03:
    push 020h
L1057FF05:
    movq qword ptr [ebp - 0d0h], xmm0
L1057FF0D:
    mov dword ptr [ebp - 06ch], 8
L1057FF14:
    mov dword ptr [ebp - 068h], 0
L1057FF1B:
    call edx
L1057FF1D:
    xor ecx, ecx
L1057FF1F:
    mov dword ptr [ebp - 070h], eax
L1057FF22:
    mov dword ptr [ebp - 060h], eax
L1057FF25:
    mov eax, dword ptr [__imp__g_pMemAlloc]
L1057FF2A:
    mov dword ptr [ebp - 064h], ecx
L1057FF2D:
    mov dword ptr [ebp - 0bch], ecx
L1057FF33:
    mov ecx, dword ptr [eax]
L1057FF35:
    mov edx, dword ptr [ecx]
L1057FF37:
    mov eax, dword ptr [edx + 4]
L1057FF3A:
    push 060h
L1057FF3C:
    mov dword ptr [ebp - 0c0h], 8
L1057FF46:
    call eax
L1057FF48:
    mov ecx, dword ptr [ebp + 0ch]
L1057FF4B:
    movss xmm0, dword ptr [__real@40400000]
L1057FF53:
    push ecx
L1057FF54:
    lea edx, [ebp - 048h]
L1057FF57:
    mov dword ptr [ebp - 094h], ecx
L1057FF5D:
    movss dword ptr [esp], xmm0
L1057FF62:
    push edx
L1057FF63:
    lea ecx, [ebp - 094h]
L1057FF69:
    mov dword ptr [ebp - 0c4h], eax
L1057FF6F:
    mov dword ptr [ebp - 0b8h], 0
L1057FF79:
    mov dword ptr [ebp - 0b4h], eax
L1057FF7F:
    call MultiplyTimeFloat
L1057FF84:
    mov eax, dword ptr [ebp - 058h]
L1057FF87:
    mov ecx, dword ptr [eax]
L1057FF89:
    cmp ecx, dword ptr [edi]
L1057FF8B:
    jle near ptr L1058050B
L1057FF91:
    cmp byte ptr [edi + 044h], 0
L1057FF95:
    jne near ptr L1058050B
L1057FF9B:
    mov edx, dword ptr [ebp + 0ch]
L1057FF9E:
    lea eax, [edx + ebx - 1]
L1057FFA2:
    lea ecx, [ebx + 2]
L1057FFA5:
    mov dword ptr [ebp - 04ch], eax
L1057FFA8:
    cmp eax, ecx
L1057FFAA:
    jg short L1057FFAF
L1057FFAC:
    mov dword ptr [ebp - 04ch], ecx
L1057FFAF:
    mov ecx, dword ptr [ebp + 01ch]
L1057FFB2:
    lea eax, [ebp - 04ch]
L1057FFB5:
    mov eax, dword ptr [eax]
L1057FFB7:
    mov dword ptr [ebp - 04ch], eax
L1057FFBA:
    lea eax, [ecx + ebx + 1]
L1057FFBE:
    push eax
L1057FFBF:
    mov ecx, esi
L1057FFC1:
    call GetVectorValue
L1057FFC6:
    movq xmm0, qword ptr [eax]
L1057FFCA:
    mov edx, dword ptr [eax + 8]
L1057FFCD:
    mov eax, dword ptr [ebp + 01ch]
L1057FFD0:
    add eax, dword ptr [ebp - 04ch]
L1057FFD3:
    mov ecx, esi
L1057FFD5:
    push eax
L1057FFD6:
    movq qword ptr [ebp - 010h], xmm0
L1057FFDB:
    mov dword ptr [ebp - 8], edx
L1057FFDE:
    call GetVectorValue
L1057FFE3:
    movq xmm0, qword ptr [eax]
L1057FFE7:
    mov ecx, dword ptr [ebp - 058h]
L1057FFEA:
    mov edx, dword ptr [eax + 8]
L1057FFED:
    movd xmm1, dword ptr [edi]
L1057FFF1:
    movq qword ptr [ebp - 07ch], xmm0
L1057FFF6:
    movd xmm0, dword ptr [ecx]
L1057FFFA:
    mov ecx, dword ptr [ebp - 094h]
L10580000:
    cvtdq2pd xmm0, xmm0
L10580004:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L1058000C:
    cvtdq2pd xmm1, xmm1
L10580010:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L10580018:
    mov dword ptr [ebp - 074h], edx
L1058001B:
    addsd xmm0, xmm1
L1058001F:
    cvttsd2si edx, xmm0
L10580023:
    add ecx, ebx
L10580025:
    mov dword ptr [ebp - 054h], edx
L10580028:
    cmp edx, ecx
L1058002A:
    jge short L10580031
L1058002C:
    lea ecx, [ebp - 054h]
L1058002F:
    jmp short L10580037
L10580031:
    mov dword ptr [ebp - 050h], ecx
L10580034:
    lea ecx, [ebp - 050h]
L10580037:
    mov ecx, dword ptr [ecx]
L10580039:
    mov edx, dword ptr [ebp - 04ch]
L1058003C:
    movq xmm0, qword ptr [eax]
L10580040:
    mov eax, dword ptr [eax + 8]
L10580043:
    push ecx
L10580044:
    push edx
L10580045:
    mov edx, dword ptr [ebp - 0a8h]
L1058004B:
    mov dword ptr [ebp - 050h], ecx
L1058004E:
    lea ecx, [ebx + 1]
L10580051:
    push ecx
L10580052:
    push ebx
L10580053:
    sub esp, 0ch
L10580056:
    mov ecx, esp
L10580058:
    movq qword ptr [ecx], xmm0
L1058005C:
    movq xmm0, qword ptr [ebp - 010h]
L10580061:
    mov dword ptr [ecx + 8], eax
L10580064:
    mov ecx, dword ptr [ebp - 8]
L10580067:
    sub esp, 0ch
L1058006A:
    mov eax, esp
L1058006C:
    movq qword ptr [eax], xmm0
L10580070:
    movq xmm0, qword ptr [ebp - 0b0h]
L10580078:
    mov dword ptr [eax + 8], ecx
L1058007B:
    sub esp, 0ch
L1058007E:
    mov eax, esp
L10580080:
    movq qword ptr [eax], xmm0
L10580084:
    mov dword ptr [eax + 8], edx
L10580087:
    lea eax, [ebp - 0a0h]
L1058008D:
    push eax
L1058008E:
    call ComputeScaledTangent
L10580093:
    mov ecx, dword ptr [ebp - 054h]
L10580096:
    movss xmm4, dword ptr [ebp - 0a8h]
L1058009E:
    movss xmm5, dword ptr [ebp - 0ach]
L105800A6:
    movss xmm6, dword ptr [ebp - 0b0h]
L105800AE:
    add esp, 038h
L105800B1:
    cmp dword ptr [ebp - 050h], ecx
L105800B4:
    jge near ptr L105802E7
L105800BA:
    mov eax, dword ptr [ebp - 04ch]
L105800BD:
    movss xmm2, dword ptr [ebp - 074h]
L105800C2:
    subss xmm2, dword ptr [ebp - 8]
L105800C7:
    movss xmm0, dword ptr [ebp - 07ch]
L105800CC:
    subss xmm0, dword ptr [ebp - 010h]
L105800D1:
    movss xmm7, dword ptr [__real@38d1b717]
L105800D9:
    movss xmm1, dword ptr [ebp - 078h]
L105800DE:
    subss xmm1, dword ptr [ebp - 0ch]
L105800E3:
    lea ecx, [ebx + 1]
L105800E6:
    movss dword ptr [ebp - 8], xmm2
L105800EB:
    movss xmm2, dword ptr [__real@3f800000]
L105800F3:
    sub eax, ecx
L105800F5:
    xorps xmm3, xmm3
L105800F8:
    cvtsi2ss xmm3, eax
L105800FC:
    mulss xmm3, xmm7
L10580100:
    divss xmm2, xmm3
L10580104:
    mulss xmm0, xmm2
L10580108:
    movss dword ptr [ebp - 07ch], xmm0
L1058010D:
    movss xmm0, dword ptr [ebp - 8]
L10580112:
    mulss xmm1, xmm2
L10580116:
    mulss xmm0, xmm2
L1058011A:
    movss dword ptr [ebp - 078h], xmm1
L1058011F:
    movss dword ptr [ebp - 074h], xmm0
L10580124:
    mov eax, dword ptr [ebp - 050h]
L10580127:
    add eax, dword ptr [edi + 018h]
L1058012A:
    cmp dword ptr [ebp - 054h], eax
L1058012D:
    jge short L10580134
L1058012F:
    lea eax, [ebp - 054h]
L10580132:
    jmp short L10580140
L10580134:
    mov dword ptr [ebp - 0d8h], eax
L1058013A:
    lea eax, [ebp - 0d8h]
L10580140:
    mov eax, dword ptr [eax]
L10580142:
    movss xmm1, dword ptr [ebp - 07ch]
L10580147:
    movss xmm2, dword ptr [ebp - 078h]
L1058014C:
    movss xmm3, dword ptr [ebp - 074h]
L10580151:
    xorps xmm0, xmm0
L10580154:
    mov ecx, eax
L10580156:
    sub ecx, ebx
L10580158:
    cvtsi2ss xmm0, ecx
L1058015C:
    mulss xmm0, xmm7
L10580160:
    mulss xmm1, xmm0
L10580164:
    mulss xmm2, xmm0
L10580168:
    mulss xmm3, xmm0
L1058016C:
    movaps xmm0, xmm6
L1058016F:
    addss xmm0, xmm1
L10580173:
    movss dword ptr [ebp - 090h], xmm0
L1058017B:
    mov dword ptr [ebp - 048h], eax
L1058017E:
    add eax, dword ptr [ebp + 01ch]
L10580181:
    movaps xmm0, xmm5
L10580184:
    addss xmm0, xmm2
L10580188:
    movss dword ptr [ebp - 08ch], xmm0
L10580190:
    movaps xmm0, xmm4
L10580193:
    addss xmm0, xmm3
L10580197:
    push eax
L10580198:
    mov ecx, esi
L1058019A:
    movss dword ptr [ebp - 088h], xmm0
L105801A2:
    call GetVectorValue
L105801A7:
    movq xmm0, qword ptr [eax]
L105801AB:
    mov eax, dword ptr [eax + 8]
L105801AE:
    movss xmm6, dword ptr [ebp - 0b0h]
L105801B6:
    movss xmm5, dword ptr [ebp - 0ach]
L105801BE:
    movss xmm4, dword ptr [ebp - 0a8h]
L105801C6:
    movss xmm7, dword ptr [__real@38d1b717]
L105801CE:
    movq qword ptr [ebp - 010h], xmm0
L105801D3:
    movss xmm1, dword ptr [ebp - 010h]
L105801D8:
    movss xmm0, dword ptr [ebp - 0ch]
L105801DD:
    subss xmm0, xmm5
L105801E1:
    mulss xmm0, xmm0
L105801E5:
    mov dword ptr [ebp - 8], eax
L105801E8:
    movss xmm2, dword ptr [ebp - 8]
L105801ED:
    subss xmm1, xmm6
L105801F1:
    subss xmm2, xmm4
L105801F5:
    mulss xmm1, xmm1
L105801F9:
    addss xmm0, xmm1
L105801FD:
    mulss xmm2, xmm2
L10580201:
    addss xmm0, xmm2
L10580205:
    mulss xmm0, dword ptr [__real@3d4ccccd]
L1058020D:
    mulss xmm0, dword ptr [__real@3d4ccccd]
L10580215:
    comiss xmm0, xmm7
L10580218:
    jbe short L10580221
L1058021A:
    movss dword ptr [ebp - 04ch], xmm0
L1058021F:
    jmp short L10580226
L10580221:
    movss dword ptr [ebp - 04ch], xmm7
L10580226:
    movss xmm1, dword ptr [ebp - 090h]
L1058022E:
    movss xmm2, dword ptr [ebp - 08ch]
L10580236:
    movss xmm3, dword ptr [ebp - 088h]
L1058023E:
    movss xmm0, dword ptr [ebp - 04ch]
L10580243:
    subss xmm2, xmm5
L10580247:
    subss xmm1, xmm6
L1058024B:
    mulss xmm2, xmm2
L1058024F:
    subss xmm3, xmm4
L10580253:
    mulss xmm1, xmm1
L10580257:
    addss xmm2, xmm1
L1058025B:
    mulss xmm3, xmm3
L1058025F:
    addss xmm2, xmm3
L10580263:
    comiss xmm0, xmm2
L10580266:
    ja short L105802A8
L10580268:
    movss xmm1, dword ptr [ebp - 090h]
L10580270:
    movss xmm2, dword ptr [ebp - 08ch]
L10580278:
    subss xmm2, dword ptr [ebp - 0ch]
L1058027D:
    subss xmm1, dword ptr [ebp - 010h]
L10580282:
    movss xmm3, dword ptr [ebp - 088h]
L1058028A:
    subss xmm3, dword ptr [ebp - 8]
L1058028F:
    mulss xmm2, xmm2
L10580293:
    mulss xmm1, xmm1
L10580297:
    addss xmm2, xmm1
L1058029B:
    mulss xmm3, xmm3
L1058029F:
    addss xmm2, xmm3
L105802A3:
    comiss xmm0, xmm2
L105802A6:
    jbe short L105802E7
L105802A8:
    movss xmm0, dword ptr [ebp - 090h]
L105802B0:
    mov eax, dword ptr [ebp - 048h]
L105802B3:
    movss dword ptr [ebp - 0a0h], xmm0
L105802BB:
    movss xmm0, dword ptr [ebp - 08ch]
L105802C3:
    movss dword ptr [ebp - 09ch], xmm0
L105802CB:
    movss xmm0, dword ptr [ebp - 088h]
L105802D3:
    mov dword ptr [ebp - 050h], eax
L105802D6:
    movss dword ptr [ebp - 098h], xmm0
L105802DE:
    cmp eax, dword ptr [ebp - 054h]
L105802E1:
    jl near ptr L10580124
L105802E7:
    mov ecx, dword ptr [ebp - 050h]
L105802EA:
    mov al, byte ptr [edi + 045h]
L105802ED:
    mov dword ptr [ebp - 010h], ecx
L105802F0:
    mov ecx, dword ptr [ebp - 058h]
L105802F3:
    mov dword ptr [ebp - 014h], ebx
L105802F6:
    test al, al
L105802F8:
    je short L1058032A
L105802FA:
    movd xmm0, dword ptr [ecx]
L105802FE:
    movd xmm1, dword ptr [edi]
L10580302:
    cvtdq2pd xmm0, xmm0
L10580306:
    mulsd xmm0, qword ptr [__real@3fe5555560000000]
L1058030E:
    cvtdq2pd xmm1, xmm1
L10580312:
    mulsd xmm1, qword ptr [__real@3fd5555540000000]
L1058031A:
    addsd xmm0, xmm1
L1058031E:
    cvttsd2si edx, xmm0
L10580322:
    mov dword ptr [ebp - 048h], edx
L10580325:
    lea edx, [ebp - 048h]
L10580328:
    jmp short L1058032C
L1058032A:
    mov edx, ecx
L1058032C:
    mov edx, dword ptr [edx]
L1058032E:
    mov dword ptr [ebp - 0ch], edx
L10580331:
    test al, al
L10580333:
    jne short L10580361
L10580335:
    mov edx, dword ptr [ebp - 0a4h]
L1058033B:
    movd xmm1, dword ptr [ecx]
L1058033F:
    movd xmm0, dword ptr [edx]
L10580343:
    cvtdq2pd xmm0, xmm0
L10580347:
    cvtdq2pd xmm1, xmm1
L1058034B:
    addsd xmm0, xmm1
L1058034F:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L10580357:
    cvttsd2si ecx, xmm0
L1058035B:
    mov dword ptr [ebp - 048h], ecx
L1058035E:
    lea ecx, [ebp - 048h]
L10580361:
    movss xmm0, dword ptr [ebp - 0a0h]
L10580369:
    mov edx, dword ptr [ecx]
L1058036B:
    movss dword ptr [ebp - 038h], xmm0
L10580370:
    movss xmm0, dword ptr [ebp - 09ch]
L10580378:
    movss dword ptr [ebp - 044h], xmm6
L1058037D:
    movss xmm6, dword ptr [ebp - 0f0h]
L10580385:
    movss dword ptr [ebp - 040h], xmm5
L1058038A:
    movss xmm5, dword ptr [ebp - 0f4h]
L10580392:
    movss dword ptr [ebp - 03ch], xmm4
L10580397:
    movss xmm4, dword ptr [ebp - 0f8h]
L1058039F:
    movss dword ptr [ebp - 034h], xmm0
L105803A4:
    movss xmm0, dword ptr [ebp - 098h]
L105803AC:
    mov dword ptr [ebp - 8], edx
L105803AF:
    movss dword ptr [ebp - 030h], xmm0
L105803B4:
    movss dword ptr [ebp - 02ch], xmm4
L105803B9:
    movss dword ptr [ebp - 028h], xmm5
L105803BE:
    movss dword ptr [ebp - 024h], xmm6
L105803C3:
    test al, al
L105803C5:
    je short L105803CF
L105803C7:
    lea eax, [ebp - 0f8h]
L105803CD:
    jmp short L10580425
L105803CF:
    movss xmm3, dword ptr [__real@3f000000]
L105803D7:
    movss xmm0, dword ptr [ebp - 0d0h]
L105803DF:
    movss xmm1, dword ptr [ebp - 0cch]
L105803E7:
    movss xmm2, dword ptr [ebp - 0c8h]
L105803EF:
    mulss xmm4, xmm3
L105803F3:
    mulss xmm5, xmm3
L105803F7:
    mulss xmm6, xmm3
L105803FB:
    mulss xmm0, xmm3
L105803FF:
    mulss xmm1, xmm3
L10580403:
    mulss xmm2, xmm3
L10580407:
    addss xmm0, xmm4
L1058040B:
    addss xmm1, xmm5
L1058040F:
    addss xmm2, xmm6
L10580413:
    movss dword ptr [ebp - 07ch], xmm0
L10580418:
    movss dword ptr [ebp - 078h], xmm1
L1058041D:
    movss dword ptr [ebp - 074h], xmm2
L10580422:
    lea eax, [ebp - 07ch]
L10580425:
    cmp byte ptr [ebp + 020h], 0
L10580429:
    movss xmm0, dword ptr [eax]
L1058042D:
    movss dword ptr [ebp - 020h], xmm0
L10580432:
    movss xmm0, dword ptr [eax + 4]
L10580437:
    movss dword ptr [ebp - 01ch], xmm0
L1058043C:
    movss xmm0, dword ptr [eax + 8]
L10580441:
    movss dword ptr [ebp - 018h], xmm0
L10580446:
    jne short L1058046C
L10580448:
    lea edx, [ebp - 0c4h]
L1058044E:
    push edx
L1058044F:
    lea eax, [ebp - 070h]
L10580452:
    push eax
L10580453:
    mov eax, dword ptr [ebp + 0ch]
L10580456:
    lea ecx, [ebp - 044h]
L10580459:
    push ecx
L1058045A:
    lea edx, [ebp - 014h]
L1058045D:
    push edx
L1058045E:
    push eax
L1058045F:
    call SampleVectorBezier
L10580464:
    add esp, 014h
L10580467:
    jmp near ptr L1058053E
L1058046C:
    mov ecx, dword ptr [ebp - 070h]
L1058046F:
    mov dword ptr [ebp - 064h], 4
L10580476:
    mov dword ptr [ebp - 060h], ecx
L10580479:
    test ecx, ecx
L1058047B:
    je short L1058047F
L1058047D:
    mov dword ptr [ecx], ebx
L1058047F:
    lea eax, [ecx + 4]
L10580482:
    test eax, eax
L10580484:
    je short L1058048B
L10580486:
    mov ebx, dword ptr [ebp - 050h]
L10580489:
    mov dword ptr [eax], ebx
L1058048B:
    lea eax, [ecx + 8]
L1058048E:
    test eax, eax
L10580490:
    je short L10580497
L10580492:
    mov ebx, dword ptr [ebp - 0ch]
L10580495:
    mov dword ptr [eax], ebx
L10580497:
    lea eax, [ecx + 0ch]
L1058049A:
    test eax, eax
L1058049C:
    je short L105804A0
L1058049E:
    mov dword ptr [eax], edx
L105804A0:
    mov eax, dword ptr [ebp - 0c4h]
L105804A6:
    mov dword ptr [ebp - 0b8h], 4
L105804B0:
    mov dword ptr [ebp - 0b4h], eax
L105804B6:
    test eax, eax
L105804B8:
    je short L105804C9
L105804BA:
    movq xmm0, qword ptr [ebp - 044h]
L105804BF:
    mov edx, dword ptr [ebp - 03ch]
L105804C2:
    movq qword ptr [eax], xmm0
L105804C6:
    mov dword ptr [eax + 8], edx
L105804C9:
    lea edx, [eax + 0ch]
L105804CC:
    test edx, edx
L105804CE:
    je short L105804DF
L105804D0:
    movq xmm0, qword ptr [ebp - 038h]
L105804D5:
    mov ebx, dword ptr [ebp - 030h]
L105804D8:
    movq qword ptr [edx], xmm0
L105804DC:
    mov dword ptr [edx + 8], ebx
L105804DF:
    lea edx, [eax + 018h]
L105804E2:
    test edx, edx
L105804E4:
    je short L105804F5
L105804E6:
    movq xmm0, qword ptr [ebp - 02ch]
L105804EB:
    mov ebx, dword ptr [ebp - 024h]
L105804EE:
    movq qword ptr [edx], xmm0
L105804F2:
    mov dword ptr [edx + 8], ebx
L105804F5:
    add eax, 024h
L105804F8:
    je short L10580541
L105804FA:
    movq xmm0, qword ptr [ebp - 020h]
L105804FF:
    mov edx, dword ptr [ebp - 018h]
L10580502:
    movq qword ptr [eax], xmm0
L10580506:
    mov dword ptr [eax + 8], edx
L10580509:
    jmp short L10580541
L1058050B:
    mov eax, dword ptr [ebp - 070h]
L1058050E:
    mov dword ptr [ebp - 064h], 1
L10580515:
    mov dword ptr [ebp - 060h], eax
L10580518:
    test eax, eax
L1058051A:
    je short L1058051E
L1058051C:
    mov dword ptr [eax], ebx
L1058051E:
    cmp byte ptr [edi + 044h], 0
L10580522:
    lea eax, [ebp - 0d0h]
L10580528:
    jne short L10580530
L1058052A:
    lea eax, [ebp - 0b0h]
L10580530:
    push eax
L10580531:
    push 0
L10580533:
    lea ecx, [ebp - 0c4h]
L10580539:
    call InsertVectorBefore
L1058053E:
    mov ecx, dword ptr [ebp - 070h]
L10580541:
    mov eax, dword ptr [ebp - 0e0h]
L10580547:
    mov edx, dword ptr [eax]
L10580549:
    mov eax, dword ptr [ebp - 0a4h]
L1058054F:
    cmp edx, dword ptr [eax]
L10580551:
    jle near ptr L10580BE6
L10580557:
    cmp byte ptr [edi + 045h], 0
L1058055B:
    jne near ptr L10580BE6
L10580561:
    mov eax, dword ptr [ebp - 05ch]
L10580564:
    lea ecx, [eax - 1]
L10580567:
    sub eax, dword ptr [ebp + 0ch]
L1058056A:
    mov dword ptr [ebp - 04ch], ecx
L1058056D:
    inc eax
L1058056E:
    dec ecx
L1058056F:
    mov dword ptr [ebp - 048h], eax
L10580572:
    cmp eax, ecx
L10580574:
    jl short L10580579
L10580576:
    mov dword ptr [ebp - 048h], ecx
L10580579:
    lea eax, [ebp - 048h]
L1058057C:
    mov ebx, dword ptr [eax]
L1058057E:
    mov eax, dword ptr [ebp - 04ch]
L10580581:
    add eax, dword ptr [ebp + 01ch]
L10580584:
    mov ecx, esi
L10580586:
    push eax
L10580587:
    call GetVectorValue
L1058058C:
    movq xmm0, qword ptr [eax]
L10580590:
    mov eax, dword ptr [eax + 8]
L10580593:
    mov ecx, dword ptr [ebp + 01ch]
L10580596:
    mov dword ptr [ebp - 098h], eax
L1058059C:
    lea eax, [ecx + ebx]
L1058059F:
    push eax
L105805A0:
    mov ecx, esi
L105805A2:
    movq qword ptr [ebp - 0a0h], xmm0
L105805AA:
    call GetVectorValue
L105805AF:
    mov edx, dword ptr [eax + 8]
L105805B2:
    movq xmm0, qword ptr [eax]
L105805B6:
    mov ecx, dword ptr [ebp - 0e0h]
L105805BC:
    movq qword ptr [ebp - 07ch], xmm0
L105805C1:
    movd xmm0, dword ptr [ecx]
L105805C5:
    mov ecx, dword ptr [ebp - 05ch]
L105805C8:
    sub ecx, dword ptr [ebp - 094h]
L105805CE:
    mov dword ptr [ebp - 074h], edx
L105805D1:
    mov edx, dword ptr [ebp - 0a4h]
L105805D7:
    movd xmm1, dword ptr [edx]
L105805DB:
    cvtdq2pd xmm0, xmm0
L105805DF:
    mulsd xmm0, qword ptr [__real@3fe5555550000000]
L105805E7:
    cvtdq2pd xmm1, xmm1
L105805EB:
    mulsd xmm1, qword ptr [__real@3fd5555560000000]
L105805F3:
    addsd xmm0, xmm1
L105805F7:
    cvttsd2si edx, xmm0
L105805FB:
    mov dword ptr [ebp - 050h], edx
L105805FE:
    cmp edx, ecx
L10580600:
    jle short L10580607
L10580602:
    lea ecx, [ebp - 050h]
L10580605:
    jmp short L1058060D
L10580607:
    mov dword ptr [ebp - 048h], ecx
L1058060A:
    lea ecx, [ebp - 048h]
L1058060D:
    mov ecx, dword ptr [ecx]
L1058060F:
    mov edx, dword ptr [ebp - 05ch]
L10580612:
    movq xmm0, qword ptr [eax]
L10580616:
    mov eax, dword ptr [eax + 8]
L10580619:
    push ecx
L1058061A:
    push ebx
L1058061B:
    mov dword ptr [ebp - 054h], ecx
L1058061E:
    mov ecx, dword ptr [ebp - 04ch]
L10580621:
    push ecx
L10580622:
    push edx
L10580623:
    mov edx, dword ptr [ebp - 0e4h]
L10580629:
    sub esp, 0ch
L1058062C:
    mov ecx, esp
L1058062E:
    movq qword ptr [ecx], xmm0
L10580632:
    movq xmm0, qword ptr [ebp - 0a0h]
L1058063A:
    mov dword ptr [ecx + 8], eax
L1058063D:
    mov ecx, dword ptr [ebp - 098h]
L10580643:
    sub esp, 0ch
L10580646:
    mov eax, esp
L10580648:
    movq qword ptr [eax], xmm0
L1058064C:
    movq xmm0, qword ptr [ebp - 0ech]
L10580654:
    mov dword ptr [eax + 8], ecx
L10580657:
    sub esp, 0ch
L1058065A:
    mov eax, esp
L1058065C:
    movq qword ptr [eax], xmm0
L10580660:
    mov dword ptr [eax + 8], edx
L10580663:
    lea eax, [ebp - 0b0h]
L10580669:
    push eax
L1058066A:
    call ComputeScaledTangent
L1058066F:
    mov ecx, dword ptr [ebp - 050h]
L10580672:
    movss xmm4, dword ptr [ebp - 0e4h]
L1058067A:
    movss xmm5, dword ptr [ebp - 0e8h]
L10580682:
    movss xmm6, dword ptr [ebp - 0ech]
L1058068A:
    add esp, 038h
L1058068D:
    cmp dword ptr [ebp - 054h], ecx
L10580690:
    jle near ptr L105808CD
L10580696:
    movss xmm2, dword ptr [ebp - 074h]
L1058069B:
    subss xmm2, dword ptr [ebp - 098h]
L105806A3:
    sub ebx, dword ptr [ebp - 04ch]
L105806A6:
    movss xmm0, dword ptr [ebp - 07ch]
L105806AB:
    subss xmm0, dword ptr [ebp - 0a0h]
L105806B3:
    movss xmm7, dword ptr [__real@38d1b717]
L105806BB:
    movss xmm1, dword ptr [ebp - 078h]
L105806C0:
    subss xmm1, dword ptr [ebp - 09ch]
L105806C8:
    movss dword ptr [ebp - 098h], xmm2
L105806D0:
    movss xmm2, dword ptr [__real@3f800000]
L105806D8:
    xorps xmm3, xmm3
L105806DB:
    cvtsi2ss xmm3, ebx
L105806DF:
    mulss xmm3, xmm7
L105806E3:
    divss xmm2, xmm3
L105806E7:
    mulss xmm0, xmm2
L105806EB:
    movss dword ptr [ebp - 07ch], xmm0
L105806F0:
    movss xmm0, dword ptr [ebp - 098h]
L105806F8:
    mulss xmm1, xmm2
L105806FC:
    mulss xmm0, xmm2
L10580700:
    movss dword ptr [ebp - 078h], xmm1
L10580705:
    movss dword ptr [ebp - 074h], xmm0
L1058070A:
    lea ebx, [ebx + (PadDoneA - $ - 6)]
PadDoneA:
L10580710:
    mov eax, dword ptr [ebp - 054h]
L10580713:
    sub eax, dword ptr [edi + 018h]
L10580716:
    cmp dword ptr [ebp - 050h], eax
L10580719:
    jle short L10580720
L1058071B:
    lea eax, [ebp - 050h]
L1058071E:
    jmp short L10580726
L10580720:
    mov dword ptr [ebp - 048h], eax
L10580723:
    lea eax, [ebp - 048h]
L10580726:
    mov ebx, dword ptr [eax]
L10580728:
    mov eax, dword ptr [ebp + 01ch]
L1058072B:
    movss xmm3, dword ptr [ebp - 07ch]
L10580730:
    movss xmm1, dword ptr [ebp - 078h]
L10580735:
    movss xmm2, dword ptr [ebp - 074h]
L1058073A:
    mov edx, ebx
L1058073C:
    sub edx, dword ptr [ebp - 05ch]
L1058073F:
    xorps xmm0, xmm0
L10580742:
    cvtsi2ss xmm0, edx
L10580746:
    mulss xmm0, xmm7
L1058074A:
    mulss xmm1, xmm0
L1058074E:
    mulss xmm2, xmm0
L10580752:
    mulss xmm3, xmm0
L10580756:
    add eax, ebx
L10580758:
    movaps xmm0, xmm6
L1058075B:
    addss xmm0, xmm3
L1058075F:
    addss xmm1, xmm5
L10580763:
    addss xmm2, xmm4
L10580767:
    push eax
L10580768:
    mov ecx, esi
L1058076A:
    movss dword ptr [ebp - 090h], xmm0
L10580772:
    movss dword ptr [ebp - 08ch], xmm1
L1058077A:
    movss dword ptr [ebp - 088h], xmm2
L10580782:
    call GetVectorValue
L10580787:
    movq xmm0, qword ptr [eax]
L1058078B:
    mov ecx, dword ptr [eax + 8]
L1058078E:
    movss xmm6, dword ptr [ebp - 0ech]
L10580796:
    movss xmm5, dword ptr [ebp - 0e8h]
L1058079E:
    movss xmm4, dword ptr [ebp - 0e4h]
L105807A6:
    movss xmm7, dword ptr [__real@38d1b717]
L105807AE:
    movq qword ptr [ebp - 010h], xmm0
L105807B3:
    movss xmm0, dword ptr [ebp - 010h]
L105807B8:
    movss xmm1, dword ptr [ebp - 0ch]
L105807BD:
    subss xmm0, xmm6
L105807C1:
    mulss xmm0, xmm0
L105807C5:
    mov dword ptr [ebp - 8], ecx
L105807C8:
    movss xmm2, dword ptr [ebp - 8]
L105807CD:
    subss xmm1, xmm5
L105807D1:
    subss xmm2, xmm4
L105807D5:
    mulss xmm1, xmm1
L105807D9:
    addss xmm0, xmm1
L105807DD:
    mulss xmm2, xmm2
L105807E1:
    addss xmm0, xmm2
L105807E5:
    mulss xmm0, dword ptr [__real@3d4ccccd]
L105807ED:
    mulss xmm0, dword ptr [__real@3d4ccccd]
L105807F5:
    comiss xmm0, xmm7
L105807F8:
    jbe short L10580804
L105807FA:
    movss dword ptr [ebp - 094h], xmm0
L10580802:
    jmp short L1058080C
L10580804:
    movss dword ptr [ebp - 094h], xmm7
L1058080C:
    movss xmm1, dword ptr [ebp - 090h]
L10580814:
    movss xmm2, dword ptr [ebp - 08ch]
L1058081C:
    movss xmm3, dword ptr [ebp - 088h]
L10580824:
    movss xmm0, dword ptr [ebp - 094h]
L1058082C:
    subss xmm1, xmm6
L10580830:
    subss xmm2, xmm5
L10580834:
    mulss xmm1, xmm1
L10580838:
    subss xmm3, xmm4
L1058083C:
    mulss xmm2, xmm2
L10580840:
    addss xmm1, xmm2
L10580844:
    mulss xmm3, xmm3
L10580848:
    addss xmm1, xmm3
L1058084C:
    comiss xmm0, xmm1
L1058084F:
    ja short L10580891
L10580851:
    movss xmm1, dword ptr [ebp - 090h]
L10580859:
    subss xmm1, dword ptr [ebp - 010h]
L1058085E:
    movss xmm2, dword ptr [ebp - 08ch]
L10580866:
    subss xmm2, dword ptr [ebp - 0ch]
L1058086B:
    movss xmm3, dword ptr [ebp - 088h]
L10580873:
    subss xmm3, dword ptr [ebp - 8]
L10580878:
    mulss xmm1, xmm1
L1058087C:
    mulss xmm2, xmm2
L10580880:
    addss xmm1, xmm2
L10580884:
    mulss xmm3, xmm3
L10580888:
    addss xmm1, xmm3
L1058088C:
    comiss xmm0, xmm1
L1058088F:
    jbe short L105808CD
L10580891:
    movss xmm0, dword ptr [ebp - 090h]
L10580899:
    movss dword ptr [ebp - 0b0h], xmm0
L105808A1:
    movss xmm0, dword ptr [ebp - 08ch]
L105808A9:
    movss dword ptr [ebp - 0ach], xmm0
L105808B1:
    movss xmm0, dword ptr [ebp - 088h]
L105808B9:
    mov dword ptr [ebp - 054h], ebx
L105808BC:
    movss dword ptr [ebp - 0a8h], xmm0
L105808C4:
    cmp ebx, dword ptr [ebp - 050h]
L105808C7:
    jg near ptr L10580710
L105808CD:
    mov cl, byte ptr [edi + 044h]
L105808D0:
    mov eax, dword ptr [ebp - 0a4h]
L105808D6:
    test cl, cl
L105808D8:
    je short L105808DE
L105808DA:
    mov edx, eax
L105808DC:
    jmp short L10580907
L105808DE:
    mov edx, dword ptr [ebp - 058h]
L105808E1:
    movd xmm1, dword ptr [edx]
L105808E5:
    movd xmm0, dword ptr [eax]
L105808E9:
    cvtdq2pd xmm0, xmm0
L105808ED:
    cvtdq2pd xmm1, xmm1
L105808F1:
    addsd xmm0, xmm1
L105808F5:
    mulsd xmm0, qword ptr [__real@3fe0000000000000]
L105808FD:
    cvttsd2si edx, xmm0
L10580901:
    mov dword ptr [ebp - 048h], edx
L10580904:
    lea edx, [ebp - 048h]
L10580907:
    mov edx, dword ptr [edx]
L10580909:
    mov dword ptr [ebp - 014h], edx
L1058090C:
    test cl, cl
L1058090E:
    je short L10580944
L10580910:
    mov edx, dword ptr [ebp - 0e0h]
L10580916:
    movd xmm1, dword ptr [eax]
L1058091A:
    movd xmm0, dword ptr [edx]
L1058091E:
    cvtdq2pd xmm0, xmm0
L10580922:
    mulsd xmm0, qword ptr [__real@3fd5555560000000]
L1058092A:
    cvtdq2pd xmm1, xmm1
L1058092E:
    mulsd xmm1, qword ptr [__real@3fe5555550000000]
L10580936:
    addsd xmm0, xmm1
L1058093A:
    cvttsd2si eax, xmm0
L1058093E:
    mov dword ptr [ebp - 048h], eax
L10580941:
    lea eax, [ebp - 048h]
L10580944:
    mov edx, dword ptr [eax]
L10580946:
    mov eax, dword ptr [ebp - 054h]
L10580949:
    mov dword ptr [ebp - 010h], edx
L1058094C:
    mov edx, dword ptr [ebp - 05ch]
L1058094F:
    mov dword ptr [ebp - 0ch], eax
L10580952:
    mov dword ptr [ebp - 8], edx
L10580955:
    test cl, cl
L10580957:
    je short L10580964
L10580959:
    lea eax, [ebp - 0d0h]
L1058095F:
    jmp near ptr L105809ED
L10580964:
    movss xmm3, dword ptr [__real@3f000000]
L1058096C:
    movss xmm0, dword ptr [ebp - 0f8h]
L10580974:
    movss xmm1, dword ptr [ebp - 0cch]
L1058097C:
    movss xmm2, dword ptr [ebp - 0c8h]
L10580984:
    mulss xmm0, xmm3
L10580988:
    movaps xmm7, xmm0
L1058098B:
    movss xmm0, dword ptr [ebp - 0f4h]
L10580993:
    mulss xmm0, xmm3
L10580997:
    movss dword ptr [ebp - 078h], xmm0
L1058099C:
    movss xmm0, dword ptr [ebp - 0f0h]
L105809A4:
    mulss xmm0, xmm3
L105809A8:
    movss dword ptr [ebp - 074h], xmm0
L105809AD:
    movss xmm0, dword ptr [ebp - 0d0h]
L105809B5:
    mulss xmm0, xmm3
L105809B9:
    mulss xmm1, xmm3
L105809BD:
    addss xmm1, dword ptr [ebp - 078h]
L105809C2:
    mulss xmm2, xmm3
L105809C6:
    addss xmm2, dword ptr [ebp - 074h]
L105809CB:
    addss xmm0, xmm7
L105809CF:
    movss dword ptr [ebp - 0a0h], xmm0
L105809D7:
    movss dword ptr [ebp - 09ch], xmm1
L105809DF:
    movss dword ptr [ebp - 098h], xmm2
L105809E7:
    lea eax, [ebp - 0a0h]
L105809ED:
    cmp byte ptr [ebp + 020h], 0
L105809F1:
    movss xmm0, dword ptr [eax]
L105809F5:
    movss dword ptr [ebp - 044h], xmm0
L105809FA:
    movss xmm0, dword ptr [eax + 4]
L105809FF:
    movss dword ptr [ebp - 040h], xmm0
L10580A04:
    movss xmm0, dword ptr [eax + 8]
L10580A09:
    movss dword ptr [ebp - 03ch], xmm0
L10580A0E:
    movss xmm0, dword ptr [ebp - 0d0h]
L10580A16:
    movss dword ptr [ebp - 038h], xmm0
L10580A1B:
    movss xmm0, dword ptr [ebp - 0cch]
L10580A23:
    movss dword ptr [ebp - 034h], xmm0
L10580A28:
    movss xmm0, dword ptr [ebp - 0c8h]
L10580A30:
    movss dword ptr [ebp - 030h], xmm0
L10580A35:
    movss xmm0, dword ptr [ebp - 0b0h]
L10580A3D:
    movss dword ptr [ebp - 02ch], xmm0
L10580A42:
    movss xmm0, dword ptr [ebp - 0ach]
L10580A4A:
    movss dword ptr [ebp - 028h], xmm0
L10580A4F:
    movss xmm0, dword ptr [ebp - 0a8h]
L10580A57:
    movss dword ptr [ebp - 024h], xmm0
L10580A5C:
    movss dword ptr [ebp - 020h], xmm6
L10580A61:
    movss dword ptr [ebp - 01ch], xmm5
L10580A66:
    movss dword ptr [ebp - 018h], xmm4
L10580A6B:
    jne short L10580A91
L10580A6D:
    lea eax, [ebp - 0c4h]
L10580A73:
    push eax
L10580A74:
    lea ecx, [ebp - 070h]
L10580A77:
    push ecx
L10580A78:
    mov ecx, dword ptr [ebp + 0ch]
L10580A7B:
    lea edx, [ebp - 044h]
L10580A7E:
    push edx
L10580A7F:
    lea eax, [ebp - 014h]
L10580A82:
    push eax
L10580A83:
    push ecx
L10580A84:
    call SampleVectorBezier
L10580A89:
    add esp, 014h
L10580A8C:
    jmp near ptr L10580C63
L10580A91:
    mov eax, dword ptr [ebp - 064h]
L10580A94:
    mov ecx, dword ptr [ebp - 06ch]
L10580A97:
    lea ebx, [eax + 4]
L10580A9A:
    mov esi, eax
L10580A9C:
    cmp ebx, ecx
L10580A9E:
    jle short L10580AB1
L10580AA0:
    sub eax, ecx
L10580AA2:
    add eax, 4
L10580AA5:
    push eax
L10580AA6:
    lea ecx, [ebp - 070h]
L10580AA9:
    call GrowTimeStorage
L10580AAE:
    mov eax, dword ptr [ebp - 064h]
L10580AB1:
    mov edi, dword ptr [ebp - 070h]
L10580AB4:
    add eax, 4
L10580AB7:
    mov dword ptr [ebp - 064h], eax
L10580ABA:
    sub eax, esi
L10580ABC:
    sub eax, 4
L10580ABF:
    mov dword ptr [ebp - 060h], edi
L10580AC2:
    test eax, eax
L10580AC4:
    jle short L10580ADE
L10580AC6:
    lea edx, [eax*4]
L10580ACD:
    push edx
L10580ACE:
    lea eax, [edi + esi*4]
L10580AD1:
    push eax
L10580AD2:
    lea ecx, [edi + ebx*4]
L10580AD5:
    push ecx
L10580AD6:
    call MoveBytes
L10580ADB:
    add esp, 0ch
L10580ADE:
    lea eax, [edi + esi*4]
L10580AE1:
    test eax, eax
L10580AE3:
    je short L10580AEA
L10580AE5:
    mov edx, dword ptr [ebp - 014h]
L10580AE8:
    mov dword ptr [eax], edx
L10580AEA:
    add eax, 4
L10580AED:
    je short L10580AF4
L10580AEF:
    mov ecx, dword ptr [ebp - 010h]
L10580AF2:
    mov dword ptr [eax], ecx
L10580AF4:
    lea eax, [edi + esi*4 + 8]
L10580AF8:
    test eax, eax
L10580AFA:
    je short L10580B01
L10580AFC:
    mov edx, dword ptr [ebp - 054h]
L10580AFF:
    mov dword ptr [eax], edx
L10580B01:
    lea eax, [edi + esi*4 + 0ch]
L10580B05:
    test eax, eax
L10580B07:
    je short L10580B0E
L10580B09:
    mov ecx, dword ptr [ebp - 05ch]
L10580B0C:
    mov dword ptr [eax], ecx
L10580B0E:
    mov eax, dword ptr [ebp - 0b8h]
L10580B14:
    mov edx, dword ptr [ebp - 0c0h]
L10580B1A:
    lea ecx, [eax + 4]
L10580B1D:
    mov esi, eax
L10580B1F:
    mov dword ptr [ebp - 048h], ecx
L10580B22:
    cmp ecx, edx
L10580B24:
    jle short L10580B3D
L10580B26:
    sub eax, edx
L10580B28:
    add eax, 4
L10580B2B:
    push eax
L10580B2C:
    lea ecx, [ebp - 0c4h]
L10580B32:
    call GrowVectorStorage
L10580B37:
    mov eax, dword ptr [ebp - 0b8h]
L10580B3D:
    mov ebx, dword ptr [ebp - 0c4h]
L10580B43:
    add eax, 4
L10580B46:
    mov dword ptr [ebp - 0b8h], eax
L10580B4C:
    sub eax, esi
L10580B4E:
    sub eax, 4
L10580B51:
    mov dword ptr [ebp - 0b4h], ebx
L10580B57:
    test eax, eax
L10580B59:
    jle short L10580B7C
L10580B5B:
    lea ecx, [eax + eax*2]
L10580B5E:
    add ecx, ecx
L10580B60:
    add ecx, ecx
L10580B62:
    push ecx
L10580B63:
    lea edx, [esi + esi*2]
L10580B66:
    lea eax, [ebx + edx*4]
L10580B69:
    push eax
L10580B6A:
    mov eax, dword ptr [ebp - 048h]
L10580B6D:
    lea ecx, [eax + eax*2]
L10580B70:
    lea edx, [ebx + ecx*4]
L10580B73:
    push edx
L10580B74:
    call MoveBytes
L10580B79:
    add esp, 0ch
L10580B7C:
    lea eax, [esi + esi*2]
L10580B7F:
    lea eax, [ebx + eax*4]
L10580B82:
    test eax, eax
L10580B84:
    je short L10580B95
L10580B86:
    movq xmm0, qword ptr [ebp - 044h]
L10580B8B:
    mov ecx, dword ptr [ebp - 03ch]
L10580B8E:
    movq qword ptr [eax], xmm0
L10580B92:
    mov dword ptr [eax + 8], ecx
L10580B95:
    add eax, 0ch
L10580B98:
    je short L10580BA9
L10580B9A:
    movq xmm0, qword ptr [ebp - 038h]
L10580B9F:
    mov edx, dword ptr [ebp - 030h]
L10580BA2:
    movq qword ptr [eax], xmm0
L10580BA6:
    mov dword ptr [eax + 8], edx
L10580BA9:
    lea eax, [esi + esi*2 + 6]
L10580BAD:
    lea eax, [ebx + eax*4]
L10580BB0:
    test eax, eax
L10580BB2:
    je short L10580BC3
L10580BB4:
    movq xmm0, qword ptr [ebp - 02ch]
L10580BB9:
    mov ecx, dword ptr [ebp - 024h]
L10580BBC:
    movq qword ptr [eax], xmm0
L10580BC0:
    mov dword ptr [eax + 8], ecx
L10580BC3:
    lea edx, [esi + esi*2 + 9]
L10580BC7:
    lea ebx, [ebx + edx*4]
L10580BCA:
    test ebx, ebx
L10580BCC:
    je near ptr L10580C66
L10580BD2:
    movq xmm0, qword ptr [ebp - 020h]
L10580BD7:
    mov eax, dword ptr [ebp - 018h]
L10580BDA:
    movq qword ptr [ebx], xmm0
L10580BDE:
    mov dword ptr [ebx + 8], eax
L10580BE1:
    jmp near ptr L10580C66
L10580BE6:
    mov esi, dword ptr [ebp - 064h]
L10580BE9:
    lea edx, [esi + 1]
L10580BEC:
    cmp edx, dword ptr [ebp - 06ch]
L10580BEF:
    jle short L10580C03
L10580BF1:
    mov eax, esi
L10580BF3:
    sub eax, dword ptr [ebp - 06ch]
L10580BF6:
    lea ecx, [ebp - 070h]
L10580BF9:
    inc eax
L10580BFA:
    push eax
L10580BFB:
    call GrowTimeStorage
L10580C00:
    mov ecx, dword ptr [ebp - 070h]
L10580C03:
    mov eax, dword ptr [ebp - 064h]
L10580C06:
    inc eax
L10580C07:
    mov dword ptr [ebp - 064h], eax
L10580C0A:
    sub eax, esi
L10580C0C:
    dec eax
L10580C0D:
    mov dword ptr [ebp - 060h], ecx
L10580C10:
    test eax, eax
L10580C12:
    jle short L10580C32
L10580C14:
    mov ecx, dword ptr [ebp - 070h]
L10580C17:
    lea edx, [eax*4]
L10580C1E:
    lea ecx, [ecx + esi*4]
L10580C21:
    push edx
L10580C22:
    push ecx
L10580C23:
    add ecx, 4
L10580C26:
    push ecx
L10580C27:
    call MoveBytes
L10580C2C:
    mov ecx, dword ptr [ebp - 070h]
L10580C2F:
    add esp, 0ch
L10580C32:
    lea ecx, [ecx + esi*4]
L10580C35:
    test ecx, ecx
L10580C37:
    je short L10580C3E
L10580C39:
    mov eax, dword ptr [ebp - 05ch]
L10580C3C:
    mov dword ptr [ecx], eax
L10580C3E:
    cmp byte ptr [edi + 045h], 0
L10580C42:
    lea eax, [ebp - 0f8h]
L10580C48:
    jne short L10580C50
L10580C4A:
    lea eax, [ebp - 0ech]
L10580C50:
    mov ecx, dword ptr [ebp - 0b8h]
L10580C56:
    push eax
L10580C57:
    push ecx
L10580C58:
    lea ecx, [ebp - 0c4h]
L10580C5E:
    call InsertVectorBefore
L10580C63:
    mov edi, dword ptr [ebp - 070h]
L10580C66:
    mov eax, dword ptr [ebp - 0dch]
L10580C6C:
    test eax, eax
L10580C6E:
    je near ptr L10580E2D
L10580C74:
    cmp byte ptr [ebp + 020h], 0
L10580C78:
    jne near ptr L10580E2D
L10580C7E:
    mov ecx, dword ptr [ebp - 0d4h]
L10580C84:
    mov ebx, dword ptr [eax + 074h]
L10580C87:
    mov edx, dword ptr [ecx]
L10580C89:
    push eax
L10580C8A:
    mov eax, dword ptr [edx + 038h]
L10580C8D:
    mov dword ptr [ebp - 0d8h], ebx
L10580C93:
    xor esi, esi
L10580C95:
    call eax
L10580C97:
    xor eax, eax
L10580C99:
    cmp dword ptr [ebp - 064h], eax
L10580C9C:
    jle near ptr L10580E43
L10580CA2:
    push ebx
L10580CA3:
    push eax
L10580CA4:
    lea ecx, [ebp - 084h]
L10580CAA:
    mov dword ptr [ebp - 084h], eax
L10580CB0:
    mov dword ptr [ebp - 080h], eax
L10580CB3:
    mov dword ptr [ebp - 07ch], eax
L10580CB6:
    mov dword ptr [ebp - 074h], eax
L10580CB9:
    mov dword ptr [ebp - 078h], eax
L10580CBC:
    call InsertMultipleVectors
L10580CC1:
    mov dword ptr [ebp - 058h], esi
L10580CC4:
    test ebx, ebx
L10580CC6:
    jle near ptr L10580E08
L10580CCC:
    mov edx, dword ptr [ebp - 064h]
L10580CCF:
    xor ebx, ebx
L10580CD1:
    mov ecx, dword ptr [ebp - 0dch]
L10580CD7:
    mov eax, dword ptr [ecx + 068h]
L10580CDA:
    mov ecx, dword ptr [ebp - 058h]
L10580CDD:
    mov eax, dword ptr [eax + ecx*4]
L10580CE0:
    mov ecx, dword ptr [edi]
L10580CE2:
    cmp eax, ecx
L10580CE4:
    jle short L10580CFA
L10580CE6:
    cmp esi, edx
L10580CE8:
    jge short L10580CFA
L10580CEA:
    lea ebx, [ebx + (PadDoneB - $ - 6)]
PadDoneB:
L10580CF0:
    cmp eax, dword ptr [edi + esi*4]
L10580CF3:
    jle short L10580CFA
L10580CF5:
    inc esi
L10580CF6:
    cmp esi, edx
L10580CF8:
    jl short L10580CF0
L10580CFA:
    test esi, esi
L10580CFC:
    jle near ptr L10580D9D
L10580D02:
    cmp esi, edx
L10580D04:
    jge near ptr L10580D9B
L10580D0A:
    mov edx, dword ptr [edi + esi*4]
L10580D0D:
    mov ecx, dword ptr [edi + esi*4 - 4]
L10580D11:
    push 1
L10580D13:
    push edx
L10580D14:
    push ecx
L10580D15:
    push eax
L10580D16:
    call FractionOfTime
L10580D1B:
    fstp dword ptr [ebp - 048h]
L10580D1E:
    mov eax, dword ptr [ebp - 0c4h]
L10580D24:
    movss xmm3, dword ptr [ebp - 048h]
L10580D29:
    movss xmm0, dword ptr [__real@3f800000]
L10580D31:
    subss xmm0, xmm3
L10580D35:
    lea edx, [esi + esi*2]
L10580D38:
    movss xmm5, dword ptr [eax + edx*4 - 8]
L10580D3E:
    movss xmm6, dword ptr [eax + edx*4 - 4]
L10580D44:
    movss xmm1, dword ptr [eax + edx*4 + 4]
L10580D4A:
    movss xmm2, dword ptr [eax + edx*4 + 8]
L10580D50:
    lea eax, [eax + edx*4]
L10580D53:
    movaps xmm4, xmm0
L10580D56:
    mulss xmm4, dword ptr [eax - 0ch]
L10580D5B:
    mulss xmm5, xmm0
L10580D5F:
    mulss xmm6, xmm0
L10580D63:
    movss xmm0, dword ptr [eax]
L10580D67:
    mov eax, dword ptr [ebp - 084h]
L10580D6D:
    mulss xmm0, xmm3
L10580D71:
    mulss xmm1, xmm3
L10580D75:
    mulss xmm2, xmm3
L10580D79:
    addss xmm0, xmm4
L10580D7D:
    addss xmm1, xmm5
L10580D81:
    addss xmm2, xmm6
L10580D85:
    add esp, 010h
L10580D88:
    movss dword ptr [ebx + eax], xmm0
L10580D8D:
    movss dword ptr [ebx + eax + 4], xmm1
L10580D93:
    movss dword ptr [ebx + eax + 8], xmm2
L10580D99:
    jmp short L10580DEF
L10580D9B:
    test esi, esi
L10580D9D:
    jne short L10580DC4
L10580D9F:
    cmp eax, ecx
L10580DA1:
    jne short L10580DC4
L10580DA3:
    mov ecx, dword ptr [ebp - 0c4h]
L10580DA9:
    mov eax, dword ptr [ebp - 084h]
L10580DAF:
    fld dword ptr [ecx]
L10580DB1:
    fstp dword ptr [ebx + eax]
L10580DB4:
    fld dword ptr [ecx + 4]
L10580DB7:
    fstp dword ptr [ebx + eax + 4]
L10580DBB:
    fld dword ptr [ecx + 8]
L10580DBE:
    fstp dword ptr [ebx + eax + 8]
L10580DC2:
    jmp short L10580DF2
L10580DC4:
    mov edx, dword ptr [ebp - 058h]
L10580DC7:
    mov ecx, dword ptr [ebp - 0dch]
L10580DCD:
    mov edi, dword ptr [ebp - 084h]
L10580DD3:
    push edx
L10580DD4:
    call GetVectorKeyValue
L10580DD9:
    fld dword ptr [eax]
L10580DDB:
    fstp dword ptr [ebx + edi]
L10580DDE:
    fld dword ptr [eax + 4]
L10580DE1:
    fstp dword ptr [ebx + edi + 4]
L10580DE5:
    fld dword ptr [eax + 8]
L10580DE8:
    fstp dword ptr [ebx + edi + 8]
L10580DEC:
    mov edi, dword ptr [ebp - 070h]
L10580DEF:
    mov edx, dword ptr [ebp - 064h]
L10580DF2:
    mov eax, dword ptr [ebp - 058h]
L10580DF5:
    inc eax
L10580DF6:
    add ebx, 0ch
L10580DF9:
    mov dword ptr [ebp - 058h], eax
L10580DFC:
    cmp eax, dword ptr [ebp - 0d8h]
L10580E02:
    jl near ptr L10580CD1
L10580E08:
    mov ecx, dword ptr [ebp - 0d4h]
L10580E0E:
    lea eax, [ebp - 084h]
L10580E14:
    push eax
L10580E15:
    add ecx, 098h
L10580E1B:
    call SwapVectorArray
L10580E20:
    lea ecx, [ebp - 084h]
L10580E26:
    call DestroyVectorArray
L10580E2B:
    jmp short L10580E43
L10580E2D:
    lea ecx, [ebp - 0c4h]
L10580E33:
    push ecx
L10580E34:
    mov ecx, dword ptr [ebp - 0d4h]
L10580E3A:
    lea edx, [ebp - 070h]
L10580E3D:
    push edx
L10580E3E:
    call SetAllVectorKeys
L10580E43:
    lea ecx, [ebp - 0c4h]
L10580E49:
    call DestroyVectorArray
L10580E4E:
    lea ecx, [ebp - 070h]
L10580E51:
    call DestroyTimeArray
L10580E56:
    mov ecx, dword ptr [ebp - 4]
L10580E59:
    pop edi
L10580E5A:
    pop esi
L10580E5B:
    xor ecx, ebp
L10580E5D:
    pop ebx
L10580E5E:
    call CheckCookie
L10580E63:
    mov esp, ebp
L10580E65:
    pop ebp
L10580E66:
    ret 01ch
_MovieObjectsVectorSmoothDelete ENDP
END

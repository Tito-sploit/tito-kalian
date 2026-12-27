/* Interrupt entry stubs: one per IDT vector (256 total).
 * CPU-pushed error codes are used as-is; for other vectors a zero is pushed
 * so every stub produces the same trap frame layout (see struct trap_frame). */
    .section .text
    .code64
isr0:
    pushq $0
    pushq $0
    jmp isr_common
isr1:
    pushq $0
    pushq $1
    jmp isr_common
isr2:
    pushq $0
    pushq $2
    jmp isr_common
isr3:
    pushq $0
    pushq $3
    jmp isr_common
isr4:
    pushq $0
    pushq $4
    jmp isr_common
isr5:
    pushq $0
    pushq $5
    jmp isr_common
isr6:
    pushq $0
    pushq $6
    jmp isr_common
isr7:
    pushq $0
    pushq $7
    jmp isr_common
isr8:
    pushq $8
    jmp isr_common
isr9:
    pushq $0
    pushq $9
    jmp isr_common
isr10:
    pushq $10
    jmp isr_common
isr11:
    pushq $11
    jmp isr_common
isr12:
    pushq $12
    jmp isr_common
isr13:
    pushq $13
    jmp isr_common
isr14:
    pushq $14
    jmp isr_common
isr15:
    pushq $0
    pushq $15
    jmp isr_common
isr16:
    pushq $0
    pushq $16
    jmp isr_common
isr17:
    pushq $17
    jmp isr_common
isr18:
    pushq $0
    pushq $18
    jmp isr_common
isr19:
    pushq $0
    pushq $19
    jmp isr_common
isr20:
    pushq $0
    pushq $20
    jmp isr_common
isr21:
    pushq $21
    jmp isr_common
isr22:
    pushq $0
    pushq $22
    jmp isr_common
isr23:
    pushq $0
    pushq $23
    jmp isr_common
isr24:
    pushq $0
    pushq $24
    jmp isr_common
isr25:
    pushq $0
    pushq $25
    jmp isr_common
isr26:
    pushq $0
    pushq $26
    jmp isr_common
isr27:
    pushq $0
    pushq $27
    jmp isr_common
isr28:
    pushq $0
    pushq $28
    jmp isr_common
isr29:
    pushq $29
    jmp isr_common
isr30:
    pushq $30
    jmp isr_common
isr31:
    pushq $0
    pushq $31
    jmp isr_common
isr32:
    pushq $0
    pushq $32
    jmp isr_common
isr33:
    pushq $0
    pushq $33
    jmp isr_common
isr34:
    pushq $0
    pushq $34
    jmp isr_common
isr35:
    pushq $0
    pushq $35
    jmp isr_common
isr36:
    pushq $0
    pushq $36
    jmp isr_common
isr37:
    pushq $0
    pushq $37
    jmp isr_common
isr38:
    pushq $0
    pushq $38
    jmp isr_common
isr39:
    pushq $0
    pushq $39
    jmp isr_common
isr40:
    pushq $0
    pushq $40
    jmp isr_common
isr41:
    pushq $0
    pushq $41
    jmp isr_common
isr42:
    pushq $0
    pushq $42
    jmp isr_common
isr43:
    pushq $0
    pushq $43
    jmp isr_common
isr44:
    pushq $0
    pushq $44
    jmp isr_common
isr45:
    pushq $0
    pushq $45
    jmp isr_common
isr46:
    pushq $0
    pushq $46
    jmp isr_common
isr47:
    pushq $0
    pushq $47
    jmp isr_common
isr48:
    pushq $0
    pushq $48
    jmp isr_common
isr49:
    pushq $0
    pushq $49
    jmp isr_common
isr50:
    pushq $0
    pushq $50
    jmp isr_common
isr51:
    pushq $0
    pushq $51
    jmp isr_common
isr52:
    pushq $0
    pushq $52
    jmp isr_common
isr53:
    pushq $0
    pushq $53
    jmp isr_common
isr54:
    pushq $0
    pushq $54
    jmp isr_common
isr55:
    pushq $0
    pushq $55
    jmp isr_common
isr56:
    pushq $0
    pushq $56
    jmp isr_common
isr57:
    pushq $0
    pushq $57
    jmp isr_common
isr58:
    pushq $0
    pushq $58
    jmp isr_common
isr59:
    pushq $0
    pushq $59
    jmp isr_common
isr60:
    pushq $0
    pushq $60
    jmp isr_common
isr61:
    pushq $0
    pushq $61
    jmp isr_common
isr62:
    pushq $0
    pushq $62
    jmp isr_common
isr63:
    pushq $0
    pushq $63
    jmp isr_common
isr64:
    pushq $0
    pushq $64
    jmp isr_common
isr65:
    pushq $0
    pushq $65
    jmp isr_common
isr66:
    pushq $0
    pushq $66
    jmp isr_common
isr67:
    pushq $0
    pushq $67
    jmp isr_common
isr68:
    pushq $0
    pushq $68
    jmp isr_common
isr69:
    pushq $0
    pushq $69
    jmp isr_common
isr70:
    pushq $0
    pushq $70
    jmp isr_common
isr71:
    pushq $0
    pushq $71
    jmp isr_common
isr72:
    pushq $0
    pushq $72
    jmp isr_common
isr73:
    pushq $0
    pushq $73
    jmp isr_common
isr74:
    pushq $0
    pushq $74
    jmp isr_common
isr75:
    pushq $0
    pushq $75
    jmp isr_common
isr76:
    pushq $0
    pushq $76
    jmp isr_common
isr77:
    pushq $0
    pushq $77
    jmp isr_common
isr78:
    pushq $0
    pushq $78
    jmp isr_common
isr79:
    pushq $0
    pushq $79
    jmp isr_common
isr80:
    pushq $0
    pushq $80
    jmp isr_common
isr81:
    pushq $0
    pushq $81
    jmp isr_common
isr82:
    pushq $0
    pushq $82
    jmp isr_common
isr83:
    pushq $0
    pushq $83
    jmp isr_common
isr84:
    pushq $0
    pushq $84
    jmp isr_common
isr85:
    pushq $0
    pushq $85
    jmp isr_common
isr86:
    pushq $0
    pushq $86
    jmp isr_common
isr87:
    pushq $0
    pushq $87
    jmp isr_common
isr88:
    pushq $0
    pushq $88
    jmp isr_common
isr89:
    pushq $0
    pushq $89
    jmp isr_common
isr90:
    pushq $0
    pushq $90
    jmp isr_common
isr91:
    pushq $0
    pushq $91
    jmp isr_common
isr92:
    pushq $0
    pushq $92
    jmp isr_common
isr93:
    pushq $0
    pushq $93
    jmp isr_common
isr94:
    pushq $0
    pushq $94
    jmp isr_common
isr95:
    pushq $0
    pushq $95
    jmp isr_common
isr96:
    pushq $0
    pushq $96
    jmp isr_common
isr97:
    pushq $0
    pushq $97
    jmp isr_common
isr98:
    pushq $0
    pushq $98
    jmp isr_common
isr99:
    pushq $0
    pushq $99
    jmp isr_common
isr100:
    pushq $0
    pushq $100
    jmp isr_common
isr101:
    pushq $0
    pushq $101
    jmp isr_common
isr102:
    pushq $0
    pushq $102
    jmp isr_common
isr103:
    pushq $0
    pushq $103
    jmp isr_common
isr104:
    pushq $0
    pushq $104
    jmp isr_common
isr105:
    pushq $0
    pushq $105
    jmp isr_common
isr106:
    pushq $0
    pushq $106
    jmp isr_common
isr107:
    pushq $0
    pushq $107
    jmp isr_common
isr108:
    pushq $0
    pushq $108
    jmp isr_common
isr109:
    pushq $0
    pushq $109
    jmp isr_common
isr110:
    pushq $0
    pushq $110
    jmp isr_common
isr111:
    pushq $0
    pushq $111
    jmp isr_common
isr112:
    pushq $0
    pushq $112
    jmp isr_common
isr113:
    pushq $0
    pushq $113
    jmp isr_common
isr114:
    pushq $0
    pushq $114
    jmp isr_common
isr115:
    pushq $0
    pushq $115
    jmp isr_common
isr116:
    pushq $0
    pushq $116
    jmp isr_common
isr117:
    pushq $0
    pushq $117
    jmp isr_common
isr118:
    pushq $0
    pushq $118
    jmp isr_common
isr119:
    pushq $0
    pushq $119
    jmp isr_common
isr120:
    pushq $0
    pushq $120
    jmp isr_common
isr121:
    pushq $0
    pushq $121
    jmp isr_common
isr122:
    pushq $0
    pushq $122
    jmp isr_common
isr123:
    pushq $0
    pushq $123
    jmp isr_common
isr124:
    pushq $0
    pushq $124
    jmp isr_common
isr125:
    pushq $0
    pushq $125
    jmp isr_common
isr126:
    pushq $0
    pushq $126
    jmp isr_common
isr127:
    pushq $0
    pushq $127
    jmp isr_common
isr128:
    pushq $0
    pushq $128
    jmp isr_common
isr129:
    pushq $0
    pushq $129
    jmp isr_common
isr130:
    pushq $0
    pushq $130
    jmp isr_common
isr131:
    pushq $0
    pushq $131
    jmp isr_common
isr132:
    pushq $0
    pushq $132
    jmp isr_common
isr133:
    pushq $0
    pushq $133
    jmp isr_common
isr134:
    pushq $0
    pushq $134
    jmp isr_common
isr135:
    pushq $0
    pushq $135
    jmp isr_common
isr136:
    pushq $0
    pushq $136
    jmp isr_common
isr137:
    pushq $0
    pushq $137
    jmp isr_common
isr138:
    pushq $0
    pushq $138
    jmp isr_common
isr139:
    pushq $0
    pushq $139
    jmp isr_common
isr140:
    pushq $0
    pushq $140
    jmp isr_common
isr141:
    pushq $0
    pushq $141
    jmp isr_common
isr142:
    pushq $0
    pushq $142
    jmp isr_common
isr143:
    pushq $0
    pushq $143
    jmp isr_common
isr144:
    pushq $0
    pushq $144
    jmp isr_common
isr145:
    pushq $0
    pushq $145
    jmp isr_common
isr146:
    pushq $0
    pushq $146
    jmp isr_common
isr147:
    pushq $0
    pushq $147
    jmp isr_common
isr148:
    pushq $0
    pushq $148
    jmp isr_common
isr149:
    pushq $0
    pushq $149
    jmp isr_common
isr150:
    pushq $0
    pushq $150
    jmp isr_common
isr151:
    pushq $0
    pushq $151
    jmp isr_common
isr152:
    pushq $0
    pushq $152
    jmp isr_common
isr153:
    pushq $0
    pushq $153
    jmp isr_common
isr154:
    pushq $0
    pushq $154
    jmp isr_common
isr155:
    pushq $0
    pushq $155
    jmp isr_common
isr156:
    pushq $0
    pushq $156
    jmp isr_common
isr157:
    pushq $0
    pushq $157
    jmp isr_common
isr158:
    pushq $0
    pushq $158
    jmp isr_common
isr159:
    pushq $0
    pushq $159
    jmp isr_common
isr160:
    pushq $0
    pushq $160
    jmp isr_common
isr161:
    pushq $0
    pushq $161
    jmp isr_common
isr162:
    pushq $0
    pushq $162
    jmp isr_common
isr163:
    pushq $0
    pushq $163
    jmp isr_common
isr164:
    pushq $0
    pushq $164
    jmp isr_common
isr165:
    pushq $0
    pushq $165
    jmp isr_common
isr166:
    pushq $0
    pushq $166
    jmp isr_common
isr167:
    pushq $0
    pushq $167
    jmp isr_common
isr168:
    pushq $0
    pushq $168
    jmp isr_common
isr169:
    pushq $0
    pushq $169
    jmp isr_common
isr170:
    pushq $0
    pushq $170
    jmp isr_common
isr171:
    pushq $0
    pushq $171
    jmp isr_common
isr172:
    pushq $0
    pushq $172
    jmp isr_common
isr173:
    pushq $0
    pushq $173
    jmp isr_common
isr174:
    pushq $0
    pushq $174
    jmp isr_common
isr175:
    pushq $0
    pushq $175
    jmp isr_common
isr176:
    pushq $0
    pushq $176
    jmp isr_common
isr177:
    pushq $0
    pushq $177
    jmp isr_common
isr178:
    pushq $0
    pushq $178
    jmp isr_common
isr179:
    pushq $0
    pushq $179
    jmp isr_common
isr180:
    pushq $0
    pushq $180
    jmp isr_common
isr181:
    pushq $0
    pushq $181
    jmp isr_common
isr182:
    pushq $0
    pushq $182
    jmp isr_common
isr183:
    pushq $0
    pushq $183
    jmp isr_common
isr184:
    pushq $0
    pushq $184
    jmp isr_common
isr185:
    pushq $0
    pushq $185
    jmp isr_common
isr186:
    pushq $0
    pushq $186
    jmp isr_common
isr187:
    pushq $0
    pushq $187
    jmp isr_common
isr188:
    pushq $0
    pushq $188
    jmp isr_common
isr189:
    pushq $0
    pushq $189
    jmp isr_common
isr190:
    pushq $0
    pushq $190
    jmp isr_common
isr191:
    pushq $0
    pushq $191
    jmp isr_common
isr192:
    pushq $0
    pushq $192
    jmp isr_common
isr193:
    pushq $0
    pushq $193
    jmp isr_common
isr194:
    pushq $0
    pushq $194
    jmp isr_common
isr195:
    pushq $0
    pushq $195
    jmp isr_common
isr196:
    pushq $0
    pushq $196
    jmp isr_common
isr197:
    pushq $0
    pushq $197
    jmp isr_common
isr198:
    pushq $0
    pushq $198
    jmp isr_common
isr199:
    pushq $0
    pushq $199
    jmp isr_common
isr200:
    pushq $0
    pushq $200
    jmp isr_common
isr201:
    pushq $0
    pushq $201
    jmp isr_common
isr202:
    pushq $0
    pushq $202
    jmp isr_common
isr203:
    pushq $0
    pushq $203
    jmp isr_common
isr204:
    pushq $0
    pushq $204
    jmp isr_common
isr205:
    pushq $0
    pushq $205
    jmp isr_common
isr206:
    pushq $0
    pushq $206
    jmp isr_common
isr207:
    pushq $0
    pushq $207
    jmp isr_common
isr208:
    pushq $0
    pushq $208
    jmp isr_common
isr209:
    pushq $0
    pushq $209
    jmp isr_common
isr210:
    pushq $0
    pushq $210
    jmp isr_common
isr211:
    pushq $0
    pushq $211
    jmp isr_common
isr212:
    pushq $0
    pushq $212
    jmp isr_common
isr213:
    pushq $0
    pushq $213
    jmp isr_common
isr214:
    pushq $0
    pushq $214
    jmp isr_common
isr215:
    pushq $0
    pushq $215
    jmp isr_common
isr216:
    pushq $0
    pushq $216
    jmp isr_common
isr217:
    pushq $0
    pushq $217
    jmp isr_common
isr218:
    pushq $0
    pushq $218
    jmp isr_common
isr219:
    pushq $0
    pushq $219
    jmp isr_common
isr220:
    pushq $0
    pushq $220
    jmp isr_common
isr221:
    pushq $0
    pushq $221
    jmp isr_common
isr222:
    pushq $0
    pushq $222
    jmp isr_common
isr223:
    pushq $0
    pushq $223
    jmp isr_common
isr224:
    pushq $0
    pushq $224
    jmp isr_common
isr225:
    pushq $0
    pushq $225
    jmp isr_common
isr226:
    pushq $0
    pushq $226
    jmp isr_common
isr227:
    pushq $0
    pushq $227
    jmp isr_common
isr228:
    pushq $0
    pushq $228
    jmp isr_common
isr229:
    pushq $0
    pushq $229
    jmp isr_common
isr230:
    pushq $0
    pushq $230
    jmp isr_common
isr231:
    pushq $0
    pushq $231
    jmp isr_common
isr232:
    pushq $0
    pushq $232
    jmp isr_common
isr233:
    pushq $0
    pushq $233
    jmp isr_common
isr234:
    pushq $0
    pushq $234
    jmp isr_common
isr235:
    pushq $0
    pushq $235
    jmp isr_common
isr236:
    pushq $0
    pushq $236
    jmp isr_common
isr237:
    pushq $0
    pushq $237
    jmp isr_common
isr238:
    pushq $0
    pushq $238
    jmp isr_common
isr239:
    pushq $0
    pushq $239
    jmp isr_common
isr240:
    pushq $0
    pushq $240
    jmp isr_common
isr241:
    pushq $0
    pushq $241
    jmp isr_common
isr242:
    pushq $0
    pushq $242
    jmp isr_common
isr243:
    pushq $0
    pushq $243
    jmp isr_common
isr244:
    pushq $0
    pushq $244
    jmp isr_common
isr245:
    pushq $0
    pushq $245
    jmp isr_common
isr246:
    pushq $0
    pushq $246
    jmp isr_common
isr247:
    pushq $0
    pushq $247
    jmp isr_common
isr248:
    pushq $0
    pushq $248
    jmp isr_common
isr249:
    pushq $0
    pushq $249
    jmp isr_common
isr250:
    pushq $0
    pushq $250
    jmp isr_common
isr251:
    pushq $0
    pushq $251
    jmp isr_common
isr252:
    pushq $0
    pushq $252
    jmp isr_common
isr253:
    pushq $0
    pushq $253
    jmp isr_common
isr254:
    pushq $0
    pushq $254
    jmp isr_common
isr255:
    pushq $0
    pushq $255
    jmp isr_common

isr_common:
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp, %rdi            /* arg: trap frame */
    movq %rsp, %rbx            /* keep frame address across the call */
    andq $-16, %rsp            /* SysV ABI stack alignment */
    call isr_dispatch
    movq %rbx, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16, %rsp             /* drop vector and error code */
    iretq

    .section .rodata
    .align 8
    .global isr_stub_table
isr_stub_table:
    .quad isr0, isr1, isr2, isr3, isr4, isr5, isr6, isr7
    .quad isr8, isr9, isr10, isr11, isr12, isr13, isr14, isr15
    .quad isr16, isr17, isr18, isr19, isr20, isr21, isr22, isr23
    .quad isr24, isr25, isr26, isr27, isr28, isr29, isr30, isr31
    .quad isr32, isr33, isr34, isr35, isr36, isr37, isr38, isr39
    .quad isr40, isr41, isr42, isr43, isr44, isr45, isr46, isr47
    .quad isr48, isr49, isr50, isr51, isr52, isr53, isr54, isr55
    .quad isr56, isr57, isr58, isr59, isr60, isr61, isr62, isr63
    .quad isr64, isr65, isr66, isr67, isr68, isr69, isr70, isr71
    .quad isr72, isr73, isr74, isr75, isr76, isr77, isr78, isr79
    .quad isr80, isr81, isr82, isr83, isr84, isr85, isr86, isr87
    .quad isr88, isr89, isr90, isr91, isr92, isr93, isr94, isr95
    .quad isr96, isr97, isr98, isr99, isr100, isr101, isr102, isr103
    .quad isr104, isr105, isr106, isr107, isr108, isr109, isr110, isr111
    .quad isr112, isr113, isr114, isr115, isr116, isr117, isr118, isr119
    .quad isr120, isr121, isr122, isr123, isr124, isr125, isr126, isr127
    .quad isr128, isr129, isr130, isr131, isr132, isr133, isr134, isr135
    .quad isr136, isr137, isr138, isr139, isr140, isr141, isr142, isr143
    .quad isr144, isr145, isr146, isr147, isr148, isr149, isr150, isr151
    .quad isr152, isr153, isr154, isr155, isr156, isr157, isr158, isr159
    .quad isr160, isr161, isr162, isr163, isr164, isr165, isr166, isr167
    .quad isr168, isr169, isr170, isr171, isr172, isr173, isr174, isr175
    .quad isr176, isr177, isr178, isr179, isr180, isr181, isr182, isr183
    .quad isr184, isr185, isr186, isr187, isr188, isr189, isr190, isr191
    .quad isr192, isr193, isr194, isr195, isr196, isr197, isr198, isr199
    .quad isr200, isr201, isr202, isr203, isr204, isr205, isr206, isr207
    .quad isr208, isr209, isr210, isr211, isr212, isr213, isr214, isr215
    .quad isr216, isr217, isr218, isr219, isr220, isr221, isr222, isr223
    .quad isr224, isr225, isr226, isr227, isr228, isr229, isr230, isr231
    .quad isr232, isr233, isr234, isr235, isr236, isr237, isr238, isr239
    .quad isr240, isr241, isr242, isr243, isr244, isr245, isr246, isr247
    .quad isr248, isr249, isr250, isr251, isr252, isr253, isr254, isr255

    .section .note.GNU-stack, "", @progbits

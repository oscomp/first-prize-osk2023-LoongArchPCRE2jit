SLJIT_API_FUNC_ATTRIBUTE const char* sljit_get_platform_name(void)
{
#if (defined SLJIT_CONFIG_LOONG_64 && SLJIT_CONFIG_LOONG_64)
    return "LoongArch-64" SLJIT_CPUINFO;
#else  /* !SLJIT_CONFIG_LOONG_64 */
    return "LoongArch-32" SLJIT_CPUINFO;
#endif /* SLJIT_CONFIG_LOONG_32 */
}

typedef sljit_u32 sljit_ins;

/* Length of an instruction word
   Both for LoongArch-32 and LoongArch-64 */
#define TMP_REG1 (SLJIT_NUMBER_OF_REGISTERS + 2)
#define TMP_REG2 (SLJIT_NUMBER_OF_REGISTERS + 3)
#define TMP_REG3 (SLJIT_NUMBER_OF_REGISTERS + 4)
#define TMP_ZERO 0

/* Flags are kept in volatile registers. */
#define EQUAL_FLAG (SLJIT_NUMBER_OF_REGISTERS + 5)
#define RETURN_ADDR_REG TMP_REG2
#define OTHER_FLAG (SLJIT_NUMBER_OF_REGISTERS + 6)

#define TMP_FREG1 (SLJIT_NUMBER_OF_FLOAT_REGISTERS + 1)
#define TMP_FREG2 (SLJIT_NUMBER_OF_FLOAT_REGISTERS + 2)

// clang-format off
/*
	All general-purpose register mapping

	0            always zero
	4-11         $a0-$a7
	16-20        $s2-$s6
	13-17        $t2-$t6
	22           $s9
	31-23        $s8-$s0
	3            $sp
	13           $t1
	1            $ra
	14           $t2
	12           $t0
2
*/

/* |             A              |          T            |                S                 | sp t1  ra t2  t0  t3 */
static const sljit_u8 reg_map[SLJIT_NUMBER_OF_REGISTERS + 7] = {
	0, 4, 5, 6, 7, 8, 9, 10, 11, 16, 17, 18, 19, 20, 22, 31, 30, 29, 28, 27, 26, 25, 24, 23, 3, 13, 1, 14, 12, 15
};

/*
	All float-point register mapping

	0            always zero
	0-7          $fa0-$fa7
	10-23        $ft2-$ft15
	31-24        $fs7-$fs0
	8            $ft0
	9            $ft1
*/

/* |           A           |                            T                             |            S             | TMP | */
static const sljit_u8 freg_map[SLJIT_NUMBER_OF_FLOAT_REGISTERS + 3] = {
	0, 0, 1, 2, 3, 4, 5, 6, 7, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 31, 29, 28, 27, 26, 25, 24, 8, 9,
};

// NOTE: MASK
#define OFFS16_IMM_MASK   0x03fffc00
#define CODE15_IMM_MASK   0x00007fff
#define SI12_IMM_MASK     0x003ffc00
#define SI20_IMM_MASK     0x01ffffe0
#define UI6_IMM_MASK      0x0000fc00
#define UI12_IMM_MASK     0x003ffc00
#define OPC6_MASK         0xfc000000
#define OPC7_MASK         0xfe000000
#define OPC10_MASK        0xffc00000

// NOTE: INSTRUCTION MACROS
#define RD(rd)     ((sljit_ins)reg_map[rd] << 0)
#define RJ(rj)     ((sljit_ins)reg_map[rj] << 5)
#define RK(rk)     ((sljit_ins)reg_map[rk] << 10)
#define FRD(rd)    ((sljit_ins)freg_map[rd] << 0)
#define FRJ(rj)    ((sljit_ins)freg_map[rj] << 5)
#define FRK(rk)    ((sljit_ins)freg_map[rk] << 10)


#define IMM_SI12(imm)       (((sljit_ins)(imm) << 10) & SI12_IMM_MASK)
#define IMM_SI20(imm)       (((sljit_ins)(imm) <<  5) & SI20_IMM_MASK)
#define IMM_UI6(imm)        (((sljit_ins)(imm) << 10) & UI6_IMM_MASK)
#define IMM_UI12(imm)       (((sljit_ins)(imm) << 10) & UI12_IMM_MASK)
#define IMM_OFFS16(imm)     (((sljit_ins)(imm) << 10) & OFFS16_IMM_MASK)
#define IMM_OFFS2PART(imm)  ((((sljit_ins)(imm) & 0xffff) << 10) | (((sljit_ins)(imm) >> 16) & 0x3ff))
#define IMM_CODE15(imm)     ((sljit_ins)(imm)  & CODE15_IMM_MASK)

// NOTE: OPCODES
#define ADD_D       0x00108000
#define ADDI_D      0x02c00000
#define AND         0x00148000
#define ANDI        0x03400000
#define PCADDI      0x18000000

// Branch
#define B           0x50000000
#define BL          0x54000000
#define BEQ         0x58000000
#define BNE         0x5c000000
#define BLT         0x60000000
#define BGE         0x64000000
#define BLTU        0x68000000
#define BGEU        0x6c000000
#define JIRL        0x4c000000

// ARITHMETIC
#define BREAK       0x002a0000
#define DIV_D       0x00220000
#define DIV_DU      0x00230000
#define XOR         0x00158000
#define XORI        0x03c00000
#define MUL_D       0x001d8000
#define MULH_D      0x001e0000
#define MULH_DU     0x001e8000
#define OR          0x00150000
#define ORI         0x03800000
#define MOD_D       0x00228000
#define MOD_DU      0x00238000
#define SUB_D       0x00118000
#define SLT         0x00120000
#define SLTI        0x02000000
#define SLTU        0x00128000
#define SLTUI       0x02400000

// SHIFT
#define SLL_D       0x00188000
#define SLLI_D      0x00410000
#define SRL_D       0x00190000
#define SRLI_D      0x00450000
#define SRA_D       0x00198000
#define SRAI_D      0x00490000

// FLOATING POINT
#define FADD_S      0x01008000
#define FDIV_S      0x01068000
#define FCMP_CEQ_S  0x0c120000
#define FLD_D       0x2b800000
#define FCMP_SLE_S  0x0c138000
#define FCMP_SLT_S  0x0c118000
#define FCVT_S_D    0x01191800
#define FFINT_S_W   0x011d1000
#define FTINTRM_W_S 0x011a0400
#define MOVGR2FR_W  0x0114a400
#define MOVFR2GR_S  0x0114b400
#define FMUL_S      0x01048000
#define FST_D       0x2bc00000
#define FMOV_S      0x01149400
#define FNEG_S      0x01141400
#define FABS_S      0x01140400
#define FSUB_S      0x01028000
#define FST_S       0x2b400000
															
// LOAD & STORE
#define LU12I_W     0x14000000
#define LU32I_D     0x16000000
#define LU52I_D     0x03000000
#define LD_D        0x28c00000
#define LD_W        0x28800000
#define ST_D        0x29c00000
#define ST_W        0x29800000

#define SIMM_MAX	  (0x7ff)
#define SIMM_MIN	  (-0x800)
#define BRANCH_MAX	(0x7fff)
#define BRANCH_MIN	(-0x8000)
#define JUMP_MAX	  (0x1ffffff)
#define JUMP_MIN	  (-0x2000000)

#define S32_MAX     (0x7ffff7ffl)
#define S32_MIN     (-0x80000000l)
#define S44_MAX     (0x7fffffff7ffl)
#define S52_MAX     (0x7ffffffffffffl)

#define LU12I_IMM(imm)    (((sljit_ins)(imm) << 5) & SI20_IMM_MASK)
// clang-format on

static sljit_s32 push_inst(struct sljit_compiler* compiler, sljit_ins ins)
{
    sljit_ins* ptr = (sljit_ins*)ensure_buf(compiler, sizeof(sljit_ins));
    FAIL_IF(!ptr);
    *ptr = ins;
    compiler->size++;
    return SLJIT_SUCCESS;
}

static SLJIT_INLINE sljit_ins* detect_jump_type(struct sljit_jump* jump, sljit_ins* code, sljit_sw executable_offset)
{
    sljit_sw diff;
    sljit_uw target_addr;
    sljit_ins* inst;

    inst = (sljit_ins*)jump->addr;

    if (jump->flags & SLJIT_REWRITABLE_JUMP)
        goto exit;

    if (jump->flags & JUMP_ADDR)
        target_addr = jump->u.target;
    else {
        SLJIT_ASSERT(jump->flags & JUMP_LABEL);
        target_addr = (sljit_uw)(code + jump->u.label->size) + (sljit_uw)executable_offset;
    }

    diff = (sljit_sw)target_addr - (sljit_sw)inst - executable_offset;

    if (jump->flags & IS_COND) {
        inst--;
        diff += SSIZE_OF(ins);

        if (diff >= BRANCH_MIN && diff <= BRANCH_MAX) {
            jump->flags |= PATCH_B;
            inst[0] = (inst[0] & ~OFFS16_IMM_MASK) ^ (1 << 26);
            jump->addr = (sljit_uw)inst;
            return inst;
        }

        inst++;
        diff -= SSIZE_OF(ins);
    }

    if (diff >= JUMP_MIN && diff <= JUMP_MAX) {
        if (jump->flags & IS_COND) {
            inst[-1] -= (sljit_ins)(5 << 10);
        }

        jump->flags |= PATCH_J;
        return inst;
    }

    if (diff >= S32_MIN && diff <= S32_MAX) {
        if (jump->flags & IS_COND)
            inst[-1] -= (sljit_ins)(4 << 10);

        jump->flags |= PATCH_REL32;
        inst[1] = inst[0];
        return inst + 1;
    }

    if (target_addr <= (sljit_uw)S32_MAX) {
        if (jump->flags & IS_COND)
            inst[-1] -= (sljit_ins)(4 << 10);

        jump->flags |= PATCH_ABS32;
        inst[1] = inst[0];
        return inst + 1;
    }

    if (target_addr <= S44_MAX) {
        if (jump->flags & IS_COND)
            inst[-1] -= (sljit_ins)(2 << 10);

        jump->flags |= PATCH_ABS44;
        inst[3] = inst[0];
        return inst + 3;
    }

    if (target_addr <= S52_MAX) {
        if (jump->flags & IS_COND)
            inst[-1] -= (sljit_ins)(1 << 10);

        jump->flags |= PATCH_ABS52;
        inst[4] = inst[0];
        return inst + 4;
    }

exit:
    inst[5] = inst[0];
    return inst + 5;
}

static SLJIT_INLINE sljit_sw put_label_get_length(struct sljit_put_label* put_label, sljit_uw max_label)
{
    if (max_label <= (sljit_uw)S32_MAX) {
        put_label->flags = PATCH_ABS32;
        return 1;
    }

    if (max_label <= S44_MAX) {
        put_label->flags = PATCH_ABS44;
        return 3;
    }

    if (max_label <= S52_MAX) {
        put_label->flags = PATCH_ABS52;
        return 4;
    }

    put_label->flags = 0;
    return 5;
}

static SLJIT_INLINE void load_addr_to_reg(void* dst, sljit_u32 reg)
{
    struct sljit_jump* jump = NULL;
    struct sljit_put_label* put_label;
    sljit_uw flags;
    sljit_ins* inst;
    sljit_sw high;
    sljit_uw addr;

    if (reg != 0) {
        jump = (struct sljit_jump*)dst;
        flags = jump->flags;
        inst = (sljit_ins*)jump->addr;
        addr = (flags & JUMP_LABEL) ? jump->u.label->addr : jump->u.target;
    } else {
        put_label = (struct sljit_put_label*)dst;
        flags = put_label->flags;
        inst = (sljit_ins*)put_label->addr;
        addr = put_label->label->addr;
        reg = *inst;
    }

    if ((addr & 0x800) != 0)
        addr += 0x1000;

    if (flags & PATCH_ABS32) {
        SLJIT_ASSERT(addr <= S32_MAX);
        inst[0] = LU12I_W | RD(reg) | LU12I_IMM((sljit_sw)addr >> 12);
    } else if (flags & PATCH_ABS44) {
        high = (sljit_sw)addr >> 12;
        SLJIT_ASSERT((sljit_uw)high <= 0x7fffffff);

        if (high > S32_MAX) {
            SLJIT_ASSERT((high & 0x800) != 0);
            inst[0] = LU12I_W | RD(reg) | LU12I_IMM(0x80000000u >> 12);
            inst[1] = XORI | RD(reg) | RJ(reg) | IMM_UI12(high);
        } else {
            if ((high & 0x800) != 0)
                high += 0x1000;

            inst[0] = LU12I_W | RD(reg) | LU12I_IMM((sljit_sw)high >> 12);
            inst[1] = ADDI_D | RD(reg) | RJ(reg) | IMM_SI12(high);
        }

        inst[2] = SLLI_D | RD(reg) | RJ(reg) | IMM_UI6(12);
        inst += 2;
    } else {
        high = (sljit_sw)addr >> 32;
        if ((addr & 0x80000000l) != 0)
            high = ~high;
        if ((high & 0x800) != 0)
            high += 0x1000;

        if (flags & PATCH_ABS52) {
            SLJIT_ASSERT(addr <= S52_MAX);
            inst[0] = LU12I_W | RD(TMP_REG3) | LU12I_IMM(high);
        } else {
            inst[0] = LU12I_W | RD(TMP_REG3) | LU12I_IMM(high >> 12);
            inst[1] = ADDI_D | RD(TMP_REG3) | RJ(TMP_REG3) | IMM_SI12((sljit_ins)high);
            inst++;
        }
        inst[1] = LU12I_W | RD(reg) | LU12I_IMM((sljit_sw)addr >> 12);
        inst[2] = SLLI_D | RD(TMP_REG3) | RJ(TMP_REG3) | IMM_UI6((flags & PATCH_ABS52) ? 20 : 32);
        inst[3] = XOR | RD(reg) | RJ(reg) | RK(TMP_REG3);
        inst += 3;
    }

    if (jump != NULL) {
        SLJIT_ASSERT((inst[1] & OPC6_MASK) == JIRL);
        // HACK: HAHAHAHHA O HO!
        inst[1] = (inst[1] & ~OFFS16_IMM_MASK) | IMM_OFFS16(((sljit_sw)addr & 0xfff) >> 2);
    } else
        inst[1] = ADDI_D | RD(reg) | RJ(reg) | IMM_SI12(addr);
}

SLJIT_API_FUNC_ATTRIBUTE void* sljit_generate_code(struct sljit_compiler* compiler)
{
    struct sljit_memory_fragment* buf;
    sljit_ins* code;
    sljit_ins* code_ptr;
    sljit_ins* buf_ptr;
    sljit_ins* buf_end;
    sljit_uw word_count;
    sljit_uw next_addr;
    sljit_sw executable_offset;
    sljit_uw addr;

    struct sljit_label* label;
    struct sljit_jump* jump;
    struct sljit_const* const_;
    struct sljit_put_label* put_label;

    CHECK_ERROR_PTR();
    CHECK_PTR(check_sljit_generate_code(compiler));
    reverse_buf(compiler);

    code = (sljit_ins*)SLJIT_MALLOC_EXEC(compiler->size * sizeof(sljit_ins), compiler->exec_allocator_data);
    PTR_FAIL_WITH_EXEC_IF(code);
    buf = compiler->buf;

    code_ptr = code;
    word_count = 0;
    next_addr = 0;
    executable_offset = SLJIT_EXEC_OFFSET(code);

    label = compiler->labels;
    jump = compiler->jumps;
    const_ = compiler->consts;
    put_label = compiler->put_labels;

    do {
        buf_ptr = (sljit_ins*)buf->memory;
        buf_end = buf_ptr + (buf->used_size >> 2);
        do {
            *code_ptr = *buf_ptr++;
            if (next_addr == word_count) {
                SLJIT_ASSERT(!label || label->size >= word_count);
                SLJIT_ASSERT(!jump || jump->addr >= word_count);
                SLJIT_ASSERT(!const_ || const_->addr >= word_count);
                SLJIT_ASSERT(!put_label || put_label->addr >= word_count);

                /* These structures are ordered by their address. */
                if (label && label->size == word_count) {
                    label->addr = (sljit_uw)SLJIT_ADD_EXEC_OFFSET(code_ptr, executable_offset);
                    label->size = (sljit_uw)(code_ptr - code);
                    label = label->next;
                }
                if (jump && jump->addr == word_count) {
                    word_count += 5;
                    jump->addr = (sljit_uw)code_ptr;
                    code_ptr = detect_jump_type(jump, code, executable_offset);
                    jump = jump->next;
                }
                if (const_ && const_->addr == word_count) {
                    const_->addr = (sljit_uw)code_ptr;
                    const_ = const_->next;
                }
                if (put_label && put_label->addr == word_count) {
                    SLJIT_ASSERT(put_label->label);
                    put_label->addr = (sljit_uw)code_ptr;
                    code_ptr += put_label_get_length(
                        put_label, (sljit_uw)(SLJIT_ADD_EXEC_OFFSET(code, executable_offset) + put_label->label->size));
                    word_count += 5;
                    put_label = put_label->next;
                }
                next_addr = compute_next_addr(label, jump, const_, put_label);
            }
            code_ptr++;
            word_count++;
        } while (buf_ptr < buf_end);

        buf = buf->next;
    } while (buf);

    if (label && label->size == word_count) {
        label->addr = (sljit_uw)code_ptr;
        label->size = (sljit_uw)(code_ptr - code);
        label = label->next;
    }

    SLJIT_ASSERT(!label);
    SLJIT_ASSERT(!jump);
    SLJIT_ASSERT(!const_);
    SLJIT_ASSERT(!put_label);
    SLJIT_ASSERT(code_ptr - code <= (sljit_sw)compiler->size);

    jump = compiler->jumps;
    while (jump) {
        do {
            if (!(jump->flags & (PATCH_B | PATCH_J | PATCH_REL32))) {
                load_addr_to_reg(jump, TMP_REG1);
                break;
            }

            addr = (jump->flags & JUMP_LABEL) ? jump->u.label->addr : jump->u.target;
            buf_ptr = (sljit_ins*)jump->addr;
            addr -= (sljit_uw)SLJIT_ADD_EXEC_OFFSET(buf_ptr, executable_offset);
            if (jump->flags & PATCH_B) {
                SLJIT_ASSERT((sljit_sw)addr >= BRANCH_MIN && (sljit_sw)addr <= BRANCH_MAX);
                addr = ((addr >> 2) & 0xffff) << 10;
                buf_ptr[0] |= (sljit_ins)addr;
                break;
            }

            if (jump->flags & PATCH_REL32) {
                SLJIT_ASSERT((sljit_sw)addr >= S32_MIN && (sljit_sw)addr <= S32_MAX);

                if ((addr & 0x800) != 0)
                    addr += 0x1000;

                buf_ptr[0] = PCADDI | RD(TMP_REG1) | (sljit_ins)IMM_SI20((sljit_sw)addr);
                SLJIT_ASSERT((buf_ptr[1] & OPC6_MASK) == JIRL);
                buf_ptr[1] |= IMM_OFFS16(((sljit_ins)addr & 0xfff) >> 12);
                break;
            }

            SLJIT_ASSERT((sljit_sw)addr >= JUMP_MIN && (sljit_sw)addr <= JUMP_MAX);
            if (jump->flags & IS_CALL)
                buf_ptr[0] = BL | (sljit_ins)IMM_OFFS2PART((addr >> 2));
            else
                buf_ptr[0] = B | (sljit_ins)IMM_OFFS2PART((addr >> 2));

        } while (0);
        jump = jump->next;
    }

    put_label = compiler->put_labels;
    while (put_label) {
        load_addr_to_reg(put_label, 0);
        put_label = put_label->next;
    }

    compiler->error = SLJIT_ERR_COMPILED;
    compiler->executable_offset = executable_offset;
    compiler->executable_size = (sljit_uw)(code_ptr - code) * sizeof(sljit_ins);

    code = (sljit_ins*)SLJIT_ADD_EXEC_OFFSET(code, executable_offset);
    code_ptr = (sljit_ins*)SLJIT_ADD_EXEC_OFFSET(code_ptr, executable_offset);

    SLJIT_CACHE_FLUSH(code, code_ptr);
    SLJIT_UPDATE_WX_FLAGS(code, code_ptr, 1);
    return code;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_has_cpu_feature(sljit_s32 feature_type)
{
    switch (feature_type) {
    case SLJIT_HAS_FPU:
        return 1;
    case SLJIT_HAS_ZERO_REGISTER:
    case SLJIT_HAS_COPY_F32:
    case SLJIT_HAS_COPY_F64:
        return 0;
    default:
        return 0;
    }
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_cmp_info(sljit_s32 type)
{
    return (type >= SLJIT_ORDERED_EQUAL && type <= SLJIT_ORDERED_LESS_EQUAL);
}

/* --------------------------------------------------------------------- */
/*  Entry, exit                                                          */
/* --------------------------------------------------------------------- */

/* Creates an index in data_transfer_insts array. */
#define LOAD_DATA 0x01
#define WORD_DATA 0x00
#define BYTE_DATA 0x02
#define HALF_DATA 0x04
#define INT_DATA 0x06
#define SIGNED_DATA 0x08
/* Separates integer and floating point registers */
#define GPR_REG 0x0f
#define DOUBLE_DATA 0x10
#define SINGLE_DATA 0x12

#define MEM_MASK 0x1f

#define ARG_TEST 0x00020
#define ALT_KEEP_CACHE 0x00040
#define CUMULATIVE_OP 0x00080
#define IMM_OP 0x00100
#define MOVE_OP 0x00200
#define SRC2_IMM 0x00400

#define UNUSED_DEST 0x00800
#define REG_DEST 0x01000
#define REG1_SOURCE 0x02000
#define REG2_SOURCE 0x04000
#define SLOW_SRC1 0x08000
#define SLOW_SRC2 0x10000
#define SLOW_DEST 0x20000

#define STACK_STORE ST_D
#define STACK_LOAD LD_D

#if (defined SLJIT_CONFIG_LOONG_64 && SLJIT_CONFIG_LOONG_64)
#    include "sljitNativeLOONG_64.c"
#endif

#define STACK_MAX_DISTANCE (-SIMM_MIN)

static sljit_s32 emit_op_mem(struct sljit_compiler* compiler, sljit_s32 flags, sljit_s32 reg, sljit_s32 arg, sljit_sw argw);

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_enter(struct sljit_compiler* compiler, sljit_s32 options, sljit_s32 arg_types,
    sljit_s32 scratches, sljit_s32 saveds, sljit_s32 fscratches, sljit_s32 fsaveds, sljit_s32 local_size)
{
    sljit_s32 i, tmp, offset;
    sljit_s32 saved_arg_count = SLJIT_KEPT_SAVEDS_COUNT(options);

    CHECK_ERROR();
    CHECK(check_sljit_emit_enter(compiler, options, arg_types, scratches, saveds, fscratches, fsaveds, local_size));
    set_emit_enter(compiler, options, arg_types, scratches, saveds, fscratches, fsaveds, local_size);

    local_size += GET_SAVED_REGISTERS_SIZE(scratches, saveds - saved_arg_count, 1);
    local_size += GET_SAVED_FLOAT_REGISTERS_SIZE(fscratches, fsaveds, f64);
    local_size = (local_size + SLJIT_LOCALS_OFFSET + 15) & ~0xf;
    compiler->local_size = local_size;

    if (local_size <= STACK_MAX_DISTANCE) {
        /* Frequent case. */
        FAIL_IF(push_inst(compiler, ADDI_D | RD(SLJIT_SP) | RJ(SLJIT_SP) | IMM_SI12(-local_size)));
        offset = local_size - SSIZE_OF(sw);
        local_size = 0;
    } else {
        FAIL_IF(push_inst(compiler, ADDI_D | RD(SLJIT_SP) | RJ(SLJIT_SP) | IMM_SI12(STACK_MAX_DISTANCE)));
        local_size -= STACK_MAX_DISTANCE;

        if (local_size > STACK_MAX_DISTANCE)
            FAIL_IF(load_immediate(compiler, TMP_REG1, local_size, TMP_REG3));
        offset = STACK_MAX_DISTANCE - SSIZE_OF(sw);
    }

    FAIL_IF(push_inst(compiler, ST_D | RJ(SLJIT_SP) | RD(RETURN_ADDR_REG) | IMM_SI12(offset)));

    tmp = SLJIT_S0 - saveds;
    for (i = SLJIT_S0 - saved_arg_count; i > tmp; i--) {
        offset -= SSIZE_OF(sw);
        FAIL_IF(push_inst(compiler, ST_D | RJ(SLJIT_SP) | RD(i) | IMM_SI12(offset)));
    }

    for (i = scratches; i >= SLJIT_FIRST_SAVED_REG; i--) {
        offset -= SSIZE_OF(sw);
        FAIL_IF(push_inst(compiler, ST_D | RJ(SLJIT_SP) | RD(i) | IMM_SI12(offset)));
    }

    tmp = SLJIT_FS0 - fsaveds;
    for (i = SLJIT_FS0; i > tmp; i--) {
        offset -= SSIZE_OF(f64);
        FAIL_IF(push_inst(compiler, FST_D | RJ(SLJIT_SP) | FRD(i) | IMM_SI12(offset)));
    }

    for (i = fscratches; i >= SLJIT_FIRST_SAVED_FLOAT_REG; i--) {
        offset -= SSIZE_OF(f64);
        FAIL_IF(push_inst(compiler, FST_D | RJ(SLJIT_SP) | FRD(i) | IMM_SI12(offset)));
    }

    if (local_size > STACK_MAX_DISTANCE)
        FAIL_IF(push_inst(compiler, SUB_D | RD(SLJIT_SP) | RJ(SLJIT_SP) | RK(TMP_REG1)));
    else if (local_size > 0)
        FAIL_IF(push_inst(compiler, ADDI_D | RD(SLJIT_SP) | RJ(SLJIT_SP) | IMM_SI12(-local_size)));

    if (options & SLJIT_ENTER_REG_ARG)
        return SLJIT_SUCCESS;

    arg_types >>= SLJIT_ARG_SHIFT;
    saved_arg_count = 0;
    tmp = SLJIT_R0;

    while (arg_types > 0) {
        if ((arg_types & SLJIT_ARG_MASK) < SLJIT_ARG_TYPE_F64) {
            if (!(arg_types & SLJIT_ARG_TYPE_SCRATCH_REG)) {
                FAIL_IF(push_inst(compiler, ADDI_D | RD(SLJIT_S0 - saved_arg_count) | RJ(tmp) | IMM_SI12(0)));
                saved_arg_count++;
            }
            tmp++;
        }

        arg_types >>= SLJIT_ARG_SHIFT;
    }

    return SLJIT_SUCCESS;
}

#undef STACK_MAX_DISTANCE

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_set_context(struct sljit_compiler* compiler, sljit_s32 options, sljit_s32 arg_types,
    sljit_s32 scratches, sljit_s32 saveds, sljit_s32 fscratches, sljit_s32 fsaveds, sljit_s32 local_size)
{
    CHECK_ERROR();
    CHECK(check_sljit_set_context(compiler, options, arg_types, scratches, saveds, fscratches, fsaveds, local_size));
    set_set_context(compiler, options, arg_types, scratches, saveds, fscratches, fsaveds, local_size);

    local_size += GET_SAVED_REGISTERS_SIZE(scratches, saveds - SLJIT_KEPT_SAVEDS_COUNT(options), 1);
    local_size += GET_SAVED_FLOAT_REGISTERS_SIZE(fscratches, fsaveds, f64);
    compiler->local_size = (local_size + SLJIT_LOCALS_OFFSET + 15) & ~0xf;

    return SLJIT_SUCCESS;
}

#define STACK_MAX_DISTANCE (-SIMM_MIN - 16)

static sljit_s32 emit_stack_frame_release(struct sljit_compiler* compiler, sljit_s32 is_return_to)
{
    sljit_s32 i, tmp, offset;
    sljit_s32 local_size = compiler->local_size;

    if (local_size > STACK_MAX_DISTANCE) {
        local_size -= STACK_MAX_DISTANCE;

        if (local_size > STACK_MAX_DISTANCE) {
            FAIL_IF(load_immediate(compiler, TMP_REG2, local_size, TMP_REG3));
            FAIL_IF(push_inst(compiler, ADD_D | RD(SLJIT_SP) | RJ(SLJIT_SP) | RK(TMP_REG2)));
        } else
            FAIL_IF(push_inst(compiler, ADDI_D | RD(SLJIT_SP) | RJ(SLJIT_SP) | IMM_SI12(local_size)));

        local_size = STACK_MAX_DISTANCE;
    }

    SLJIT_ASSERT(local_size > 0);

    offset = local_size - SSIZE_OF(sw);
    if (!is_return_to)
        FAIL_IF(push_inst(compiler, STACK_LOAD | RD(RETURN_ADDR_REG) | RJ(SLJIT_SP) | IMM_SI12(offset)));

    tmp = SLJIT_S0 - compiler->saveds;
    for (i = SLJIT_S0 - SLJIT_KEPT_SAVEDS_COUNT(compiler->options); i > tmp; i--) {
        offset -= SSIZE_OF(sw);
        FAIL_IF(push_inst(compiler, STACK_LOAD | RD(i) | RJ(SLJIT_SP) | IMM_SI12(offset)));
    }

    for (i = compiler->scratches; i >= SLJIT_FIRST_SAVED_REG; i--) {
        offset -= SSIZE_OF(sw);
        FAIL_IF(push_inst(compiler, STACK_LOAD | RD(i) | RJ(SLJIT_SP) | IMM_SI12(offset)));
    }

    tmp = SLJIT_FS0 - compiler->fsaveds;
    for (i = SLJIT_FS0; i > tmp; i--) {
        offset -= SSIZE_OF(f64);
        FAIL_IF(push_inst(compiler, FLD_D | FRD(i) | RJ(SLJIT_SP) | IMM_SI12(offset)));
    }

    for (i = compiler->fscratches; i >= SLJIT_FIRST_SAVED_FLOAT_REG; i--) {
        offset -= SSIZE_OF(f64);
        FAIL_IF(push_inst(compiler, FLD_D | FRD(i) | RJ(SLJIT_SP) | IMM_SI12(offset)));
    }

    return push_inst(compiler, ADDI_D | RD(SLJIT_SP) | RJ(SLJIT_SP) | IMM_SI12(local_size));
}

#undef STACK_MAX_DISTANCE

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_return_void(struct sljit_compiler* compiler)
{
    CHECK_ERROR();
    CHECK(check_sljit_emit_return_void(compiler));

    FAIL_IF(emit_stack_frame_release(compiler, 0));
    return push_inst(compiler, JIRL | RD(TMP_ZERO) | RJ(RETURN_ADDR_REG) | IMM_OFFS16(0));
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_return_to(struct sljit_compiler* compiler, sljit_s32 src, sljit_sw srcw)
{
    CHECK_ERROR();
    CHECK(check_sljit_emit_return_to(compiler, src, srcw));

    if (src & SLJIT_MEM) {
        ADJUST_LOCAL_OFFSET(src, srcw);
        FAIL_IF(emit_op_mem(compiler, WORD_DATA | LOAD_DATA, TMP_REG1, src, srcw));
        src = TMP_REG1;
        srcw = 0;
    } else if (src >= SLJIT_FIRST_SAVED_REG && src <= (SLJIT_S0 - SLJIT_KEPT_SAVEDS_COUNT(compiler->options))) {
        FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG1) | RJ(src) | IMM_SI12(0)));
        src = TMP_REG1;
        srcw = 0;
    }

    FAIL_IF(emit_stack_frame_release(compiler, 1));

    SLJIT_SKIP_CHECKS(compiler);
    return sljit_emit_ijump(compiler, SLJIT_JUMP, src, srcw);
}

/* --------------------------------------------------------------------- */
/*  Operators                                                            */
/* --------------------------------------------------------------------- */

#define OPC10(o) ((sljit_ins)(o) << 22)
static const sljit_ins data_transfer_insts[16 + 4] = {
    ST_D,                // sd
    LD_D,                // ld
    OPC10(0b0010100100), // st.b // 00101010
    OPC10(0b0010101000), // ld.bu
    OPC10(0b0010100101), // st.h
    OPC10(0b0010101001), // ld.hu
    ST_W,                // st.w
    OPC10(0b0010101010), // ld.wu

    ST_D,                // sd
    LD_D,                // ld
    OPC10(0b0010100100), // st.b
    OPC10(0b0010100000), // ld.b
    OPC10(0b0010100101), // st.h
    OPC10(0b0010100001), // ld.h
    ST_W,                // st.w
    LD_W,                // ld.w

    FST_D,               // fst.d
    FLD_D,               // fld.d
    FST_S,               // fst.s
    OPC10(0b0010101100), // fld.s
};
#undef OPC10

static sljit_s32 push_mem_inst(struct sljit_compiler* compiler, sljit_s32 flags, sljit_s32 reg, sljit_s32 base, sljit_sw offset)
{
    sljit_ins ins;

    SLJIT_ASSERT(FAST_IS_REG(base) && offset <= 0xfff && offset >= SIMM_MIN);

    ins = data_transfer_insts[flags & MEM_MASK] | RJ(base);
    ins |= ((flags & MEM_MASK) <= GPR_REG ? RD(reg) : FRD(reg)) | IMM_SI12(offset);

    return push_inst(compiler, ins);
}

/* Can perform an operation using at most 1 instruction. */
static sljit_s32 getput_arg_fast(struct sljit_compiler* compiler, sljit_s32 flags, sljit_s32 reg, sljit_s32 arg, sljit_sw argw)
{

    SLJIT_ASSERT(arg & SLJIT_MEM);

    if (!(arg & OFFS_REG_MASK) && argw <= SIMM_MAX && argw >= SIMM_MIN) {
        /* Works for both absoulte and relative addresses. */
        if (SLJIT_UNLIKELY(flags & ARG_TEST))
            return 1;

        FAIL_IF(push_mem_inst(compiler, flags, reg, arg & REG_MASK, argw));
        return -1;
    }
    return 0;
}

#define TO_ARGW_HI(argw) (((argw) & ~0xfff) + (((argw)&0x800) ? 0x1000 : 0))

static sljit_s32 can_cache(sljit_s32 arg, sljit_sw argw, sljit_s32 next_arg, sljit_sw next_argw)
{
    SLJIT_ASSERT((arg & SLJIT_MEM) && (next_arg & SLJIT_MEM));

    /* Simple operation except for updates. */
    if (arg & OFFS_REG_MASK) {
        argw &= 0x3;
        next_argw &= 0x3;
        if (argw && argw == next_argw && (arg == next_arg || (arg & OFFS_REG_MASK) == (next_arg & OFFS_REG_MASK)))
            return 1;
        return 0;
    }

    if (arg == next_arg) {
        if (((next_argw - argw) <= SIMM_MAX && (next_argw - argw) >= SIMM_MIN) || TO_ARGW_HI(argw) == TO_ARGW_HI(next_argw))
            return 1;
        return 0;
    }

    return 0;
}

/* Emit the necessary instructions. See can_cache above. */
static sljit_s32 getput_arg(struct sljit_compiler* compiler, sljit_s32 flags, sljit_s32 reg, sljit_s32 arg, sljit_sw argw,
    sljit_s32 next_arg, sljit_sw next_argw)
{
    sljit_s32 base = arg & REG_MASK;
    sljit_s32 tmp_r = TMP_REG1;
    sljit_sw offset, argw_hi;

    SLJIT_ASSERT(arg & SLJIT_MEM);
    if (!(next_arg & SLJIT_MEM)) {
        next_arg = 0;
        next_argw = 0;
    }

    /* Since tmp can be the same as base or offset registers,
     * these might be unavailable after modifying tmp. */
    if ((flags & MEM_MASK) <= GPR_REG && (flags & LOAD_DATA))
        tmp_r = reg;

    if (SLJIT_UNLIKELY(arg & OFFS_REG_MASK)) {
        argw &= 0x3;

        /* Using the cache. */
        if (argw == compiler->cache_argw) {
            if (arg == compiler->cache_arg)
                return push_mem_inst(compiler, flags, reg, TMP_REG3, 0);

            if ((SLJIT_MEM | (arg & OFFS_REG_MASK)) == compiler->cache_arg) {
                if (arg == next_arg && argw == (next_argw & 0x3)) {
                    compiler->cache_arg = arg;
                    compiler->cache_argw = argw;
                    FAIL_IF(push_inst(compiler, ADD_D | RD(TMP_REG3) | RJ(TMP_REG3) | RK(base)));
                    return push_mem_inst(compiler, flags, reg, TMP_REG3, 0);
                }
                FAIL_IF(push_inst(compiler, ADD_D | RD(tmp_r) | RJ(base) | RK(TMP_REG3)));
                return push_mem_inst(compiler, flags, reg, tmp_r, 0);
            }
        }

        if (SLJIT_UNLIKELY(argw)) {
            compiler->cache_arg = SLJIT_MEM | (arg & OFFS_REG_MASK);
            compiler->cache_argw = argw;
            FAIL_IF(push_inst(compiler, SLLI_D | RD(TMP_REG3) | RJ(OFFS_REG(arg)) | IMM_UI6(argw)));
        }

        if (arg == next_arg && argw == (next_argw & 0x3)) {
            compiler->cache_arg = arg;
            compiler->cache_argw = argw;
            FAIL_IF(push_inst(compiler, ADD_D | RD(TMP_REG3) | RJ(base) | RK(!argw ? OFFS_REG(arg) : TMP_REG3)));
            tmp_r = TMP_REG3;
        } else
            FAIL_IF(push_inst(compiler, ADD_D | RD(tmp_r) | RJ(base) | RK(!argw ? OFFS_REG(arg) : TMP_REG3)));
        return push_mem_inst(compiler, flags, reg, tmp_r, 0);
    }

    if (compiler->cache_arg == arg && argw - compiler->cache_argw <= SIMM_MAX && argw - compiler->cache_argw >= SIMM_MIN)
        return push_mem_inst(compiler, flags, reg, TMP_REG3, argw - compiler->cache_argw);

    if (compiler->cache_arg == SLJIT_MEM && (argw - compiler->cache_argw <= SIMM_MAX)
        && (argw - compiler->cache_argw >= SIMM_MIN)) {
        offset = argw - compiler->cache_argw;
    } else {
        compiler->cache_arg = SLJIT_MEM;

        argw_hi = TO_ARGW_HI(argw);

        if (tmp_r == base)
            tmp_r = TMP_REG2;

        if (next_arg && next_argw - argw <= SIMM_MAX && next_argw - argw >= SIMM_MIN && argw_hi != TO_ARGW_HI(next_argw)) {
            FAIL_IF(load_immediate(compiler, TMP_REG3, argw, tmp_r));
            compiler->cache_argw = argw;
            offset = 0;
        } else {
            FAIL_IF(load_immediate(compiler, TMP_REG3, argw_hi, tmp_r));
            compiler->cache_argw = argw_hi;
            offset = argw & 0xfff;
            argw = argw_hi;
        }
    }

    if (!base)
        return push_mem_inst(compiler, flags, reg, TMP_REG3, offset);

    if (arg == next_arg && next_argw - argw <= SIMM_MAX && next_argw - argw >= SIMM_MIN) {
        compiler->cache_arg = arg;
        FAIL_IF(push_inst(compiler, ADD_D | RD(TMP_REG3) | RJ(TMP_REG3) | RK(base)));
        return push_mem_inst(compiler, flags, reg, TMP_REG3, offset);
    }

    FAIL_IF(push_inst(compiler, ADD_D | RD(tmp_r) | RJ(TMP_REG3) | RK(base)));
    return push_mem_inst(compiler, flags, reg, tmp_r, offset);
}

static sljit_s32 emit_op_mem(struct sljit_compiler* compiler, sljit_s32 flags, sljit_s32 reg, sljit_s32 arg, sljit_sw argw)
{
    sljit_s32 base = arg & REG_MASK;
    sljit_s32 tmp_r = TMP_REG1;

    if (getput_arg_fast(compiler, flags, reg, arg, argw))
        return compiler->error;

    if ((flags & MEM_MASK) <= GPR_REG && (flags & LOAD_DATA))
        tmp_r = reg;

    if (SLJIT_UNLIKELY(arg & OFFS_REG_MASK)) {
        argw &= 0x3;

        if (SLJIT_UNLIKELY(argw)) {
            FAIL_IF(push_inst(compiler, SLLI_D | RD(tmp_r) | RJ(OFFS_REG(arg)) | IMM_UI6(argw)));
            FAIL_IF(push_inst(compiler, ADD_D | RD(tmp_r) | RJ(tmp_r) | RK(base)));
        } else
            FAIL_IF(push_inst(compiler, ADD_D | RD(tmp_r) | RJ(base) | RK(OFFS_REG(arg))));

        argw = 0;
    } else {
        FAIL_IF(load_immediate(compiler, tmp_r, TO_ARGW_HI(argw), TMP_REG3));

        if (base != 0)
            FAIL_IF(push_inst(compiler, ADD_D | RD(tmp_r) | RJ(tmp_r) | RK(base)));
    }

    return push_mem_inst(compiler, flags, reg, tmp_r, argw & 0xfff);
}

static SLJIT_INLINE sljit_s32 emit_op_mem2(struct sljit_compiler* compiler, sljit_s32 flags, sljit_s32 reg, sljit_s32 arg1,
    sljit_sw arg1w, sljit_s32 arg2, sljit_sw arg2w)
{
    if (getput_arg_fast(compiler, flags, reg, arg1, arg1w))
        return compiler->error;
    return getput_arg(compiler, flags, reg, arg1, arg1w, arg2, arg2w);
}

#define WORD word
#define WORD_32 (1 << 15)
#define WORW32(inst, flag) ((inst) - (flag))
#define WORW32_2(inst, flag) ((inst) - (flag | (flag << 1)))

static sljit_s32 emit_clz_ctz(struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw src)
{
    sljit_s32 is_clz = (GET_OPCODE(op) == SLJIT_CLZ);
    sljit_ins word = (op & SLJIT_32) << 14;
    sljit_ins max = (op & SLJIT_32) ? 32 : 64;

    SLJIT_ASSERT(WORD == 0 || WORD == 0x400000);

    /* The OTHER_FLAG is the counter. */
    FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(OTHER_FLAG) | RJ(TMP_ZERO) | IMM_SI12(max)));

    /* The TMP_REG2 is the next value. */
    if (src != TMP_REG2)
        FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(TMP_REG2) | RJ(src) | IMM_SI12(0)));

    FAIL_IF(push_inst(compiler, BEQ | RJ(TMP_REG2) | RD(TMP_ZERO) | ((sljit_ins)(is_clz ? 0xc : 0xd) << 10)));

    FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(OTHER_FLAG) | RJ(TMP_ZERO) | IMM_SI12(0)));
    if (!is_clz) {
        FAIL_IF(push_inst(compiler, ANDI | RD(TMP_REG1) | RJ(TMP_REG2) | IMM_UI12(1)));
        FAIL_IF(push_inst(compiler, BNE | RJ(TMP_REG1) | RD(TMP_ZERO) | ((sljit_ins)(0xa << 10))));
    } else
        FAIL_IF(push_inst(compiler, BLT | RJ(TMP_REG2) | RD(TMP_ZERO) | ((sljit_ins)(0xa << 10))));
    /* The TMP_REG1 is the next shift. */
    FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(TMP_REG1) | RJ(TMP_ZERO) | IMM_SI12(max)));

    FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(EQUAL_FLAG) | RJ(TMP_REG2) | IMM_SI12(0)));
    FAIL_IF(push_inst(compiler, (SRLI_D | RD(TMP_REG1) | RJ(TMP_REG1) | IMM_UI6(1) | (WORD >> 7)) - (WORD >> 6)));

    FAIL_IF(push_inst(compiler, WORW32((is_clz ? SRL_D : SLL_D), WORD >> 7) | RD(TMP_REG2) | RJ(EQUAL_FLAG) | RK(TMP_REG1)));
    FAIL_IF(push_inst(compiler, BNE | RJ(TMP_REG2) | RD(TMP_ZERO) | ((sljit_ins)0xfffd << 10)));
    FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(TMP_REG2) | RJ(TMP_REG1) | IMM_SI12(-1)));
    FAIL_IF(push_inst(compiler, WORW32((is_clz ? SRL_D : SLL_D), WORD >> 7) | RD(TMP_REG2) | RJ(EQUAL_FLAG) | RK(TMP_REG2)));
    FAIL_IF(push_inst(compiler, OR | RD(OTHER_FLAG) | RJ(OTHER_FLAG) | RK(TMP_REG1)));
    FAIL_IF(push_inst(compiler, BEQ | RJ(TMP_REG2) | RD(TMP_ZERO) | ((sljit_ins)0xffeb << 10)));

    return push_inst(compiler, WORW32(ADDI_D, WORD) | RD(dst) | RJ(OTHER_FLAG) | IMM_SI12(0));
}

static sljit_s32 emit_rev(struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw src)
{
    SLJIT_UNUSED_ARG(op);

    if (!(op & SLJIT_32)) {
        FAIL_IF(push_inst(compiler, LU12I_W | RD(OTHER_FLAG) | LU12I_IMM(0x10000 >> 12)));
        FAIL_IF(push_inst(compiler, SRLI_D | RD(TMP_REG1) | RJ(src) | IMM_UI6(32)));
        FAIL_IF(push_inst(compiler, ADDI_D | RD(OTHER_FLAG) | RJ(OTHER_FLAG) | IMM_SI12(0xfff)));
        FAIL_IF(push_inst(compiler, SLLI_D | RD(dst) | RJ(src) | IMM_UI6(32)));
        FAIL_IF(push_inst(compiler, SLLI_D | RD(EQUAL_FLAG) | RJ(OTHER_FLAG) | IMM_UI6(32)));
        FAIL_IF(push_inst(compiler, OR | RD(dst) | RJ(dst) | RK(TMP_REG1)));
        FAIL_IF(push_inst(compiler, OR | RD(OTHER_FLAG) | RJ(OTHER_FLAG) | RK(EQUAL_FLAG)));

        FAIL_IF(push_inst(compiler, SRLI_D | RD(TMP_REG1) | RJ(dst) | IMM_UI6(16)));
        FAIL_IF(push_inst(compiler, AND | RD(dst) | RJ(dst) | RK(OTHER_FLAG)));
        FAIL_IF(push_inst(compiler, AND | RD(TMP_REG1) | RJ(TMP_REG1) | RK(OTHER_FLAG)));
        FAIL_IF(push_inst(compiler, SLLI_D | RD(EQUAL_FLAG) | RJ(OTHER_FLAG) | IMM_UI6(8)));
        FAIL_IF(push_inst(compiler, SLLI_D | RD(dst) | RJ(dst) | IMM_UI6(16)));
        FAIL_IF(push_inst(compiler, XOR | RD(OTHER_FLAG) | RJ(OTHER_FLAG) | RK(EQUAL_FLAG)));
        FAIL_IF(push_inst(compiler, OR | RD(dst) | RJ(dst) | RK(TMP_REG1)));

        FAIL_IF(push_inst(compiler, SRLI_D | RD(TMP_REG1) | RJ(dst) | IMM_UI6(8)));
        FAIL_IF(push_inst(compiler, AND | RD(dst) | RJ(dst) | RK(OTHER_FLAG)));
        FAIL_IF(push_inst(compiler, AND | RD(TMP_REG1) | RJ(TMP_REG1) | RK(OTHER_FLAG)));
        FAIL_IF(push_inst(compiler, SLLI_D | RD(dst) | RJ(dst) | IMM_UI6(8)));
        return push_inst(compiler, OR | RD(dst) | RJ(dst) | RK(TMP_REG1));
    }

    FAIL_IF(push_inst(compiler, (SRLI_D | RD(TMP_REG1) | RJ(src) | IMM_UI6(16) | WORD_32) - (WORD_32 << 1)));
    FAIL_IF(push_inst(compiler, LU12I_W | RD(OTHER_FLAG) | LU12I_IMM(0xff0000 >> 12)));
    FAIL_IF(push_inst(compiler, (SLLI_D | RD(dst) | RJ(src) | IMM_UI6(16) | WORD_32) - (WORD_32 << 1)));
    FAIL_IF(push_inst(compiler, ORI | RD(OTHER_FLAG) | RJ(OTHER_FLAG) | IMM_UI12(0xff)));
    FAIL_IF(push_inst(compiler, OR | RD(dst) | RJ(dst) | RK(TMP_REG1)));

    FAIL_IF(push_inst(compiler, (SRLI_D | RD(TMP_REG1) | RJ(dst) | IMM_UI6(8) | WORD_32) - (WORD_32 << 1)));
    FAIL_IF(push_inst(compiler, AND | RD(dst) | RJ(dst) | RK(OTHER_FLAG)));
    FAIL_IF(push_inst(compiler, AND | RD(TMP_REG1) | RJ(TMP_REG1) | RK(OTHER_FLAG)));
    FAIL_IF(push_inst(compiler, (SLLI_D | RD(dst) | RJ(dst) | IMM_UI6(8) | WORD_32) - (WORD_32 << 1)));
    return push_inst(compiler, OR | RD(dst) | RJ(dst) | RK(TMP_REG1));
}

#define EMIT_LOGICAL(op_imm, op_reg)                                                           \
    if (flags & SRC2_IMM) {                                                                    \
        if (op & SLJIT_SET_Z)                                                                  \
            FAIL_IF(push_inst(compiler, op_imm | RD(EQUAL_FLAG) | RJ(src1) | IMM_UI12(src2))); \
        if (!(flags & UNUSED_DEST))                                                            \
            FAIL_IF(push_inst(compiler, op_imm | RD(dst) | RJ(src1) | IMM_UI12(src2)));        \
    } else {                                                                                   \
        if (op & SLJIT_SET_Z)                                                                  \
            FAIL_IF(push_inst(compiler, op_reg | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));       \
        if (!(flags & UNUSED_DEST))                                                            \
            FAIL_IF(push_inst(compiler, op_reg | RD(dst) | RJ(src1) | RK(src2)));              \
    }

#define EMIT_SHIFT(imm, reg) \
    op_imm = (imm);          \
    op_reg = (reg);

static SLJIT_INLINE sljit_s32 emit_single_op(
    struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 flags, sljit_s32 dst, sljit_s32 src1, sljit_sw src2)
{
    sljit_s32 is_overflow, is_carry, carry_src_r, is_handled;
    sljit_ins op_imm, op_reg;
    sljit_ins word = (op & SLJIT_32) << 14;

    SLJIT_ASSERT(WORD == 0 || WORD == 0x400000);

    switch (GET_OPCODE(op)) {
    case SLJIT_MOV:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        if (dst != src2)
            return push_inst(compiler, ADDI_D | RD(dst) | RJ(src2) | IMM_SI12(0));
        return SLJIT_SUCCESS;

    case SLJIT_MOV_U8:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        if ((flags & (REG_DEST | REG2_SOURCE)) == (REG_DEST | REG2_SOURCE))
            return push_inst(compiler, ANDI | RD(dst) | RJ(src2) | IMM_UI12(0xff));
        SLJIT_ASSERT(dst == src2);
        return SLJIT_SUCCESS;

    case SLJIT_MOV_S8:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        if ((flags & (REG_DEST | REG2_SOURCE)) == (REG_DEST | REG2_SOURCE)) {
            FAIL_IF(push_inst(compiler, (SLLI_D | RD(dst) | RJ(src2) | IMM_UI6(24) | (WORD >> 7)) - (WORD >> 6)));
            return push_inst(compiler, (SRAI_D | RD(dst) | RJ(dst) | IMM_UI6(24) | (WORD >> 7)) - (WORD >> 6));
        }
        SLJIT_ASSERT(dst == src2);
        return SLJIT_SUCCESS;

    case SLJIT_MOV_U16:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        if ((flags & (REG_DEST | REG2_SOURCE)) == (REG_DEST | REG2_SOURCE)) {
            FAIL_IF(push_inst(compiler, (SLLI_D | RD(dst) | RJ(src2) | IMM_UI6(16) | (WORD >> 7)) - (WORD >> 6)));
            return push_inst(compiler, (SRLI_D | RD(dst) | RJ(dst) | IMM_UI6(16) | (WORD >> 7)) - (WORD >> 6));
        }
        SLJIT_ASSERT(dst == src2);
        return SLJIT_SUCCESS;

    case SLJIT_MOV_S16:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        if ((flags & (REG_DEST | REG2_SOURCE)) == (REG_DEST | REG2_SOURCE)) {
            FAIL_IF(push_inst(compiler, (SLLI_D | RD(dst) | RJ(src2) | IMM_UI6(16) | (WORD >> 7)) - (WORD >> 6)));
            return push_inst(compiler, (SRAI_D | RD(dst) | RJ(dst) | IMM_UI6(16) | (WORD >> 7) - (WORD >> 6)));
        }
        SLJIT_ASSERT(dst == src2);
        return SLJIT_SUCCESS;

    case SLJIT_MOV_U32:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        if ((flags & (REG_DEST | REG2_SOURCE)) == (REG_DEST | REG2_SOURCE)) {
            FAIL_IF(push_inst(compiler, SLLI_D | RD(dst) | RJ(src2) | IMM_UI6(32)));
            return push_inst(compiler, SRLI_D | RD(dst) | RJ(dst) | IMM_UI6(32));
        }
        SLJIT_ASSERT(dst == src2);
        return SLJIT_SUCCESS;
    case SLJIT_MOV_S32:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        if ((flags & (REG_DEST | REG2_SOURCE)) == (REG_DEST | REG2_SOURCE))
            return push_inst(compiler, ADDI_D | 0x8 | RD(dst) | RJ(src2) | IMM_SI12(0));
        SLJIT_ASSERT(dst == src2);
        return SLJIT_SUCCESS;
    case SLJIT_CTZ:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        return emit_clz_ctz(compiler, op, dst, src2);

    case SLJIT_REV:
        SLJIT_ASSERT(src1 == TMP_REG1 && !(flags & SRC2_IMM));
        return emit_rev(compiler, op, dst, src2);

    case SLJIT_ADD:
        /* Overflow computation (both add and sub): overflow = src1_sign ^ src2_sign ^ result_sign ^
         * carry_flag */
        is_overflow = GET_FLAG_TYPE(op) == SLJIT_OVERFLOW;
        carry_src_r = GET_FLAG_TYPE(op) == SLJIT_CARRY;

        if (flags & SRC2_IMM) {
            if (is_overflow) {
                if (src2 >= 0)
                    FAIL_IF(push_inst(compiler, ADDI_D | RD(EQUAL_FLAG) | RJ(src1) | IMM_SI12(0)));
                else
                    FAIL_IF(push_inst(compiler, XORI | RD(EQUAL_FLAG) | RJ(src1) | IMM_UI12(-1)));
            } else if (op & SLJIT_SET_Z)
                FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(EQUAL_FLAG) | RJ(src1) | IMM_SI12(src2)));

            /* Only the zero flag is needed. */
            if (!(flags & UNUSED_DEST) || (op & VARIABLE_FLAG_MASK))
                FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(dst) | RJ(src1) | IMM_SI12(src2)));
        } else {
            if (is_overflow)
                FAIL_IF(push_inst(compiler, XOR | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));
            else if (op & SLJIT_SET_Z)
                FAIL_IF(push_inst(compiler, WORW32(ADD_D, WORD >> 7) | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));

            if (is_overflow || carry_src_r != 0) {
                if (src1 != dst)
                    carry_src_r = (sljit_s32)src1;
                else if (src2 != dst)
                    carry_src_r = (sljit_s32)src2;
                else {
                    FAIL_IF(push_inst(compiler, ADDI_D | RD(OTHER_FLAG) | RJ(src1) | IMM_SI12(0)));
                    carry_src_r = OTHER_FLAG;
                }
            }

            /* Only the zero flag is needed. */
            if (!(flags & UNUSED_DEST) || (op & VARIABLE_FLAG_MASK))
                FAIL_IF(push_inst(compiler, WORW32(ADD_D, WORD >> 7) | RD(dst) | RJ(src1) | RK(src2)));
        }

        /* Carry is zero if a + b >= a or a + b >= b, otherwise it is 1. */
        if (is_overflow || carry_src_r != 0) {
            if (flags & SRC2_IMM)
                FAIL_IF(push_inst(compiler, SLTUI | RD(OTHER_FLAG) | RJ(dst) | IMM_SI12(src2)));
            else
                FAIL_IF(push_inst(compiler, SLTU | RD(OTHER_FLAG) | RJ(dst) | RK(carry_src_r)));
        }

        if (!is_overflow)
            return SLJIT_SUCCESS;

        FAIL_IF(push_inst(compiler, XOR | RD(TMP_REG1) | RJ(dst) | RK(EQUAL_FLAG)));
        if (op & SLJIT_SET_Z)
            FAIL_IF(push_inst(compiler, ADDI_D | RD(EQUAL_FLAG) | RJ(dst) | IMM_SI12(0)));
        FAIL_IF(push_inst(compiler, (SRLI_D | RD(TMP_REG1) | RJ(TMP_REG1) | IMM_UI6(31) | (WORD >> 7)) - (WORD >> 6)));
        return push_inst(compiler, XOR | RD(OTHER_FLAG) | RJ(TMP_REG1) | RK(OTHER_FLAG));

    case SLJIT_ADDC:
        carry_src_r = GET_FLAG_TYPE(op) == SLJIT_CARRY;

        if (flags & SRC2_IMM) {
            FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(dst) | RK(src1) | IMM_SI12(src2)));
        } else {
            if (carry_src_r != 0) {
                if (src1 != dst)
                    carry_src_r = (sljit_s32)src1;
                else if (src2 != dst)
                    carry_src_r = (sljit_s32)src2;
                else {
                    FAIL_IF(push_inst(compiler, ADDI_D | RD(EQUAL_FLAG) | RJ(src1) | IMM_SI12(0)));
                    carry_src_r = EQUAL_FLAG;
                }
            }

            FAIL_IF(push_inst(compiler, WORW32(ADD_D, WORD >> 7) | RD(dst) | RJ(src1) | RK(src2)));
        }

        /* Carry is zero if a + b >= a or a + b >= b, otherwise it is 1. */
        if (carry_src_r != 0) {
            if (flags & SRC2_IMM)
                FAIL_IF(push_inst(compiler, SLTUI | RD(EQUAL_FLAG) | RJ(dst) | IMM_SI12(src2)));
            else
                FAIL_IF(push_inst(compiler, SLTU | RD(EQUAL_FLAG) | RJ(dst) | RK(carry_src_r)));
        }

        FAIL_IF(push_inst(compiler, WORW32(ADD_D, WORD >> 7) | RD(dst) | RJ(dst) | RK(OTHER_FLAG)));

        if (carry_src_r == 0)
            return SLJIT_SUCCESS;

        /* Set ULESS_FLAG (dst == 0) && (OTHER_FLAG == 1). */
        FAIL_IF(push_inst(compiler, SLTU | RD(OTHER_FLAG) | RJ(dst) | RK(OTHER_FLAG)));
        /* Set carry flag. */
        return push_inst(compiler, OR | RD(OTHER_FLAG) | RJ(OTHER_FLAG) | RK(EQUAL_FLAG));

    case SLJIT_SUB:
        if ((flags & SRC2_IMM) && src2 == SIMM_MIN) {
            FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG2) | RJ(TMP_ZERO) | IMM_SI12(src2)));
            src2 = TMP_REG2;
            flags &= ~SRC2_IMM;
        }

        is_handled = 0;

        if (flags & SRC2_IMM) {
            if (GET_FLAG_TYPE(op) == SLJIT_LESS) {
                FAIL_IF(push_inst(compiler, SLTUI | RD(OTHER_FLAG) | RJ(src1) | IMM_SI12(src2)));
                is_handled = 1;
            } else if (GET_FLAG_TYPE(op) == SLJIT_SIG_LESS) {
                FAIL_IF(push_inst(compiler, SLTI | RD(OTHER_FLAG) | RJ(src1) | IMM_SI12(src2)));
                is_handled = 1;
            }
        }

        if (!is_handled && GET_FLAG_TYPE(op) >= SLJIT_LESS && GET_FLAG_TYPE(op) <= SLJIT_SIG_LESS_EQUAL) {
            is_handled = 1;

            if (flags & SRC2_IMM) {
                FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG2) | RJ(TMP_ZERO) | IMM_SI12(src2)));
                src2 = TMP_REG2;
                flags &= ~SRC2_IMM;
            }

            switch (GET_FLAG_TYPE(op)) {
            case SLJIT_LESS:
                FAIL_IF(push_inst(compiler, SLTU | RD(OTHER_FLAG) | RJ(src1) | RK(src2)));
                break;
            case SLJIT_GREATER:
                FAIL_IF(push_inst(compiler, SLTU | RD(OTHER_FLAG) | RJ(src2) | RK(src1)));
                break;
            case SLJIT_SIG_LESS:
                FAIL_IF(push_inst(compiler, SLT | RD(OTHER_FLAG) | RJ(src1) | RK(src2)));
                break;
            case SLJIT_SIG_GREATER:
                FAIL_IF(push_inst(compiler, SLT | RD(OTHER_FLAG) | RJ(src2) | RK(src1)));
                break;
            }
        }

        if (is_handled) {
            if (flags & SRC2_IMM) {
                if (op & SLJIT_SET_Z)
                    FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(EQUAL_FLAG) | RJ(src1) | IMM_SI12(-src2)));
                if (!(flags & UNUSED_DEST))
                    return push_inst(compiler, WORW32(ADDI_D, WORD) | RD(dst) | RJ(src1) | IMM_SI12(-src2));
            } else {
                if (op & SLJIT_SET_Z)
                    FAIL_IF(push_inst(compiler, WORW32(SUB_D, WORD >> 7) | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));
                if (!(flags & UNUSED_DEST))
                    return push_inst(compiler, WORW32(SUB_D, WORD >> 7) | RD(dst) | RJ(src1) | RK(src2));
            }
            return SLJIT_SUCCESS;
        }

        is_overflow = GET_FLAG_TYPE(op) == SLJIT_OVERFLOW;
        is_carry = GET_FLAG_TYPE(op) == SLJIT_CARRY;

        if (flags & SRC2_IMM) {
            if (is_overflow) {
                if (src2 >= 0)
                    FAIL_IF(push_inst(compiler, ADDI_D | RD(EQUAL_FLAG) | RJ(src1) | IMM_SI12(0)));
                else
                    FAIL_IF(push_inst(compiler, XORI | RD(EQUAL_FLAG) | RJ(src1) | IMM_UI12(-1)));
            } else if (op & SLJIT_SET_Z)
                FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(EQUAL_FLAG) | RJ(src1) | IMM_SI12(-src2)));

            if (is_overflow || is_carry)
                FAIL_IF(push_inst(compiler, SLTUI | RD(OTHER_FLAG) | RJ(src1) | IMM_SI12(src2)));

            /* Only the zero flag is needed. */
            if (!(flags & UNUSED_DEST) || (op & VARIABLE_FLAG_MASK))
                FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(dst) | RJ(src1) | IMM_SI12(-src2)));
        } else {
            if (is_overflow)
                FAIL_IF(push_inst(compiler, XOR | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));
            else if (op & SLJIT_SET_Z)
                FAIL_IF(push_inst(compiler, WORW32(SUB_D, WORD >> 7) | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));

            if (is_overflow || is_carry)
                FAIL_IF(push_inst(compiler, SLTU | RD(OTHER_FLAG) | RJ(src1) | RK(src2)));

            /* Only the zero flag is needed. */
            if (!(flags & UNUSED_DEST) || (op & VARIABLE_FLAG_MASK))
                FAIL_IF(push_inst(compiler, WORW32(SUB_D, WORD >> 7) | RD(dst) | RJ(src1) | RK(src2)));
        }

        if (!is_overflow)
            return SLJIT_SUCCESS;

        FAIL_IF(push_inst(compiler, XOR | RD(TMP_REG1) | RJ(dst) | RK(EQUAL_FLAG)));
        if (op & SLJIT_SET_Z)
            FAIL_IF(push_inst(compiler, ADDI_D | RD(EQUAL_FLAG) | RJ(dst) | IMM_SI12(0)));
        FAIL_IF(push_inst(compiler, (SRLI_D | RD(TMP_REG1) | RJ(TMP_REG1) | IMM_UI6(31) | (WORD >> 7)) - (WORD >> 6)));
        return push_inst(compiler, XOR | RD(OTHER_FLAG) | RJ(TMP_REG1) | RK(OTHER_FLAG));

    case SLJIT_SUBC:
        if ((flags & SRC2_IMM) && src2 == SIMM_MIN) {
            FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG2) | RJ(TMP_ZERO) | IMM_SI12(src2)));
            src2 = TMP_REG2;
            flags &= ~SRC2_IMM;
        }

        is_carry = GET_FLAG_TYPE(op) == SLJIT_CARRY;

        if (flags & SRC2_IMM) {
            if (is_carry)
                FAIL_IF(push_inst(compiler, SLTUI | RD(EQUAL_FLAG) | RJ(src1) | IMM_SI12(src2)));

            FAIL_IF(push_inst(compiler, WORW32(ADDI_D, WORD) | RD(dst) | RJ(src1) | IMM_SI12(-src2)));
        } else {
            if (is_carry)
                FAIL_IF(push_inst(compiler, SLTU | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));

            FAIL_IF(push_inst(compiler, WORW32(SUB_D, WORD >> 7) | RD(dst) | RJ(src1) | RK(src2)));
        }

        if (is_carry)
            FAIL_IF(push_inst(compiler, SLTU | RD(TMP_REG1) | RJ(dst) | RK(OTHER_FLAG)));

        FAIL_IF(push_inst(compiler, WORW32(SUB_D, WORD >> 7) | RD(dst) | RJ(dst) | RK(OTHER_FLAG)));

        if (!is_carry)
            return SLJIT_SUCCESS;

        return push_inst(compiler, OR | RD(OTHER_FLAG) | RJ(EQUAL_FLAG) | RK(TMP_REG1));

    case SLJIT_MUL:
        SLJIT_ASSERT(!(flags & SRC2_IMM));

        if (GET_FLAG_TYPE(op) != SLJIT_OVERFLOW)
            return push_inst(compiler, WORW32_2(MUL_D, WORD >> 7) | RD(dst) | RJ(src1) | RK(src2));

        if (word) {
            FAIL_IF(push_inst(compiler, MUL_D | RD(OTHER_FLAG) | RJ(src1) | RK(src2)));
            FAIL_IF(push_inst(compiler, WORW32_2(MUL_D, 1 << 15) | RD(dst) | RJ(src1) | RK(src2)));
            return push_inst(compiler, SUB_D | RD(OTHER_FLAG) | RJ(dst) | RK(OTHER_FLAG));
        }

        FAIL_IF(push_inst(compiler, MULH_D | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));
        FAIL_IF(push_inst(compiler, MUL_D | RD(dst) | RJ(src1) | RK(src2)));
        FAIL_IF(push_inst(compiler, (SRAI_D | RD(OTHER_FLAG) | RJ(dst) | IMM_UI6(63) | (WORD >> 7)) - (WORD >> 6)));
        return push_inst(compiler, SUB_D | RD(OTHER_FLAG) | RJ(EQUAL_FLAG) | RK(OTHER_FLAG));

    case SLJIT_AND:
        EMIT_LOGICAL(ANDI, AND);
        return SLJIT_SUCCESS;

    case SLJIT_OR:
        EMIT_LOGICAL(ORI, OR);
        return SLJIT_SUCCESS;

    case SLJIT_XOR:
        EMIT_LOGICAL(XORI, XOR);
        return SLJIT_SUCCESS;

    case SLJIT_SHL:
    case SLJIT_MSHL:
        EMIT_SHIFT(SLLI_D, SLL_D);
        break;

    case SLJIT_LSHR:
    case SLJIT_MLSHR:
        EMIT_SHIFT(SRLI_D, SRL_D);
        break;

    case SLJIT_ASHR:
    case SLJIT_MASHR:
        EMIT_SHIFT(SRAI_D, SRA_D);
        break;

    case SLJIT_ROTL:
    case SLJIT_ROTR:
        if (flags & SRC2_IMM) {
            SLJIT_ASSERT(src2 != 0);

            op_imm = (GET_OPCODE(op) == SLJIT_ROTL) ? SLLI_D : SRLI_D;
            FAIL_IF(push_inst(compiler, (op_imm | RD(OTHER_FLAG) | RJ(src1) | IMM_UI6(src2) | (WORD >> 7)) - (WORD >> 6)));

            src2 = ((op & SLJIT_32) ? 32 : 64) - src2;
            op_imm = (GET_OPCODE(op) == SLJIT_ROTL) ? SRLI_D : SLLI_D;
            FAIL_IF(push_inst(compiler, (op_imm | RD(dst) | RJ(src1) | IMM_UI6(src2) | (WORD >> 7)) - (WORD >> 6)));
            return push_inst(compiler, OR | RD(dst) | RJ(dst) | RK(OTHER_FLAG));
        }

        if (src2 == TMP_ZERO) {
            if (dst != src1)
                return push_inst(compiler, WORW32(ADDI_D, WORD) | RD(dst) | RJ(src1) | IMM_SI12(0));
            return SLJIT_SUCCESS;
        }

        FAIL_IF(push_inst(compiler, WORW32(SUB_D, WORD >> 7) | RD(EQUAL_FLAG) | RJ(TMP_ZERO) | RK(src2)));
        op_reg = (GET_OPCODE(op) == SLJIT_ROTL) ? SLL_D : SRL_D;
        FAIL_IF(push_inst(compiler, WORW32(op_reg, WORD >> 7) | RD(OTHER_FLAG) | RJ(src1) | RK(src2)));
        op_reg = (GET_OPCODE(op) == SLJIT_ROTL) ? SRL_D : SLL_D;
        FAIL_IF(push_inst(compiler, WORW32(op_reg, WORD >> 7) | RD(dst) | RJ(src1) | RK(EQUAL_FLAG)));
        return push_inst(compiler, OR | RD(dst) | RJ(dst) | RK(OTHER_FLAG));

    default:
        SLJIT_UNREACHABLE();
        return SLJIT_SUCCESS;
    }

    if (flags & SRC2_IMM) {
        if (op & SLJIT_SET_Z)
            FAIL_IF(push_inst(compiler, (op_imm | RD(EQUAL_FLAG) | RJ(src1) | IMM_UI6(src2) | (WORD >> 7)) - (WORD >> 6)));

        if (flags & UNUSED_DEST)
            return SLJIT_SUCCESS;
        return push_inst(compiler, (op_imm | RD(dst) | RJ(src1) | IMM_UI6(src2) | (WORD >> 7)) - (WORD >> 6));
    }

    if (op & SLJIT_SET_Z)
        FAIL_IF(push_inst(compiler, WORW32(op_reg, WORD >> 7) | RD(EQUAL_FLAG) | RJ(src1) | RK(src2)));

    if (flags & UNUSED_DEST)
        return SLJIT_SUCCESS;
    return push_inst(compiler, WORW32(op_reg, WORD >> 7) | RD(dst) | RJ(src1) | RK(src2));
}

#undef IMM_EXTEND

static sljit_s32 emit_op(struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 flags, sljit_s32 dst, sljit_sw dstw,
    sljit_s32 src1, sljit_sw src1w, sljit_s32 src2, sljit_sw src2w)
{
    /* arg1 goes to TMP_REG1 or src reg
       arg2 goes to TMP_REG2, imm or src reg
       TMP_REG3 can be used for caching
       result goes to TMP_REG2, so put result can use TMP_REG1 and TMP_REG3. */
    sljit_s32 dst_r = TMP_REG2;
    sljit_s32 src1_r;
    sljit_sw src2_r = 0;
    sljit_s32 sugg_src2_r = TMP_REG2;

    if (!(flags & ALT_KEEP_CACHE)) {
        compiler->cache_arg = 0;
        compiler->cache_argw = 0;
    }

    if (dst == TMP_REG2) {
        SLJIT_ASSERT(HAS_FLAGS(op));
        flags |= UNUSED_DEST;
    } else if (FAST_IS_REG(dst)) {
        dst_r = dst;
        flags |= REG_DEST;
        if (flags & MOVE_OP)
            sugg_src2_r = dst_r;
    } else if ((dst & SLJIT_MEM) && !getput_arg_fast(compiler, flags | ARG_TEST, TMP_REG1, dst, dstw))
        flags |= SLOW_DEST;

    if (flags & IMM_OP) {
        if ((src2 & SLJIT_IMM) && src2w != 0 && src2w <= SIMM_MAX && src2w >= SIMM_MIN) {
            flags |= SRC2_IMM;
            src2_r = src2w;
        } else if ((flags & CUMULATIVE_OP) && (src1 & SLJIT_IMM) && src1w != 0 && src1w <= SIMM_MAX && src1w >= SIMM_MIN) {
            flags |= SRC2_IMM;
            src2_r = src1w;

            /* And swap arguments. */
            src1 = src2;
            src1w = src2w;
            src2 = SLJIT_IMM;
            /* src2w = src2_r unneeded. */
        }
    }

    /* Source 1. */
    if (FAST_IS_REG(src1)) {
        src1_r = src1;
        flags |= REG1_SOURCE;
    } else if (src1 & SLJIT_IMM) {
        if (src1w) {
            FAIL_IF(load_immediate(compiler, TMP_REG1, src1w, TMP_REG3));
            src1_r = TMP_REG1;
        } else
            src1_r = TMP_ZERO;
    } else {
        if (getput_arg_fast(compiler, flags | LOAD_DATA, TMP_REG1, src1, src1w))
            FAIL_IF(compiler->error);
        else
            flags |= SLOW_SRC1;
        src1_r = TMP_REG1;
    }

    /* Source 2. */
    if (FAST_IS_REG(src2)) {
        src2_r = src2;
        flags |= REG2_SOURCE;
        if ((flags & (REG_DEST | MOVE_OP)) == MOVE_OP)
            dst_r = (sljit_s32)src2_r;
    } else if (src2 & SLJIT_IMM) {
        if (!(flags & SRC2_IMM)) {
            if (src2w) {
                FAIL_IF(load_immediate(compiler, sugg_src2_r, src2w, TMP_REG3));
                src2_r = sugg_src2_r;
            } else {
                src2_r = TMP_ZERO;
                if (flags & MOVE_OP) {
                    if (dst & SLJIT_MEM)
                        dst_r = 0;
                    else
                        op = SLJIT_MOV;
                }
            }
        }
    } else {
        if (getput_arg_fast(compiler, flags | LOAD_DATA, sugg_src2_r, src2, src2w))
            FAIL_IF(compiler->error);
        else
            flags |= SLOW_SRC2;
        src2_r = sugg_src2_r;
    }

    if ((flags & (SLOW_SRC1 | SLOW_SRC2)) == (SLOW_SRC1 | SLOW_SRC2)) {
        SLJIT_ASSERT(src2_r == TMP_REG2);
        if (!can_cache(src1, src1w, src2, src2w) && can_cache(src1, src1w, dst, dstw)) {
            FAIL_IF(getput_arg(compiler, flags | LOAD_DATA, TMP_REG2, src2, src2w, src1, src1w));
            FAIL_IF(getput_arg(compiler, flags | LOAD_DATA, TMP_REG1, src1, src1w, dst, dstw));
        } else {
            FAIL_IF(getput_arg(compiler, flags | LOAD_DATA, TMP_REG1, src1, src1w, src2, src2w));
            FAIL_IF(getput_arg(compiler, flags | LOAD_DATA, TMP_REG2, src2, src2w, dst, dstw));
        }
    } else if (flags & SLOW_SRC1)
        FAIL_IF(getput_arg(compiler, flags | LOAD_DATA, TMP_REG1, src1, src1w, dst, dstw));
    else if (flags & SLOW_SRC2)
        FAIL_IF(getput_arg(compiler, flags | LOAD_DATA, sugg_src2_r, src2, src2w, dst, dstw));

    FAIL_IF(emit_single_op(compiler, op, flags, dst_r, src1_r, src2_r));

    if (dst & SLJIT_MEM) {
        if (!(flags & SLOW_DEST)) {
            getput_arg_fast(compiler, flags, dst_r, dst, dstw);
            return compiler->error;
        }
        return getput_arg(compiler, flags, dst_r, dst, dstw, 0, 0);
    }

    return SLJIT_SUCCESS;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_op0(struct sljit_compiler* compiler, sljit_s32 op)
{
    sljit_ins word = (op & SLJIT_32) << 14;
    SLJIT_ASSERT(WORD == 0 || WORD == 0x400000);

    CHECK_ERROR();
    CHECK(check_sljit_emit_op0(compiler, op));

    switch (GET_OPCODE(op)) {
    case SLJIT_BREAKPOINT:
        return push_inst(compiler, BREAK | IMM_CODE15(0));
    case SLJIT_NOP:
        return push_inst(compiler, ADDI_D | RD(TMP_ZERO) | RJ(TMP_ZERO) | IMM_SI12(0));
    case SLJIT_LMUL_UW:
        FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG1) | RJ(SLJIT_R1) | IMM_SI12(0)));
        FAIL_IF(push_inst(compiler, MULH_DU | RD(SLJIT_R1) | RJ(SLJIT_R0) | RK(SLJIT_R1)));
        return push_inst(compiler, MUL_D | RD(SLJIT_R0) | RJ(SLJIT_R0) | RK(TMP_REG1));
    case SLJIT_LMUL_SW:
        FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG1) | RJ(SLJIT_R1) | IMM_SI12(0)));
        FAIL_IF(push_inst(compiler, MULH_D | RD(SLJIT_R1) | RJ(SLJIT_R0) | RK(SLJIT_R1)));
        return push_inst(compiler, MUL_D | RD(SLJIT_R0) | RJ(SLJIT_R0) | RK(TMP_REG1));
    case SLJIT_DIVMOD_UW:
        FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG1) | RJ(SLJIT_R0) | IMM_SI12(0)));
        FAIL_IF(push_inst(compiler, WORW32_2(DIV_DU, WORD >> 6) | RD(SLJIT_R0) | RJ(SLJIT_R0) | RK(SLJIT_R1)));
        return push_inst(compiler, WORW32(MOD_DU, WORD >> 5) | RD(SLJIT_R1) | RJ(TMP_REG1) | RK(SLJIT_R1));
    case SLJIT_DIVMOD_SW:
        FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG1) | RJ(SLJIT_R0) | IMM_SI12(0)));
        FAIL_IF(push_inst(compiler, WORW32(DIV_D, WORD >> 5) | RD(SLJIT_R0) | RJ(SLJIT_R0) | RK(SLJIT_R1)));
        return push_inst(compiler, WORW32(MOD_D, WORD >> 5) | RD(SLJIT_R1) | RJ(TMP_REG1) | RK(SLJIT_R1));
    case SLJIT_DIV_UW:
        return push_inst(compiler, WORW32_2(DIV_DU, WORD >> 6) | RD(SLJIT_R0) | RJ(SLJIT_R0) | RK(SLJIT_R1));
    case SLJIT_DIV_SW:
        return push_inst(compiler, WORW32(DIV_D, WORD >> 5) | RD(SLJIT_R0) | RJ(SLJIT_R0) | RK(SLJIT_R1));
    case SLJIT_ENDBR:
    case SLJIT_SKIP_FRAMES_BEFORE_RETURN:
        return SLJIT_SUCCESS;
    }

    return SLJIT_SUCCESS;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_op1(
    struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw dstw, sljit_s32 src, sljit_sw srcw)
{
    sljit_s32 flags = 0;

    CHECK_ERROR();
    CHECK(check_sljit_emit_op1(compiler, op, dst, dstw, src, srcw));
    ADJUST_LOCAL_OFFSET(dst, dstw);
    ADJUST_LOCAL_OFFSET(src, srcw);

    if (op & SLJIT_32)
        flags = INT_DATA | SIGNED_DATA;

    switch (GET_OPCODE(op)) {
    case SLJIT_MOV:
    case SLJIT_MOV_P:
        return emit_op(compiler, SLJIT_MOV, WORD_DATA | MOVE_OP, dst, dstw, TMP_REG1, 0, src, srcw);

    case SLJIT_MOV_U32:
        return emit_op(
            compiler, SLJIT_MOV_U32, INT_DATA | MOVE_OP, dst, dstw, TMP_REG1, 0, src, (src & SLJIT_IMM) ? (sljit_u32)srcw : srcw);

    case SLJIT_MOV_S32:
    /* Logical operators have no W variant, so sign extended input is necessary for them. */
    case SLJIT_MOV32:
        return emit_op(compiler, SLJIT_MOV_S32, INT_DATA | SIGNED_DATA | MOVE_OP, dst, dstw, TMP_REG1, 0, src,
            (src & SLJIT_IMM) ? (sljit_s32)srcw : srcw);

    case SLJIT_MOV_U8:
        return emit_op(compiler, op, BYTE_DATA | MOVE_OP, dst, dstw, TMP_REG1, 0, src, (src & SLJIT_IMM) ? (sljit_u8)srcw : srcw);

    case SLJIT_MOV_S8:
        return emit_op(compiler, op, BYTE_DATA | SIGNED_DATA | MOVE_OP, dst, dstw, TMP_REG1, 0, src,
            (src & SLJIT_IMM) ? (sljit_s8)srcw : srcw);

    case SLJIT_MOV_U16:
        return emit_op(
            compiler, op, HALF_DATA | MOVE_OP, dst, dstw, TMP_REG1, 0, src, (src & SLJIT_IMM) ? (sljit_u16)srcw : srcw);

    case SLJIT_MOV_S16:
        return emit_op(compiler, op, HALF_DATA | SIGNED_DATA | MOVE_OP, dst, dstw, TMP_REG1, 0, src,
            (src & SLJIT_IMM) ? (sljit_s16)srcw : srcw);

    case SLJIT_CLZ:
    case SLJIT_CTZ:
    case SLJIT_REV:
        return emit_op(compiler, op, flags, dst, dstw, TMP_REG1, 0, src, srcw);
    }

    SLJIT_UNREACHABLE();
    return SLJIT_SUCCESS;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_op2(struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw dstw,
    sljit_s32 src1, sljit_sw src1w, sljit_s32 src2, sljit_sw src2w)
{
    sljit_s32 flags = 0;

    CHECK_ERROR();
    CHECK(check_sljit_emit_op2(compiler, op, 0, dst, dstw, src1, src1w, src2, src2w));
    ADJUST_LOCAL_OFFSET(dst, dstw);
    ADJUST_LOCAL_OFFSET(src1, src1w);
    ADJUST_LOCAL_OFFSET(src2, src2w);

    if (op & SLJIT_32) {
        flags |= INT_DATA | SIGNED_DATA;
        if (src1 & SLJIT_IMM)
            src1w = (sljit_s32)src1w;
        if (src2 & SLJIT_IMM)
            src2w = (sljit_s32)src2w;
    }

    switch (GET_OPCODE(op)) {
    case SLJIT_ADD:
    case SLJIT_ADDC:
        compiler->status_flags_state = SLJIT_CURRENT_FLAGS_ADD;
        return emit_op(compiler, op, flags | CUMULATIVE_OP | IMM_OP, dst, dstw, src1, src1w, src2, src2w);

    case SLJIT_SUB:
    case SLJIT_SUBC:
        compiler->status_flags_state = SLJIT_CURRENT_FLAGS_SUB;
        return emit_op(compiler, op, flags | IMM_OP, dst, dstw, src1, src1w, src2, src2w);

    case SLJIT_MUL:
        compiler->status_flags_state = 0;
        return emit_op(compiler, op, flags | CUMULATIVE_OP, dst, dstw, src1, src1w, src2, src2w);

    case SLJIT_AND:
    case SLJIT_OR:
    case SLJIT_XOR:
        return emit_op(compiler, op, flags | CUMULATIVE_OP | IMM_OP, dst, dstw, src1, src1w, src2, src2w);

    case SLJIT_SHL:
    case SLJIT_MSHL:
    case SLJIT_LSHR:
    case SLJIT_MLSHR:
    case SLJIT_ASHR:
    case SLJIT_MASHR:
    case SLJIT_ROTL:
    case SLJIT_ROTR:
        if (src2 & SLJIT_IMM) {
            if (op & SLJIT_32)
                src2w &= 0x1f;
            else
                src2w &= 0x3f;
        }

        return emit_op(compiler, op, flags | IMM_OP, dst, dstw, src1, src1w, src2, src2w);
    }

    SLJIT_UNREACHABLE();
    return SLJIT_SUCCESS;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_op2u(
    struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 src1, sljit_sw src1w, sljit_s32 src2, sljit_sw src2w)
{
    CHECK_ERROR();
    CHECK(check_sljit_emit_op2(compiler, op, 1, 0, 0, src1, src1w, src2, src2w));

    SLJIT_SKIP_CHECKS(compiler);
    return sljit_emit_op2(compiler, op, TMP_REG2, 0, src1, src1w, src2, src2w);
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_shift_into(struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst_reg,
    sljit_s32 src1_reg, sljit_s32 src2_reg, sljit_s32 src3, sljit_sw src3w)
{
    sljit_s32 is_left;
    sljit_ins ins1, ins2, ins3;

    sljit_ins word = (op & SLJIT_32) << 14;
    sljit_s32 inp_flags = ((op & SLJIT_32) ? INT_DATA : WORD_DATA) | LOAD_DATA;
    sljit_sw bit_length = (op & SLJIT_32) ? 32 : 64;

    SLJIT_ASSERT(WORD == 0 || WORD == 0x400000);

    CHECK_ERROR();
    CHECK(check_sljit_emit_shift_into(compiler, op, dst_reg, src1_reg, src2_reg, src3, src3w));

    is_left = (GET_OPCODE(op) == SLJIT_SHL || GET_OPCODE(op) == SLJIT_MSHL);

    if (src1_reg == src2_reg) {
        SLJIT_SKIP_CHECKS(compiler);
        return sljit_emit_op2(
            compiler, (is_left ? SLJIT_ROTL : SLJIT_ROTR) | (op & SLJIT_32), dst_reg, 0, src1_reg, 0, src3, src3w);
    }

    ADJUST_LOCAL_OFFSET(src3, src3w);

    if (src3 & SLJIT_IMM) {
        src3w &= bit_length - 1;

        if (src3w == 0)
            return SLJIT_SUCCESS;

        if (is_left) {
            ins1 = SLLI_D | IMM_UI6(src3w);
            src3w = bit_length - src3w;
            ins2 = SRLI_D | IMM_UI6(src3w);
        } else {
            ins1 = SRLI_D | IMM_UI6(src3w);
            src3w = bit_length - src3w;
            ins2 = SLLI_D | IMM_UI6(src3w);
        }

        FAIL_IF(push_inst(compiler, (ins1 | RD(dst_reg) | RJ(src1_reg) | (WORD >> 7)) - (WORD >> 6)));
        FAIL_IF(push_inst(compiler, (ins2 | RD(TMP_REG1) | RJ(src2_reg) | (WORD >> 7)) - (WORD >> 6)));
        return push_inst(compiler, OR | RD(dst_reg) | RJ(dst_reg) | RK(TMP_REG1));
    }

    if (src3 & SLJIT_MEM) {
        FAIL_IF(emit_op_mem(compiler, inp_flags, TMP_REG2, src3, src3w));
        src3 = TMP_REG2;
    } else if (dst_reg == src3) {
        push_inst(compiler, WORW32(ADDI_D, WORD) | RD(TMP_REG2) | RJ(src3) | IMM_SI12(0));
        src3 = TMP_REG2;
    }

    if (is_left) {
        ins1 = SLL_D;
        ins2 = SRLI_D;
        ins3 = SRL_D;
    } else {
        ins1 = SRL_D;
        ins2 = SLLI_D;
        ins3 = SLL_D;
    }

    FAIL_IF(push_inst(compiler, WORW32(ins1, WORD >> 7) | RD(dst_reg) | RJ(src1_reg) | RK(src3)));

    if (!(op & SLJIT_SHIFT_INTO_NON_ZERO)) {
        FAIL_IF(push_inst(compiler, (ins2 | RD(TMP_REG1) | RJ(src2_reg) | IMM_UI6(1) | (WORD >> 7)) - (WORD >> 6)));
        FAIL_IF(push_inst(compiler, XORI | RD(TMP_REG2) | RJ(src3) | IMM_UI12((sljit_ins)bit_length - 1)));
        src2_reg = TMP_REG1;
    } else
        FAIL_IF(push_inst(compiler, WORW32(SUB_D, WORD >> 7) | RD(TMP_REG2) | RJ(TMP_ZERO) | RK(src3)));

    FAIL_IF(push_inst(compiler, WORW32(ins3, WORD >> 7) | RD(TMP_REG1) | RJ(src2_reg) | RK(TMP_REG2)));
    return push_inst(compiler, OR | RD(dst_reg) | RJ(dst_reg) | RK(TMP_REG1));
}

#undef WORD

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_op_src(struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 src, sljit_sw srcw)
{
    CHECK_ERROR();
    CHECK(check_sljit_emit_op_src(compiler, op, src, srcw));
    ADJUST_LOCAL_OFFSET(src, srcw);

    switch (op) {
    case SLJIT_FAST_RETURN:
        if (FAST_IS_REG(src))
            FAIL_IF(push_inst(compiler, ADDI_D | RD(RETURN_ADDR_REG) | RJ(src) | IMM_SI12(0)));
        else
            FAIL_IF(emit_op_mem(compiler, WORD_DATA | LOAD_DATA, RETURN_ADDR_REG, src, srcw));

        return push_inst(compiler, JIRL | RD(TMP_ZERO) | RJ(RETURN_ADDR_REG) | IMM_OFFS16(0));
    case SLJIT_SKIP_FRAMES_BEFORE_FAST_RETURN:
        return SLJIT_SUCCESS;
    case SLJIT_PREFETCH_L1:
    case SLJIT_PREFETCH_L2:
    case SLJIT_PREFETCH_L3:
    case SLJIT_PREFETCH_ONCE:
        return SLJIT_SUCCESS;
    }

    return SLJIT_SUCCESS;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_op_dst(struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw dstw)
{
    sljit_s32 dst_r;

    CHECK_ERROR();
    CHECK(check_sljit_emit_op_dst(compiler, op, dst, dstw));
    ADJUST_LOCAL_OFFSET(dst, dstw);

    switch (op) {
    case SLJIT_FAST_ENTER:
        if (FAST_IS_REG(dst))
            return push_inst(compiler, ADDI_D | RD(dst) | RJ(RETURN_ADDR_REG) | IMM_SI12(0));

        SLJIT_ASSERT(RETURN_ADDR_REG == TMP_REG2);
        break;
    case SLJIT_GET_RETURN_ADDRESS:
        dst_r = FAST_IS_REG(dst) ? dst : TMP_REG2;
        FAIL_IF(emit_op_mem(compiler, WORD_DATA | LOAD_DATA, dst_r, SLJIT_MEM1(SLJIT_SP), compiler->local_size - SSIZE_OF(sw)));
        break;
    }

    if (dst & SLJIT_MEM)
        return emit_op_mem(compiler, WORD_DATA, TMP_REG2, dst, dstw);

    return SLJIT_SUCCESS;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_get_register_index(sljit_s32 reg)
{
    CHECK_REG_INDEX(check_sljit_get_register_index(reg));
    return reg_map[reg];
}
SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_get_float_register_index(sljit_s32 reg)
{
    CHECK_REG_INDEX(check_sljit_get_float_register_index(reg));
    return freg_map[reg];
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_op_custom(struct sljit_compiler* compiler, void* instruction, sljit_u32 size)
{
    CHECK_ERROR();
    CHECK(check_sljit_emit_op_custom(compiler, instruction, size));

    return push_inst(compiler, *(sljit_ins*)instruction);
}

/* --------------------------------------------------------------------- */
/*  Floating point operators                                             */
/* --------------------------------------------------------------------- */

#define FLOAT_DATA(op) (DOUBLE_DATA | ((op & SLJIT_32) >> 7))
#define FMT(op) ((sljit_ins)((op & SLJIT_32) != 0 ? 0 : 3 << 10))
#define FMT2(op) ((sljit_ins)((op & SLJIT_32) != 0 ? 0 : 3 << 12))
#define FMT3(op) ((sljit_ins)((op & SLJIT_32) != 0 ? 0 : 3 << 20))
#define FMT4(op) ((sljit_ins)((op & SLJIT_32) != 0 ? 0 : 3 << 15))

static SLJIT_INLINE sljit_s32 sljit_emit_fop1_conv_sw_from_f64(
    struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw dstw, sljit_s32 src, sljit_sw srcw)
{
    sljit_u32 flags = ((sljit_u32)(GET_OPCODE(op) == SLJIT_CONV_SW_FROM_F64)) << 13;
    sljit_s32 dst_r = FAST_IS_REG(dst) ? dst : TMP_REG2;

    if (src & SLJIT_MEM) {
        FAIL_IF(emit_op_mem2(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG1, src, srcw, dst, dstw));
        src = TMP_FREG1;
    }

    FAIL_IF(push_inst(compiler, FTINTRM_W_S | FMT(op) | flags | FRD(src) | FRJ(src)));
    FAIL_IF(push_inst(compiler, MOVFR2GR_S | FMT(op) | RD(dst_r) | FRJ(src)));

    /* Store the integer value from a VFP register. */
    if (dst & SLJIT_MEM) {
        return emit_op_mem2(compiler, flags ? WORD_DATA : INT_DATA, TMP_REG2, dst, dstw, 0, 0);
    }
    return SLJIT_SUCCESS;
}

static SLJIT_INLINE sljit_s32 sljit_emit_fop1_conv_f64_from_sw(
    struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw dstw, sljit_s32 src, sljit_sw srcw)
{
    sljit_ins inst;
    sljit_u32 flags = ((sljit_u32)(GET_OPCODE(op) == SLJIT_CONV_F64_FROM_SW)) << 11;

    sljit_s32 dst_r = FAST_IS_REG(dst) ? dst : TMP_FREG1;

    if (src & SLJIT_MEM) {
        FAIL_IF(emit_op_mem2(compiler, (flags ? WORD_DATA : INT_DATA) | LOAD_DATA, TMP_REG1, src, srcw, dst, dstw));
        src = TMP_REG1;
    } else if (src & SLJIT_IMM) {
        if (GET_OPCODE(op) == SLJIT_CONV_F64_FROM_S32)
            srcw = (sljit_s32)srcw;

        FAIL_IF(load_immediate(compiler, TMP_REG1, srcw, TMP_REG3));
        src = TMP_REG1;
    }

    FAIL_IF(push_inst(compiler, MOVGR2FR_W | FMT(op) | FRD(dst_r) | RJ(src)));
    FAIL_IF(push_inst(compiler, FFINT_S_W | FMT2(op) | flags | FRD(dst_r) | FRJ(dst_r)));

    if (dst & SLJIT_MEM)
        return emit_op_mem2(compiler, FLOAT_DATA(op), TMP_FREG1, dst, dstw, 0, 0);
    return SLJIT_SUCCESS;
}

static SLJIT_INLINE sljit_s32 sljit_emit_fop1_cmp(
    struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 src1, sljit_sw src1w, sljit_s32 src2, sljit_sw src2w)
{
    sljit_ins inst;

    if (src1 & SLJIT_MEM) {
        FAIL_IF(emit_op_mem2(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG1, src1, src1w, src2, src2w));
        src1 = TMP_FREG1;
    }

    if (src2 & SLJIT_MEM) {
        FAIL_IF(emit_op_mem2(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG2, src2, src2w, 0, 0));
        src2 = TMP_FREG2;
    }

    switch (GET_FLAG_TYPE(op)) {
    case SLJIT_F_EQUAL:
    case SLJIT_ORDERED_EQUAL:
        inst = FCMP_CEQ_S | FMT3(op) | RD(OTHER_FLAG) | FRJ(src1) | FRK(src2);
        break;
    case SLJIT_F_LESS:
    case SLJIT_ORDERED_LESS:
        inst = FCMP_SLT_S | FMT3(op) | RD(OTHER_FLAG) | FRJ(src1) | FRK(src2);
        break;
    case SLJIT_ORDERED_GREATER:
        inst = FCMP_SLT_S | FMT3(op) | RD(OTHER_FLAG) | FRJ(src2) | FRK(src1);
        break;
    case SLJIT_F_GREATER:
    case SLJIT_UNORDERED_OR_GREATER:
        inst = FCMP_SLE_S | FMT3(op) | RD(OTHER_FLAG) | FRJ(src1) | FRK(src2);
        break;
    case SLJIT_UNORDERED_OR_LESS:
        inst = FCMP_SLE_S | FMT3(op) | RD(OTHER_FLAG) | FRJ(src2) | FRK(src1);
        break;
    case SLJIT_UNORDERED_OR_EQUAL: /* Not supported. */
        FAIL_IF(push_inst(compiler, FCMP_SLT_S | FMT3(op) | RD(OTHER_FLAG) | FRJ(src1) | FRK(src2)));
        FAIL_IF(push_inst(compiler, FCMP_SLT_S | FMT3(op) | RD(TMP_REG1) | FRJ(src2) | FRK(src1)));
        inst = OR | RD(OTHER_FLAG) | RJ(OTHER_FLAG) | RK(TMP_REG1);
        break;
    default: /* SLJIT_UNORDERED */
        FAIL_IF(push_inst(compiler, FADD_S | FMT(op) | FRD(TMP_FREG1) | FRJ(src1) | FRK(src2)));
        inst = FCMP_CEQ_S | FMT3(op) | RD(OTHER_FLAG) | FRJ(TMP_FREG1) | FRK(TMP_FREG1);
        break;
    }

    return push_inst(compiler, inst);
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_fop1(
    struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw dstw, sljit_s32 src, sljit_sw srcw)
{
    sljit_s32 dst_r;

    CHECK_ERROR();
    compiler->cache_arg = 0;
    compiler->cache_argw = 0;

    SLJIT_COMPILE_ASSERT((SLJIT_32 == 0x100) && !(DOUBLE_DATA & 0x2), float_transfer_bit_error);
    SELECT_FOP1_OPERATION_WITH_CHECKS(compiler, op, dst, dstw, src, srcw);

    if (GET_OPCODE(op) == SLJIT_CONV_F64_FROM_F32)
        op ^= SLJIT_32;

    dst_r = FAST_IS_REG(dst) ? dst : TMP_FREG1;

    if (src & SLJIT_MEM) {
        FAIL_IF(emit_op_mem2(compiler, FLOAT_DATA(op) | LOAD_DATA, dst_r, src, srcw, dst, dstw));
        src = dst_r;
    }

    switch (GET_OPCODE(op)) {
    case SLJIT_MOV_F64:
        if (src != dst_r) {
            if (dst_r != TMP_FREG1)
                // NOTE : in this case FRJ && FRK target is same register,so fsgnj.s -> fmv.s
                // FAIL_IF(push_inst(compiler, FSGNJ_S | FMT(op) | FRD(dst_r) | FRJ(src) | FRK(src)));
                FAIL_IF(push_inst(compiler, FMOV_S | FMT(op) | FRD(dst_r) | FRJ(src)));
            else
                dst_r = src;
        }
        break;
    case SLJIT_NEG_F64:
        // NOTE : in this case FRJ && FRK target is same register,so fsgnjn.s -> fneg.s
        // FAIL_IF(push_inst(compiler, FSGNJ_S | FMT(op) | FRD(dst_r) | FRJ(src) | FRK(src)));
        FAIL_IF(push_inst(compiler, FNEG_S | FMT(op) | FRD(dst_r) | FRJ(src)));
        break;
    case SLJIT_ABS_F64:
        // NOTE : in this case FRJ && FRK target is same register,so fsgnjx.s -> fabs.s
        // FAIL_IF(push_inst(compiler, FSGNJ_S | FMT(op) | FRD(dst_r) | FRJ(src) | FRK(src)));
        FAIL_IF(push_inst(compiler, FABS_S | FMT(op) | FRD(dst_r) | FRJ(src)));
        break;
    case SLJIT_CONV_F64_FROM_F32:
        /* The SLJIT_32 bit is inverted because sljit_f32 needs to be loaded from the memory. */
        FAIL_IF(push_inst(compiler, FCVT_S_D | FMT(op) | FMT2(op) | FRD(dst_r) | FRJ(src)));
        op ^= SLJIT_32;
        break;
    }

    if (dst & SLJIT_MEM)
        return emit_op_mem2(compiler, FLOAT_DATA(op), dst_r, dst, dstw, 0, 0);
    return SLJIT_SUCCESS;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_fop2(struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw dstw,
    sljit_s32 src1, sljit_sw src1w, sljit_s32 src2, sljit_sw src2w)
{
    sljit_s32 dst_r, flags = 0;

    CHECK_ERROR();
    CHECK(check_sljit_emit_fop2(compiler, op, dst, dstw, src1, src1w, src2, src2w));
    ADJUST_LOCAL_OFFSET(dst, dstw);
    ADJUST_LOCAL_OFFSET(src1, src1w);
    ADJUST_LOCAL_OFFSET(src2, src2w);

    compiler->cache_arg = 0;
    compiler->cache_argw = 0;

    dst_r = FAST_IS_REG(dst) ? dst : TMP_FREG2;

    if (src1 & SLJIT_MEM) {
        if (getput_arg_fast(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG1, src1, src1w)) {
            FAIL_IF(compiler->error);
            src1 = TMP_FREG1;
        } else
            flags |= SLOW_SRC1;
    }

    if (src2 & SLJIT_MEM) {
        if (getput_arg_fast(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG2, src2, src2w)) {
            FAIL_IF(compiler->error);
            src2 = TMP_FREG2;
        } else
            flags |= SLOW_SRC2;
    }

    if ((flags & (SLOW_SRC1 | SLOW_SRC2)) == (SLOW_SRC1 | SLOW_SRC2)) {
        if (!can_cache(src1, src1w, src2, src2w) && can_cache(src1, src1w, dst, dstw)) {
            FAIL_IF(getput_arg(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG2, src2, src2w, src1, src1w));
            FAIL_IF(getput_arg(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG1, src1, src1w, dst, dstw));
        } else {
            FAIL_IF(getput_arg(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG1, src1, src1w, src2, src2w));
            FAIL_IF(getput_arg(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG2, src2, src2w, dst, dstw));
        }
    } else if (flags & SLOW_SRC1)
        FAIL_IF(getput_arg(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG1, src1, src1w, dst, dstw));
    else if (flags & SLOW_SRC2)
        FAIL_IF(getput_arg(compiler, FLOAT_DATA(op) | LOAD_DATA, TMP_FREG2, src2, src2w, dst, dstw));

    if (flags & SLOW_SRC1)
        src1 = TMP_FREG1;
    if (flags & SLOW_SRC2)
        src2 = TMP_FREG2;

    switch (GET_OPCODE(op)) {
    case SLJIT_ADD_F64:
        FAIL_IF(push_inst(compiler, FADD_S | FMT4(op) | FRD(dst_r) | FRJ(src1) | FRK(src2)));
        break;

    case SLJIT_SUB_F64:
        FAIL_IF(push_inst(compiler, FSUB_S | FMT4(op) | FRD(dst_r) | FRJ(src1) | FRK(src2)));
        break;

    case SLJIT_MUL_F64:
        FAIL_IF(push_inst(compiler, FMUL_S | FMT4(op) | FRD(dst_r) | FRJ(src1) | FRK(src2)));
        break;

    case SLJIT_DIV_F64:
        FAIL_IF(push_inst(compiler, FDIV_S | FMT4(op) | FRD(dst_r) | FRJ(src1) | FRK(src2)));
        break;
    }

    if (dst_r == TMP_FREG2)
        FAIL_IF(emit_op_mem2(compiler, FLOAT_DATA(op), TMP_FREG2, dst, dstw, 0, 0));

    return SLJIT_SUCCESS;
}

#undef FLOAT_DATA
#undef FMT

/* --------------------------------------------------------------------- */
/*  Conditional instructions                                             */
/* --------------------------------------------------------------------- */

SLJIT_API_FUNC_ATTRIBUTE struct sljit_label* sljit_emit_label(struct sljit_compiler* compiler)
{
    struct sljit_label* label;

    CHECK_ERROR_PTR();
    CHECK_PTR(check_sljit_emit_label(compiler));

    if (compiler->last_label && compiler->last_label->size == compiler->size)
        return compiler->last_label;

    label = (struct sljit_label*)ensure_abuf(compiler, sizeof(struct sljit_label));
    PTR_FAIL_IF(!label);
    set_label(label, compiler);
    return label;
}

#define BRANCH_LENGTH ((sljit_ins)(7 << 10))

SLJIT_API_FUNC_ATTRIBUTE struct sljit_jump* sljit_emit_jump(struct sljit_compiler* compiler, sljit_s32 type)
{
    struct sljit_jump* jump;
    sljit_ins inst;

    CHECK_ERROR_PTR();
    CHECK_PTR(check_sljit_emit_jump(compiler, type));

    jump = (struct sljit_jump*)ensure_abuf(compiler, sizeof(struct sljit_jump));
    PTR_FAIL_IF(!jump);
    set_jump(jump, compiler, type & SLJIT_REWRITABLE_JUMP);
    type &= 0xff;

    switch (type) {
    case SLJIT_EQUAL:
        inst = BNE | RJ(EQUAL_FLAG) | RD(TMP_ZERO) | BRANCH_LENGTH;
        break;
    case SLJIT_NOT_EQUAL:
        inst = BEQ | RJ(EQUAL_FLAG) | RD(TMP_ZERO) | BRANCH_LENGTH;
        break;
    case SLJIT_LESS:
    case SLJIT_GREATER:
    case SLJIT_SIG_LESS:
    case SLJIT_SIG_GREATER:
    case SLJIT_OVERFLOW:
    case SLJIT_CARRY:
    case SLJIT_F_EQUAL:
    case SLJIT_ORDERED_EQUAL:
    case SLJIT_ORDERED_NOT_EQUAL: /* Not supported. */
    case SLJIT_F_LESS:
    case SLJIT_ORDERED_LESS:
    case SLJIT_ORDERED_GREATER:
    case SLJIT_F_LESS_EQUAL:
    case SLJIT_ORDERED_LESS_EQUAL:
    case SLJIT_ORDERED_GREATER_EQUAL:
    case SLJIT_ORDERED:
        inst = BEQ | RJ(OTHER_FLAG) | RD(TMP_ZERO) | BRANCH_LENGTH;
        break;
    case SLJIT_GREATER_EQUAL:
    case SLJIT_LESS_EQUAL:
    case SLJIT_SIG_GREATER_EQUAL:
    case SLJIT_SIG_LESS_EQUAL:
    case SLJIT_NOT_OVERFLOW:
    case SLJIT_NOT_CARRY:
    case SLJIT_F_NOT_EQUAL:
    case SLJIT_UNORDERED_OR_NOT_EQUAL:
    case SLJIT_UNORDERED_OR_EQUAL: /* Not supported. */
    case SLJIT_F_GREATER_EQUAL:
    case SLJIT_UNORDERED_OR_GREATER_EQUAL:
    case SLJIT_UNORDERED_OR_LESS_EQUAL:
    case SLJIT_F_GREATER:
    case SLJIT_UNORDERED_OR_GREATER:
    case SLJIT_UNORDERED_OR_LESS:
    case SLJIT_UNORDERED:
        inst = BNE | RJ(OTHER_FLAG) | RD(TMP_ZERO) | BRANCH_LENGTH;
        break;
    default:
        /* Not conditional branch. */
        inst = 0;
        break;
    }

    if (inst != 0) {
        PTR_FAIL_IF(push_inst(compiler, inst));
        jump->flags |= IS_COND;
    }

    jump->addr = compiler->size;
    inst = JIRL | RJ(TMP_REG1) | IMM_OFFS16(0);

    if (type >= SLJIT_FAST_CALL) {
        jump->flags |= IS_CALL;
        inst |= RD(RETURN_ADDR_REG);
    }

    PTR_FAIL_IF(push_inst(compiler, inst));

    /* Maximum number of instructions required for generating a constant. */
    compiler->size += 5;
    return jump;
}

SLJIT_API_FUNC_ATTRIBUTE struct sljit_jump* sljit_emit_call(struct sljit_compiler* compiler, sljit_s32 type, sljit_s32 arg_types)
{
    SLJIT_UNUSED_ARG(arg_types);
    CHECK_ERROR_PTR();
    CHECK_PTR(check_sljit_emit_call(compiler, type, arg_types));

    if (type & SLJIT_CALL_RETURN) {
        PTR_FAIL_IF(emit_stack_frame_release(compiler, 0));
        type = SLJIT_JUMP | (type & SLJIT_REWRITABLE_JUMP);
    }

    SLJIT_SKIP_CHECKS(compiler);
    return sljit_emit_jump(compiler, type);
}

SLJIT_API_FUNC_ATTRIBUTE struct sljit_jump* sljit_emit_cmp(
    struct sljit_compiler* compiler, sljit_s32 type, sljit_s32 src1, sljit_sw src1w, sljit_s32 src2, sljit_sw src2w)
{
    struct sljit_jump* jump;
    sljit_s32 flags;
    sljit_ins inst;

    CHECK_ERROR_PTR();
    CHECK_PTR(check_sljit_emit_cmp(compiler, type, src1, src1w, src2, src2w));
    ADJUST_LOCAL_OFFSET(src1, src1w);
    ADJUST_LOCAL_OFFSET(src2, src2w);

    compiler->cache_arg = 0;
    compiler->cache_argw = 0;
    flags = ((type & SLJIT_32) ? INT_DATA : WORD_DATA) | LOAD_DATA;

    if (src1 & SLJIT_MEM) {
        PTR_FAIL_IF(emit_op_mem2(compiler, flags, TMP_REG1, src1, src1w, src2, src2w));
        src1 = TMP_REG1;
    }

    if (src2 & SLJIT_MEM) {
        PTR_FAIL_IF(emit_op_mem2(compiler, flags, TMP_REG2, src2, src2w, 0, 0));
        src2 = TMP_REG2;
    }

    if (src1 & SLJIT_IMM) {
        if (src1w != 0) {
            PTR_FAIL_IF(load_immediate(compiler, TMP_REG1, src1w, TMP_REG3));
            src1 = TMP_REG1;
        } else
            src1 = TMP_ZERO;
    }

    if (src2 & SLJIT_IMM) {
        if (src2w != 0) {
            PTR_FAIL_IF(load_immediate(compiler, TMP_REG2, src2w, TMP_REG3));
            src2 = TMP_REG2;
        } else
            src2 = TMP_ZERO;
    }

    jump = (struct sljit_jump*)ensure_abuf(compiler, sizeof(struct sljit_jump));
    PTR_FAIL_IF(!jump);
    set_jump(jump, compiler, (sljit_u32)((type & SLJIT_REWRITABLE_JUMP) | IS_COND));
    type &= 0xff;

    switch (type) {
    case SLJIT_EQUAL:
        inst = BNE | RJ(src1) | RD(src2) | BRANCH_LENGTH;
        break;
    case SLJIT_NOT_EQUAL:
        inst = BEQ | RJ(src1) | RD(src2) | BRANCH_LENGTH;
        break;
    case SLJIT_LESS:
        inst = BGEU | RJ(src1) | RD(src2) | BRANCH_LENGTH;
        break;
    case SLJIT_GREATER_EQUAL:
        inst = BLTU | RJ(src1) | RD(src2) | BRANCH_LENGTH;
        break;
    case SLJIT_GREATER:
        inst = BGEU | RJ(src2) | RD(src1) | BRANCH_LENGTH;
        break;
    case SLJIT_LESS_EQUAL:
        inst = BLTU | RJ(src2) | RD(src1) | BRANCH_LENGTH;
        break;
    case SLJIT_SIG_LESS:
        inst = BGE | RJ(src1) | RD(src2) | BRANCH_LENGTH;
        break;
    case SLJIT_SIG_GREATER_EQUAL:
        inst = BLT | RJ(src1) | RD(src2) | BRANCH_LENGTH;
        break;
    case SLJIT_SIG_GREATER:
        inst = BGE | RJ(src2) | RD(src1) | BRANCH_LENGTH;
        break;
    case SLJIT_SIG_LESS_EQUAL:
        inst = BLT | RJ(src2) | RD(src1) | BRANCH_LENGTH;
        break;
    }

    PTR_FAIL_IF(push_inst(compiler, inst));

    jump->addr = compiler->size;
    PTR_FAIL_IF(push_inst(compiler, JIRL | RD(TMP_ZERO) | RJ(TMP_REG1) | IMM_OFFS16(0)));

    /* Maximum number of instructions required for generating a constant. */
    compiler->size += 5;
    return jump;
}

#undef BRANCH_LENGTH

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_ijump(struct sljit_compiler* compiler, sljit_s32 type, sljit_s32 src, sljit_sw srcw)
{
    struct sljit_jump* jump;

    CHECK_ERROR();
    CHECK(check_sljit_emit_ijump(compiler, type, src, srcw));

    if (!(src & SLJIT_IMM)) {
        if (src & SLJIT_MEM) {
            ADJUST_LOCAL_OFFSET(src, srcw);
            FAIL_IF(emit_op_mem(compiler, WORD_DATA | LOAD_DATA, TMP_REG1, src, srcw));
            src = TMP_REG1;
        }
        return push_inst(compiler, JIRL | RD((type >= SLJIT_FAST_CALL) ? RETURN_ADDR_REG : TMP_ZERO) | RJ(src) | IMM_OFFS16(0));
    }

    /* These jumps are converted to jump/call instructions when possible. */
    jump = (struct sljit_jump*)ensure_abuf(compiler, sizeof(struct sljit_jump));
    FAIL_IF(!jump);
    set_jump(jump, compiler, JUMP_ADDR | ((type >= SLJIT_FAST_CALL) ? IS_CALL : 0));
    jump->u.target = (sljit_uw)srcw;

    jump->addr = compiler->size;
    FAIL_IF(
        push_inst(compiler, JIRL | RD((type >= SLJIT_FAST_CALL) ? RETURN_ADDR_REG : TMP_ZERO) | RJ(TMP_REG1) | IMM_OFFS16(0)));

    /* Maximum number of instructions required for generating a constant. */
    compiler->size += 5;
    return SLJIT_SUCCESS;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_icall(
    struct sljit_compiler* compiler, sljit_s32 type, sljit_s32 arg_types, sljit_s32 src, sljit_sw srcw)
{
    SLJIT_UNUSED_ARG(arg_types);
    CHECK_ERROR();
    CHECK(check_sljit_emit_icall(compiler, type, arg_types, src, srcw));

#ifdef PCRE2_STATIC
		if (type == SLJIT_CALL && (srcw & 0x800) != 0)
				srcw -= 0x1000;
#endif

    if (src & SLJIT_MEM) {
        ADJUST_LOCAL_OFFSET(src, srcw);
        FAIL_IF(emit_op_mem(compiler, WORD_DATA | LOAD_DATA, TMP_REG1, src, srcw));
        src = TMP_REG1;
    }

    if (type & SLJIT_CALL_RETURN) {
        if (src >= SLJIT_FIRST_SAVED_REG && src <= (SLJIT_S0 - SLJIT_KEPT_SAVEDS_COUNT(compiler->options))) {
            FAIL_IF(push_inst(compiler, ADDI_D | RD(TMP_REG1) | RJ(src) | IMM_SI12(0)));
            src = TMP_REG1;
        }

        FAIL_IF(emit_stack_frame_release(compiler, 0));
        type = SLJIT_JUMP;
    }

    SLJIT_SKIP_CHECKS(compiler);
    return sljit_emit_ijump(compiler, type, src, srcw);
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_op_flags(
    struct sljit_compiler* compiler, sljit_s32 op, sljit_s32 dst, sljit_sw dstw, sljit_s32 type)
{
    sljit_s32 src_r, dst_r, invert;
    sljit_s32 saved_op = op;
    sljit_s32 mem_type = ((op & SLJIT_32) || op == SLJIT_MOV32) ? (INT_DATA | SIGNED_DATA) : WORD_DATA;

    CHECK_ERROR();
    CHECK(check_sljit_emit_op_flags(compiler, op, dst, dstw, type));
    ADJUST_LOCAL_OFFSET(dst, dstw);

    op = GET_OPCODE(op);
    dst_r = (op < SLJIT_ADD && FAST_IS_REG(dst)) ? dst : TMP_REG2;

    compiler->cache_arg = 0;
    compiler->cache_argw = 0;

    if (op >= SLJIT_ADD && (dst & SLJIT_MEM))
        FAIL_IF(emit_op_mem2(compiler, mem_type | LOAD_DATA, TMP_REG1, dst, dstw, dst, dstw));

    if (type < SLJIT_F_EQUAL) {
        src_r = OTHER_FLAG;
        invert = type & 0x1;

        switch (type) {
        case SLJIT_EQUAL:
        case SLJIT_NOT_EQUAL:
            FAIL_IF(push_inst(compiler, SLTUI | RD(dst_r) | RJ(EQUAL_FLAG) | IMM_SI12(1)));
            src_r = dst_r;
            break;
        case SLJIT_OVERFLOW:
        case SLJIT_NOT_OVERFLOW:
            if (compiler->status_flags_state & (SLJIT_CURRENT_FLAGS_ADD | SLJIT_CURRENT_FLAGS_SUB)) {
                src_r = OTHER_FLAG;
                break;
            }
            FAIL_IF(push_inst(compiler, SLTUI | RD(dst_r) | RJ(OTHER_FLAG) | IMM_SI12(1)));
            src_r = dst_r;
            invert ^= 0x1;
            break;
        }
    } else {
        invert = 0;
        src_r = OTHER_FLAG;

        switch (type) {
        case SLJIT_F_NOT_EQUAL:
        case SLJIT_UNORDERED_OR_NOT_EQUAL:
        case SLJIT_UNORDERED_OR_EQUAL: /* Not supported. */
        case SLJIT_F_GREATER_EQUAL:
        case SLJIT_UNORDERED_OR_GREATER_EQUAL:
        case SLJIT_UNORDERED_OR_LESS_EQUAL:
        case SLJIT_F_GREATER:
        case SLJIT_UNORDERED_OR_GREATER:
        case SLJIT_UNORDERED_OR_LESS:
        case SLJIT_UNORDERED:
            invert = 1;
            break;
        }
    }

    if (invert) {
        FAIL_IF(push_inst(compiler, XORI | RD(dst_r) | RJ(src_r) | IMM_UI12(1)));
        src_r = dst_r;
    }

    if (op < SLJIT_ADD) {
        if (dst & SLJIT_MEM)
            return emit_op_mem(compiler, mem_type, src_r, dst, dstw);

        if (src_r != dst_r)
            return push_inst(compiler, ADDI_D | RD(dst_r) | RJ(src_r) | IMM_SI12(0));
        return SLJIT_SUCCESS;
    }

    mem_type |= CUMULATIVE_OP | IMM_OP | ALT_KEEP_CACHE;

    if (dst & SLJIT_MEM)
        return emit_op(compiler, saved_op, mem_type, dst, dstw, TMP_REG1, 0, src_r, 0);
    return emit_op(compiler, saved_op, mem_type, dst, dstw, dst, dstw, src_r, 0);
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_cmov(
    struct sljit_compiler* compiler, sljit_s32 type, sljit_s32 dst_reg, sljit_s32 src, sljit_sw srcw)
{
    CHECK_ERROR();
    CHECK(check_sljit_emit_cmov(compiler, type, dst_reg, src, srcw));

    return sljit_emit_cmov_generic(compiler, type, dst_reg, src, srcw);
    ;
}

SLJIT_API_FUNC_ATTRIBUTE sljit_s32 sljit_emit_mem(
    struct sljit_compiler* compiler, sljit_s32 type, sljit_s32 reg, sljit_s32 mem, sljit_sw memw)
{
    sljit_s32 flags;

    CHECK_ERROR();
    CHECK(check_sljit_emit_mem(compiler, type, reg, mem, memw));

    if (!(reg & REG_PAIR_MASK))
        return sljit_emit_mem_unaligned(compiler, type, reg, mem, memw);

    if (SLJIT_UNLIKELY(mem & OFFS_REG_MASK)) {
        memw &= 0x3;

        if (SLJIT_UNLIKELY(memw != 0)) {
            FAIL_IF(push_inst(compiler, SLLI_D | RD(TMP_REG1) | RJ(OFFS_REG(mem)) | IMM_UI6(memw)));
            FAIL_IF(push_inst(compiler, ADD_D | RD(TMP_REG1) | RJ(TMP_REG1) | RK(mem & REG_MASK)));
        } else
            FAIL_IF(push_inst(compiler, ADD_D | RD(TMP_REG1) | RJ(mem & REG_MASK) | RK(OFFS_REG(mem))));

        mem = TMP_REG1;
        memw = 0;
    } else if (memw > SIMM_MAX - SSIZE_OF(sw) || memw < SIMM_MIN) {
        if (((memw + 0x800) & 0xfff) <= 0xfff - SSIZE_OF(sw)) {
            FAIL_IF(load_immediate(compiler, TMP_REG1, TO_ARGW_HI(memw), TMP_REG3));
            memw &= 0xfff;
        } else {
            FAIL_IF(load_immediate(compiler, TMP_REG1, memw, TMP_REG3));
            memw = 0;
        }

        if (mem & REG_MASK)
            FAIL_IF(push_inst(compiler, ADD_D | RD(TMP_REG1) | RJ(TMP_REG1) | RK(mem & REG_MASK)));

        mem = TMP_REG1;
    } else {
        mem &= REG_MASK;
        memw &= 0xfff;
    }

    SLJIT_ASSERT((memw >= 0 && memw <= SIMM_MAX - SSIZE_OF(sw)) || (memw > SIMM_MAX && memw <= 0xfff));

    if (!(type & SLJIT_MEM_STORE) && mem == REG_PAIR_FIRST(reg)) {
        FAIL_IF(push_mem_inst(compiler, WORD_DATA | LOAD_DATA, REG_PAIR_SECOND(reg), mem, (memw + SSIZE_OF(sw)) & 0xfff));
        return push_mem_inst(compiler, WORD_DATA | LOAD_DATA, REG_PAIR_FIRST(reg), mem, memw);
    }

    flags = WORD_DATA | (!(type & SLJIT_MEM_STORE) ? LOAD_DATA : 0);

    FAIL_IF(push_mem_inst(compiler, flags, REG_PAIR_FIRST(reg), mem, memw));
    return push_mem_inst(compiler, flags, REG_PAIR_SECOND(reg), mem, (memw + SSIZE_OF(sw)) & 0xfff);
}

#undef TO_ARGW_HI

SLJIT_API_FUNC_ATTRIBUTE struct sljit_const* sljit_emit_const(
    struct sljit_compiler* compiler, sljit_s32 dst, sljit_sw dstw, sljit_sw init_value)
{
    struct sljit_const* const_;
    sljit_s32 dst_r;

    CHECK_ERROR_PTR();
    CHECK_PTR(check_sljit_emit_const(compiler, dst, dstw, init_value));
    ADJUST_LOCAL_OFFSET(dst, dstw);

    const_ = (struct sljit_const*)ensure_abuf(compiler, sizeof(struct sljit_const));
    PTR_FAIL_IF(!const_);
    set_const(const_, compiler);

    dst_r = FAST_IS_REG(dst) ? dst : TMP_REG2;
    PTR_FAIL_IF(emit_const(compiler, dst_r, init_value, ADDI_D | RD(dst_r)));

    if (dst & SLJIT_MEM)
        PTR_FAIL_IF(emit_op_mem(compiler, WORD_DATA, TMP_REG2, dst, dstw));

    return const_;
}

SLJIT_API_FUNC_ATTRIBUTE struct sljit_put_label* sljit_emit_put_label(
    struct sljit_compiler* compiler, sljit_s32 dst, sljit_sw dstw)
{
    struct sljit_put_label* put_label;
    sljit_s32 dst_r;

    CHECK_ERROR_PTR();
    CHECK_PTR(check_sljit_emit_put_label(compiler, dst, dstw));
    ADJUST_LOCAL_OFFSET(dst, dstw);

    put_label = (struct sljit_put_label*)ensure_abuf(compiler, sizeof(struct sljit_put_label));
    PTR_FAIL_IF(!put_label);
    set_put_label(put_label, compiler, 0);

    dst_r = FAST_IS_REG(dst) ? dst : TMP_REG2;
    PTR_FAIL_IF(push_inst(compiler, (sljit_ins)dst_r));
    compiler->size += 5;

    if (dst & SLJIT_MEM)
        PTR_FAIL_IF(emit_op_mem(compiler, WORD_DATA, TMP_REG2, dst, dstw));

    return put_label;
}

SLJIT_API_FUNC_ATTRIBUTE void sljit_set_const(sljit_uw addr, sljit_sw new_constant, sljit_sw executable_offset)
{
    sljit_set_jump_addr(addr, (sljit_uw)new_constant, executable_offset);
}

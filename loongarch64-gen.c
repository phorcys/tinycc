#ifdef TARGET_DEFS_ONLY

/* registers available to the allocator */
/* $r4 - $r11 aka $a0 - $a7, $f0 - $f7 aka $fa0 - $fa7 */
#define NB_REGS		16

#define TREG_R(x)	(x)
#define TREG_F(x)	(x + 8)

#define RC_INT		(1 << 0)
#define RC_FLOAT	(1 << 1)
#define RC_R(x)		(1 << (2 + (x)))
#define RC_F(x)		(1 << (10 + (x)))

#define RC_IRET		(RC_R(0))	/* int return register 1 class */
#define RC_IRE2		(RC_R(1))	/* int return register 2 class */
#define RC_FRET		(RC_F(0))	/* float return register class */

#define REG_IRET	(TREG_R(0))	/* int return register 1 number */
#define REG_IRE2	(TREG_R(1))	/* int return register 2 number */
#define REG_FRET	(TREG_F(0))	/* float return register number */

#define PTR_SIZE	8

#define LDOUBLE_SIZE	16
#define LDOUBLE_ALIGN	16

#define MAX_ALIGN	16

/* we have signed chars */

#else /* !TARGET_DEFS_ONLY */

#define USING_GLOBALS
#include "tcc.h"
#include <assert.h>

ST_DATA const char * const target_machine_defs =
    "__loongarch64\0";

ST_DATA const int reg_classes[NB_REGS] = {
  RC_INT | RC_R(0),
  RC_INT | RC_R(1),
  RC_INT | RC_R(2),
  RC_INT | RC_R(3),
  RC_INT | RC_R(4),
  RC_INT | RC_R(5),
  RC_INT | RC_R(6),
  RC_INT | RC_R(7),
  RC_FLOAT | RC_F(0),
  RC_FLOAT | RC_F(1),
  RC_FLOAT | RC_F(2),
  RC_FLOAT | RC_F(3),
  RC_FLOAT | RC_F(4),
  RC_FLOAT | RC_F(5),
  RC_FLOAT | RC_F(6),
  RC_FLOAT | RC_F(7)
};

#if defined (CONFIG_TCC_BCHECK)
static addr_t func_bound_offset;
static unsigned long func_bound_ind;
ST_DATA int func_bound_add_epilog;
#endif

enum {
    LA_ZERO = 0,
    LA_RA = 1,
    LA_SP = 3,
    LA_A0 = 4,
    LA_T0 = 12,
    LA_T1 = 13,
    LA_FP = 22,
    LA_TMP0 = 12,
};

static int ireg(int r)
{
    assert(r >= 0 && r < 8);
    return LA_A0 + r;
}

static int freg(int r)
{
    assert(r >= TREG_F(0) && r <= TREG_F(7));
    return r - TREG_F(0);
}

static int is_freg(int r)
{
    return r >= TREG_F(0) && r <= TREG_F(7);
}

ST_FUNC void o(unsigned int c)
{
    int ind1 = ind + 4;
    if (nocode_wanted)
        return;
    if (ind1 > cur_text_section->data_allocated)
        section_realloc(cur_text_section, ind1);
    write32le(cur_text_section->data + ind, c);
    ind = ind1;
}

static void la_rrr(uint32_t op, int rd, int rj, int rk)
{
    o(op | rd | (rj << 5) | (rk << 10));
}

static void la_i12(uint32_t op, int rd, int rj, int imm)
{
    if (imm < -2048 || imm > 2047)
        tcc_error("loongarch64: i12 out of range: %d", imm);
    o(op | rd | (rj << 5) | ((imm & 0xfff) << 10));
}

static void la_u12(uint32_t op, int rd, int rj, int imm)
{
    o(op | rd | (rj << 5) | ((imm & 0xfff) << 10));
}

static void la_u6(uint32_t op, int rd, int rj, int imm)
{
    o(op | rd | (rj << 5) | ((imm & 0x3f) << 10));
}

static void la_mov(int rd, int rj)
{
    if (rd != rj)
        la_rrr(0x00150000, rd, rj, LA_ZERO); /* or rd,rj,zero */
}

static void la_movimm(int rd, uint64_t v)
{
    int64_t sv = (int64_t)v;

    if (sv >= -2048 && sv <= 2047) {
        la_i12(0x02c00000, rd, LA_ZERO, sv); /* addi.d */
    } else if ((int32_t)v == (int64_t)v) {
        o(0x14000000 | rd | ((((v + 0x800) >> 12) & 0xfffff) << 5));
        la_u12(0x03800000, rd, rd, v);       /* ori */
    } else {
        o(0x14000000 | rd | ((((v + 0x800) >> 12) & 0xfffff) << 5));
        la_u12(0x03800000, rd, rd, v);
        o(0x16000000 | rd | (((v >> 32) & 0xfffff) << 5));
        la_i12(0x03000000, rd, rd, (int64_t)v >> 52); /* lu52i.d */
    }
}

static void la_addi_large(int rd, int rj, int imm)
{
    if (imm >= -2048 && imm <= 2047) {
        la_i12(0x02c00000, rd, rj, imm);
        return;
    }
    o(0x14000000 | LA_TMP0 | ((((uint32_t)(imm + 0x800) >> 12) & 0xfffff) << 5));
    la_i12(0x02c00000, LA_TMP0, LA_TMP0, (int32_t)imm << 20 >> 20);
    la_rrr(0x00108000, rd, rj, LA_TMP0); /* add.d */
}

static void la_ldst(uint32_t op, int rd, int base, int off)
{
    la_i12(op, rd, base, off);
}

static void la_sp_adjust(int bytes)
{
    la_addi_large(LA_SP, LA_SP, bytes);
}

static int la_addr_reg(int base, int *off)
{
    int fc = *off;
    if (fc >= -2048 && fc <= 2047)
        return base;
    o(0x14000000 | LA_TMP0 | ((((uint32_t)fc + 0x800) >> 12) << 5));
    la_rrr(0x00108000, LA_TMP0, LA_TMP0, base); /* add.d */
    *off = ((fc & 0xfff) ^ 0x800) - 0x800;
    return LA_TMP0;
}

static void la_load_symaddr(int rd, Sym *sym, int64_t addend)
{
    greloca(cur_text_section, sym, ind, R_LARCH_PCALA_HI20, addend);
    o(0x1a000000 | rd);                    /* pcalau12i rd,%pc_hi20(sym) */
    greloca(cur_text_section, sym, ind, R_LARCH_PCALA_LO12, addend);
    la_i12(0x02c00000, rd, rd, 0);         /* addi.d rd,rd,%pc_lo12(sym) */
}

static void la_frrr(uint32_t op, int fd, int fj, int fk)
{
    o(op | fd | (fj << 5) | (fk << 10));
}

static void la_fr(uint32_t op, int fd, int fj)
{
    o(op | fd | (fj << 5));
}

static void la_bstrpick_w(int rd, int rj, int msb, int lsb)
{
    o(0x00608000 | rd | (rj << 5) | (lsb << 10) | (msb << 16));
}

// Patch all branches in list pointed to by t to branch to a:
ST_FUNC void gsym_addr(int t_, int a_)
{
    uint32_t t = t_;
    uint32_t a = a_;
    while (t) {
        unsigned char *ptr = cur_text_section->data + t;
        uint32_t next = read32le(ptr);
        int32_t off = a - t;
        uint32_t imm;
        if (off & 3)
            tcc_error("unaligned branch target");
        if (off + 0x8000000 >= 0x10000000)
            tcc_error("branch out of range");
        imm = off >> 2;
        write32le(ptr, off == 4 ? 0x03400000 :
                  0x50000000 | ((imm & 0xffff) << 10) | ((imm >> 16) & 0x3ff));
        t = next;
    }
}

ST_FUNC void load(int r, SValue *sv)
{
    int fr = sv->r;
    int v = fr & VT_VALMASK;
    int bt = sv->type.t & VT_BTYPE;
    int rr = is_freg(r) ? freg(r) : ireg(r);
    int size, align, base, off = sv->c.i;

    if (fr & VT_LVAL) {
        size = type_size(&sv->type, &align);
        if (bt == VT_PTR || bt == VT_FUNC)
            size = PTR_SIZE;
        if (v == VT_LOCAL || v == VT_LLOCAL) {
            base = LA_FP;
        } else if (v < VT_CONST) {
            base = ireg(v);
            off = 0;
        } else if (v == VT_CONST) {
            base = LA_TMP0;
            off = 0;
            if (fr & VT_SYM)
                la_load_symaddr(base, sv->sym, sv->c.i);
            else
                la_movimm(base, sv->c.i);
        } else {
            tcc_error("loongarch64: unsupported lvalue load kind 0x%x", v);
        }
        base = la_addr_reg(base, &off);
        if (is_freg(r)) {
            la_ldst(size == 4 ? 0x2b000000 : 0x2b800000, rr, base, off);
        } else if (size == 1) {
            la_ldst((sv->type.t & VT_UNSIGNED) ? 0x2a000000 : 0x28000000, rr, base, off);
        } else if (size == 2) {
            la_ldst((sv->type.t & VT_UNSIGNED) ? 0x2a400000 : 0x28400000, rr, base, off);
        } else if (size == 4) {
            la_ldst((sv->type.t & VT_UNSIGNED) ? 0x2a800000 : 0x28800000, rr, base, off);
        } else {
            la_ldst(0x28c00000, rr, base, off);
        }
    } else if (v == VT_CONST) {
        if (is_float(sv->type.t))
            tcc_error("loongarch64: float constants not implemented");
        if (fr & VT_SYM) {
            la_load_symaddr(rr, sv->sym, sv->c.i);
        } else {
            la_movimm(rr, sv->c.i);
        }
    } else if (v < VT_CONST) {
        if (is_freg(r))
            la_fr((bt == VT_DOUBLE) ? 0x01149800 : 0x01149400, rr, freg(v)); /* fmov */
        else
            la_mov(rr, ireg(v));
    } else if (v == VT_LOCAL || v == VT_LLOCAL) {
        int off = sv->c.i;
        int base = la_addr_reg(LA_FP, &off);
        la_i12(0x02c00000, rr, base, off);
    } else if (v == VT_CMP) {
        int op = vtop->cmp_op;
        int a = vtop->cmp_r & 0xff;
        int b = (vtop->cmp_r >> 8) & 0xff;
        int inv = 0;
        if (op == TOK_EQ || op == TOK_NE) {
            la_rrr(0x00118000, rr, a, b); /* sub.d */
            if (op == TOK_EQ) {
                la_u12(0x02400000, rr, rr, 1); /* sltui rd,rd,1 */
            } else {
                la_rrr(0x00128000, rr, LA_ZERO, rr); /* sltu rd,zero,rd */
            }
        } else if (op >= TOK_ULT && op <= TOK_GT) {
            if (op & 1) {
                inv = 1;
                op--;
            }
            if ((op & 7) == 6) {
                int tmp = a;
                a = b;
                b = tmp;
                inv ^= 1;
            }
            la_rrr((op > TOK_UGT) ? 0x00120000 : 0x00128000, rr, a, b);
            if (inv)
                la_u12(0x03c00000, rr, rr, 1); /* xori */
        } else {
            tcc_error("loongarch64: unsupported cmp load");
        }
    } else if ((v & ~1) == VT_JMP) {
        int val = v & 1;
        la_movimm(rr, val);
        gjmp_addr(ind + 8);
        gsym(sv->c.i);
        la_movimm(rr, val ^ 1);
    } else {
        tcc_error("loongarch64: unsupported load kind 0x%x", v);
    }
}

ST_FUNC void store(int r, SValue *sv)
{
    int fr = sv->r & VT_VALMASK;
    int rr = is_freg(r) ? freg(r) : ireg(r);
    int bt = sv->type.t & VT_BTYPE;
    int align, size = type_size(&sv->type, &align);
    int base, off = sv->c.i;

    if (!(sv->r & VT_LVAL))
        tcc_error("loongarch64: store to non-lvalue");
    if (bt == VT_PTR || bt == VT_FUNC)
        size = PTR_SIZE;
    if (fr == VT_LOCAL || fr == VT_LLOCAL) {
        base = LA_FP;
    } else if (fr < VT_CONST) {
        base = ireg(fr);
        off = 0;
    } else if (fr == VT_CONST) {
        base = LA_TMP0;
        off = 0;
        if (sv->r & VT_SYM)
            la_load_symaddr(base, sv->sym, sv->c.i);
        else
            la_movimm(base, sv->c.i);
    } else {
        tcc_error("loongarch64: unsupported store target");
    }
    if (is_freg(r))
        base = la_addr_reg(base, &off),
        la_ldst(size == 4 ? 0x2b400000 : 0x2bc00000, rr, base, off);
    else {
        base = la_addr_reg(base, &off);
        if (size == 1)
        la_ldst(0x29000000, rr, base, off);
        else if (size == 2)
        la_ldst(0x29400000, rr, base, off);
        else if (size == 4)
        la_ldst(0x29800000, rr, base, off);
        else
        la_ldst(0x29c00000, rr, base, off);
    }
}

ST_FUNC void gfunc_call(int nb_args)
{
    int i, align, size, stack_size = 0;
    int *ainfo = tcc_mallocz(nb_args * sizeof *ainfo);
    CType *func_type = &vtop[-nb_args].type;
    Sym *sa = func_type->ref->next;
    int ai = 0, af = 0;

    for (i = 0; i < nb_args; i++) {
        SValue *sv = &vtop[1 + i - nb_args];
        int bt = sv->type.t & VT_BTYPE;
        size = type_size(&sv->type, &align);
        if (bt == VT_STRUCT)
            tcc_error("loongarch64: struct call arguments not implemented");
        if (bt == VT_LDOUBLE)
            tcc_error("loongarch64: long double call arguments not implemented");
        if (align < 8)
            align = 8;
        if (is_float(sv->type.t)) {
            if (af < 8)
                ainfo[i] = 1 | (af++ << 8);
            else
                ainfo[i] = 2;
        } else {
            if (ai < 8)
                ainfo[i] = 0 | (ai++ << 8);
            else
                ainfo[i] = 2;
        }
        if (ainfo[i] == 2) {
            stack_size = (stack_size + align - 1) & -align;
            ainfo[i] |= stack_size << 8;
            stack_size += (size + 7) & -8;
        }
        if (sa)
            sa = sa->next;
    }
    stack_size = (stack_size + 15) & -16;

    if (stack_size) {
        la_sp_adjust(-stack_size);
        for (i = 0; i < nb_args; i++) {
            if ((ainfo[i] & 0xff) == 2) {
                int reg, off = (ainfo[i] >> 8) & 0xffff;
                vrotb(nb_args - i);
                size = type_size(&vtop->type, &align);
                if (is_float(vtop->type.t)) {
                    gv(RC_FLOAT);
                    reg = freg(vtop->r);
                    la_ldst(size == 4 ? 0x2b400000 : 0x2bc00000,
                            reg, LA_SP, off);
                } else {
                    gv(RC_INT);
                    reg = ireg(vtop->r);
                    la_ldst(size == 4 ? 0x29800000 : 0x29c00000,
                            reg, LA_SP, off);
                }
                vtop->r = VT_CONST;
                vrott(nb_args - i);
            }
        }
    }

    if (!((vtop[-nb_args].r & (VT_VALMASK | VT_LVAL)) == VT_CONST &&
          (vtop[-nb_args].r & VT_SYM))) {
        vrotb(nb_args + 1);
        load(TREG_R(7), vtop);
        la_mov(LA_T1, ireg(TREG_R(7)));
        vtop->r = VT_CONST;
        vrott(nb_args + 1);
    }

    for (i = 0; i < nb_args; i++) {
        int kind = ainfo[i] & 0xff;
        if (kind != 2) {
            int reg = (ainfo[i] >> 8) & 0xff;
            vrotb(nb_args - i);
            gv(kind == 1 ? RC_F(reg) : RC_R(reg));
            vrott(nb_args - i);
        }
    }
    vrotb(nb_args + 1);
    save_regs(nb_args + 1);
    if ((vtop->r & (VT_VALMASK | VT_LVAL)) == VT_CONST && (vtop->r & VT_SYM)) {
        greloca(cur_text_section, vtop->sym, ind, R_LARCH_B26, vtop->c.i);
        o(0x54000000); /* bl */
    } else {
        o(0x4c000000 | LA_RA | (LA_T1 << 5)); /* jirl ra,t1,0 */
    }
    vtop -= nb_args + 1;
    if (stack_size)
        la_sp_adjust(stack_size);
    tcc_free(ainfo);
}

static int func_sub_sp_offset;

ST_FUNC void gfunc_prolog(Sym *func_sym)
{
    CType *func_type = &func_sym->type;
    Sym *sym = func_type->ref;
    int ai = 0, af = 0, stack_off = 0;
    int align, size;

    loc = -16;
    func_sub_sp_offset = ind;
    ind += 4 * 4;

    size = type_size(&func_vt, &align);
    if (size > 16)
        tcc_error("loongarch64: large struct return not implemented");

    while ((sym = sym->next) != NULL) {
        int r;
        size = type_size(&sym->type, &align);
        if ((sym->type.t & VT_BTYPE) == VT_STRUCT)
            tcc_error("loongarch64: struct parameters not implemented");
        if ((sym->type.t & VT_BTYPE) == VT_LDOUBLE)
            tcc_error("loongarch64: long double parameters not implemented");
        if (align < 8)
            align = 8;
        loc = (loc - size) & -align;
        if (is_float(sym->type.t)) {
            if (af < 8) {
                r = TREG_F(af++);
                vset(&sym->type, VT_LOCAL | VT_LVAL, loc);
                store(r, vtop);
                vtop--;
                sym_push(sym->v & ~SYM_FIELD, &sym->type, VT_LOCAL | VT_LVAL, loc);
            } else {
                stack_off = (stack_off + align - 1) & -align;
                sym_push(sym->v & ~SYM_FIELD, &sym->type, VT_LLOCAL | VT_LVAL, stack_off);
                stack_off += (size + 7) & -8;
            }
        } else {
            if (ai < 8) {
                r = TREG_R(ai++);
                vset(&sym->type, VT_LOCAL | VT_LVAL, loc);
                store(r, vtop);
                vtop--;
                sym_push(sym->v & ~SYM_FIELD, &sym->type, VT_LOCAL | VT_LVAL, loc);
            } else {
                stack_off = (stack_off + align - 1) & -align;
                sym_push(sym->v & ~SYM_FIELD, &sym->type, VT_LLOCAL | VT_LVAL, stack_off);
                stack_off += (size + 7) & -8;
            }
        }
    }
}

ST_FUNC int gfunc_sret(CType *vt, int variadic, CType *ret, int *align,
		       int *regsize)
{
    int a, size = type_size(vt, &a);
    if ((vt->t & VT_BTYPE) != VT_STRUCT)
        return 1;
    if (size > 16)
        return 0;
    ret->t = size <= 4 ? VT_INT : VT_LLONG;
    ret->ref = NULL;
    *align = 8;
    *regsize = 8;
    return (size + 7) >> 3;
}

ST_FUNC void arch_transfer_ret_regs(int aftercall)
{
    tcc_error("%s: todo", __func__);
}

ST_FUNC void gfunc_return(CType *func_type)
{
    if (is_float(func_type->t))
        gv(RC_FRET);
    else
        gv(RC_IRET);
    vtop--;
}

ST_FUNC void gfunc_epilog(void)
{
    int saved_ind, frame = (-loc + 15) & -16;
    int base, off;
    if (frame < 16)
        frame = 16;
    off = frame - 8;
    base = la_addr_reg(LA_SP, &off);
    la_ldst(0x28c00000, LA_RA, base, off);
    off = frame - 16;
    base = la_addr_reg(LA_SP, &off);
    la_ldst(0x28c00000, LA_FP, base, off);
    la_addi_large(LA_SP, LA_SP, frame);
    o(0x4c000020); /* ret */

    saved_ind = ind;
    ind = func_sub_sp_offset;
    la_addi_large(LA_SP, LA_SP, -frame);
    off = frame - 8;
    base = la_addr_reg(LA_SP, &off);
    la_ldst(0x29c00000, LA_RA, base, off);
    off = frame - 16;
    base = la_addr_reg(LA_SP, &off);
    la_ldst(0x29c00000, LA_FP, base, off);
    la_addi_large(LA_FP, LA_SP, frame);
    ind = saved_ind;
}

ST_FUNC void gen_fill_nops(int bytes)
{
    if (bytes & 3)
        tcc_error("alignment of code section not multiple of 4");
    while (bytes > 0) {
        o(0x03400000); /* andi zero,zero,0 */
        bytes -= 4;
    }
}

// generate forward branch to a label
ST_FUNC int gjmp(int t)
{
    if (nocode_wanted)
        return t;
    o(t);
    return ind - 4;
}

// generate branch to known address
ST_FUNC void gjmp_addr(int a)
{
    int32_t off = a - ind;
    uint32_t imm;
    if (off & 3)
        tcc_error("unaligned branch target");
    if (off + 0x8000000 >= 0x10000000)
        tcc_error("branch out of range");
    imm = off >> 2;
    o(0x50000000 | ((imm & 0xffff) << 10) | ((imm >> 16) & 0x3ff));
}

ST_FUNC int gjmp_append(int n, int t)
{
    void *p;
    if (n) {
        uint32_t n1 = n, n2;
        while ((n2 = read32le(p = cur_text_section->data + n1)))
            n1 = n2;
        write32le(p, t);
        t = n;
    }
    return t;
}

ST_FUNC int gjmp_cond(int op, int t)
{
    int a = vtop->cmp_r & 0xff;
    int b = (vtop->cmp_r >> 8) & 0xff;
    int opcode;
    switch (op) {
    case TOK_EQ: opcode = 0x5c000000; break; /* bne over */
    case TOK_NE: opcode = 0x58000000; break; /* beq over */
    case TOK_LT: opcode = 0x64000000; break; /* bge over */
    case TOK_GE: opcode = 0x60000000; break; /* blt over */
    case TOK_ULT: opcode = 0x6c000000; break; /* bgeu over */
    case TOK_UGE: opcode = 0x68000000; break; /* bltu over */
    case TOK_LE: opcode = 0x60000000; { int tmp = a; a = b; b = tmp; } break;
    case TOK_GT: opcode = 0x64000000; { int tmp = a; a = b; b = tmp; } break;
    case TOK_ULE: opcode = 0x68000000; { int tmp = a; a = b; b = tmp; } break;
    case TOK_UGT: opcode = 0x6c000000; { int tmp = a; a = b; b = tmp; } break;
    default:
        tcc_error("loongarch64: conditional branch not implemented");
    }
    o(opcode | (a << 5) | b | (2 << 10));
    return gjmp(t);
}

ST_FUNC int gtst(int inv, int t)
{
    int r = gv(RC_INT);
    o((inv ? 0x44000000 : 0x40000000) | (ireg(r) << 5) | (2 << 10));
    return gjmp(t);
}

static void gen_opil(int op, int is64)
{
    int a, b, d;
    gv2(RC_INT, RC_INT);
    a = ireg(vtop[-1].r);
    b = ireg(vtop[0].r);
    vtop -= 2;
    d = get_reg(RC_INT);
    vtop++;
    vtop->r = d;
    d = ireg(d);
    switch (op) {
    case '+': la_rrr(is64 ? 0x00108000 : 0x00100000, d, a, b); break;
    case '-': la_rrr(is64 ? 0x00118000 : 0x00110000, d, a, b); break;
    case '*': la_rrr(is64 ? 0x001d8000 : 0x001c0000, d, a, b); break;
    case '/': la_rrr(is64 ? 0x00220000 : 0x00200000, d, a, b); break;
    case TOK_PDIV:
    case TOK_UDIV:
        la_rrr(is64 ? 0x00230000 : 0x00210000, d, a, b);
        break;
    case '%':
        la_rrr(is64 ? 0x00228000 : 0x00208000, d, a, b);
        break;
    case TOK_UMOD:
        la_rrr(is64 ? 0x00238000 : 0x00218000, d, a, b);
        break;
    case '&': la_rrr(0x00148000, d, a, b); break;
    case '|': la_rrr(0x00150000, d, a, b); break;
    case '^': la_rrr(0x00158000, d, a, b); break;
    case TOK_SHL:
        la_rrr(is64 ? 0x00188000 : 0x00170000, d, a, b);
        break;
    case TOK_SHR:
        la_rrr(is64 ? 0x00190000 : 0x00178000, d, a, b);
        break;
    case TOK_SAR:
        la_rrr(is64 ? 0x00198000 : 0x00180000, d, a, b);
        break;
    case TOK_EQ:
    case TOK_NE:
        la_rrr(is64 ? 0x00118000 : 0x00110000, d, a, b);
        vset_VT_CMP(op);
        vtop->cmp_r = d | (LA_ZERO << 8);
        break;
    case TOK_LT:
    case TOK_GE:
    case TOK_LE:
    case TOK_GT:
    case TOK_ULT:
    case TOK_UGE:
    case TOK_ULE:
    case TOK_UGT:
        vset_VT_CMP(op);
        vtop->cmp_r = a | (b << 8);
        break;
    default:
        tcc_error("loongarch64: op '%s' not implemented", get_tok_str(op, NULL));
    }
}

ST_FUNC void gen_opi(int op)
{
    gen_opil(op, 0);
}

ST_FUNC void gen_opl(int op)
{
    gen_opil(op, 1);
}

ST_FUNC void gen_cvt_sxtw(void)
{
    int r = gv(RC_INT);
    la_i12(0x00408000, ireg(r), ireg(r), 0); /* slli.w r,r,0 */
}

ST_FUNC void gen_va_start(void)
{
    tcc_error("%s: todo", __func__);
}

ST_FUNC void gen_va_arg(CType *t)
{
    tcc_error("%s: todo", __func__);
}

ST_FUNC void gen_opf(int op)
{
    int rs1, rs2, rd, dbl;

    if ((vtop->type.t & VT_BTYPE) == VT_LDOUBLE)
        tcc_error("loongarch64: long double operations not implemented");

    gv2(RC_FLOAT, RC_FLOAT);
    dbl = (vtop->type.t & VT_BTYPE) == VT_DOUBLE;
    rs1 = freg(vtop[-1].r);
    rs2 = freg(vtop[0].r);
    vtop--;

    switch (op) {
    case '+': op = 0; goto arith;
    case '-': op = 1; goto arith;
    case '*': op = 2; goto arith;
    case '/': op = 3; goto arith;
arith:
        rd = get_reg(RC_FLOAT);
        vtop->r = rd;
        rd = freg(rd);
        la_frrr((dbl ? 0x01010000 : 0x01008000) + (op << 17),
                rd, rs1, rs2);
        break;
    case TOK_EQ:
    case TOK_NE:
    case TOK_LT:
    case TOK_LE:
    case TOK_GT:
    case TOK_GE: {
        int cmp, swap = 0;
        switch (op) {
        case TOK_EQ: cmp = 4; break; /* ceq */
        case TOK_NE: cmp = 16; break; /* cne */
        case TOK_LT: cmp = 2; break; /* clt */
        case TOK_LE: cmp = 6; break; /* cle */
        case TOK_GT: cmp = 2; swap = 1; break;
        default: cmp = 6; swap = 1; break; /* >= as reversed <= */
        }
        if (swap) {
            int tmp = rs1;
            rs1 = rs2;
            rs2 = tmp;
        }
        rd = get_reg(RC_INT);
        vtop->r = rd;
        la_frrr((dbl ? 0x0c200000 : 0x0c100000) + (cmp << 15),
                0, rs1, rs2);                 /* fcmp.c*.s/d fcc0,fj,fk */
        o(0x0114d400);                         /* movcf2fr fa0,fcc0 */
        o(0x0114b400 | LA_TMP0);               /* movfr2gr.s t0,fa0 */
        la_bstrpick_w(ireg(rd), LA_TMP0, 7, 0);
        break;
    }
    default:
        tcc_error("loongarch64: fp op '%s' not implemented", get_tok_str(op, NULL));
    }
}

ST_FUNC void gen_cvt_itof(int t)
{
    int sr, dr, bt, is64;

    if ((t & VT_BTYPE) == VT_LDOUBLE)
        tcc_error("loongarch64: integer to long double not implemented");
    if (vtop->type.t & VT_UNSIGNED) {
        int func;
        bt = vtop->type.t & VT_BTYPE;
        is64 = bt == VT_LLONG || bt == VT_PTR || bt == VT_FUNC;
        if (!is64) {
            int zr = ireg(gv(RC_INT));
            la_u6(0x00410000, zr, zr, 32); /* slli.d */
            la_u6(0x00450000, zr, zr, 32); /* srli.d */
            vtop->type.t = VT_LLONG | VT_UNSIGNED;
        }
        func = (t & VT_BTYPE) == VT_DOUBLE ? TOK___floatundidf : TOK___floatundisf;
        vpush_helper_func(func);
        vrott(2);
        gfunc_call(1);
        vpushi(0);
        vtop->type.t = t;
        vtop->r = REG_FRET;
        return;
    }

    sr = ireg(gv(RC_INT));
    bt = vtop->type.t & VT_BTYPE;
    is64 = bt == VT_LLONG || bt == VT_PTR || bt == VT_FUNC;
    vtop--;
    dr = get_reg(RC_FLOAT);
    vtop++;
    vtop->r = dr;
    dr = freg(dr);
    if (is64)
        o(0x0114a800 | dr | (sr << 5));        /* movgr2fr.d */
    else
        o(0x0114a400 | dr | (sr << 5));        /* movgr2fr.w */
    la_fr((t & VT_BTYPE) == VT_DOUBLE ?
          (is64 ? 0x011d2800 : 0x011d2000) :
          (is64 ? 0x011d1800 : 0x011d1000),
          dr, dr);                             /* ffint.[sd].[wl] */
}

ST_FUNC void gen_cvt_ftoi(int t)
{
    int sr, dr, ft, is64;

    if ((vtop->type.t & VT_BTYPE) == VT_LDOUBLE)
        tcc_error("loongarch64: long double to integer not implemented");
    ft = vtop->type.t & VT_BTYPE;
    is64 = (t & VT_BTYPE) == VT_LLONG || (t & VT_BTYPE) == VT_PTR;
    sr = freg(gv(RC_FLOAT));
    vtop--;
    dr = get_reg(RC_INT);
    vtop++;
    vtop->r = dr;
    dr = ireg(dr);
    la_fr(ft == VT_DOUBLE ?
          (is64 ? 0x011aa800 : 0x011a8800) :
          (is64 ? 0x011aa400 : 0x011a8400),
          sr, sr);                             /* ftintrz.[wl].[sd] */
    o((is64 ? 0x0114b800 : 0x0114b400) | dr | (sr << 5));
}

ST_FUNC void gen_cvt_ftof(int t)
{
    int st = vtop->type.t & VT_BTYPE;
    int sr, dr;

    t &= VT_BTYPE;
    if (st == t)
        return;
    if (st == VT_LDOUBLE || t == VT_LDOUBLE)
        tcc_error("loongarch64: long double conversion not implemented");

    sr = freg(gv(RC_FLOAT));
    vtop--;
    dr = get_reg(RC_FLOAT);
    vtop++;
    vtop->r = dr;
    dr = freg(dr);
    la_fr(t == VT_DOUBLE ? 0x01192400 : 0x01191800, dr, sr);
}

ST_FUNC void ggoto(void)
{
	tcc_error("%s: todo", __func__);
}

ST_FUNC void gen_vla_sp_save(int addr)
{
	tcc_error("%s: todo", __func__);
}

ST_FUNC void gen_vla_sp_restore(int addr)
{
	tcc_error("%s: todo", __func__);
}

ST_FUNC void gen_vla_alloc(CType *type, int align)
{
	tcc_error("%s: todo", __func__);
}
#endif

/* What tools/derive_compiler.py adds to the compiler 2.3-991202 to compile zlib: the three rules which its comment lists.
   Written for the addresses of that program (32-bit x86). The passes follow what 2.3.3-000906 does; the C of that part
   of the compiler can be read in the public repository sozud/mwcc-decomp (CC0). Nothing here knows about zlib. */
typedef unsigned short u16; typedef unsigned int u32; typedef unsigned char u8;
#pragma pack(push, 2)
typedef struct { u8 kind, pad; u16 reg, regHi; int offset; int lo, hi; int rest[4]; } VOperand;   /* 34 bytes */
#pragma pack(pop)
typedef struct PCode PCode; typedef struct Block Block;
struct PCode { PCode *next, *prev; Block *block; u32 flags; char p10[16]; u16 op; short argcount; };
struct Block { Block *next, *prev; char p08[12]; PCode *first, *last; int number; char p20[8]; int weight; short count; u16 flags; };

#define F(r, a, args) ((r (*) args) a)
#define blocks (*(Block **)0x50c1b8)
#define current (*(Block **)0x50c604)
#define emitpcode F(PCode *, 0x491520, (int, ...))
#define makepcode F(PCode *, 0x4914c0, (int, ...))
#define deletepcode F(void, 0x491830, (PCode *))
#define insertbefore F(void, 0x491880, (PCode *, PCode *))
#define labelblock(pc) ((*(Block ***)(F(char *, 0x493b50, (PCode *))(pc) + 2))[1])
#define emitlabel F(void, 0x4916f0, (void *))
#define encode F(void, 0x4a6710, (PCode *, int))
enum { NOP = 0xb8, ALIGN = 0x44e /* ".set", unused by C code */, CODE = 0x3b3 };

/* alignlabel: a label in a loop starts at a multiple of 8 (the nop goes before the label) */
void __attribute__((section(".text.a1"))) hook_label(void *label)
{
    if (current->weight >= 8) {
        emitpcode(ALIGN);
        current->last->flags = 0x8100000;
    }
    emitlabel(label);
}

/* a < b as a condition: slt into a register of its own, then bnez, not the macro blt with $at */
void __attribute__((section(".text.a2"))) hook_less(int op, VOperand *a, VOperand *b, void *label)
{
    VOperand t;
    if (op == 0x3d2) {
        if (b->lo == (int)0x80000000) return;
        F(void, 0x486de0, (VOperand *, VOperand *, int))(&t, a, b->hi);
    } else if (op == 0x3d6) {
        F(void, 0x486f10, (VOperand *, VOperand *, int))(&t, a, b->hi);
    } else if (op == 0x3d0) {
        F(void, 0x4868f0, (VOperand *, VOperand *, VOperand *))(&t, a, b);
    } else {
        F(void, 0x486920, (VOperand *, VOperand *, VOperand *))(&t, a, b);
    }
    F(void, 0x487f40, (int, VOperand *, void *))(0x2a, &t, label);
}

/* padloop: a loop of fewer than seven instructions is filled with nops before its branch. 2.3.3 looks at the first exit
   block of each loop which the loop-invariant pass found, and takes loops of up to three blocks; the unknown build
   leaves the two-block loops of gen_bitlen and huft_build alone, so here the loop must be one block. */
static void padexit(char *loop)
{
    void **exits = *(void ***)(loop + 0x24);
    Block *block;
    PCode *last;
    int count;
    if (!exits) return;
    block = exits[1];
    last = block->last;
    if (!last || !(last->flags & 0x10000000) || labelblock(last) != block) return;
    for (count = block->count; count <= 6; count++) insertbefore(last, makepcode(NOP));
}

void __attribute__((section(".text.a3"))) hook_pad(void)
{
    if (*(void **)0x50c3bc) {
        F(void, 0x4e85a0, (void (*)(char *)))(padexit);
        *(void **)0x50c3bc = 0;
    }
    F(void, 0x4a6e20, (void))();
}

/* the alignment marks become a nop or nothing */
void __attribute__((section(".text.a4"))) hook_layout(void *func)
{
    Block *b; PCode *pc, *next, *nop; u32 at = 0; int slot;
    for (b = blocks; b; b = b->next) {
        for (slot = 0, pc = b->first; pc; pc = next) {
            next = pc->next;
            if (pc->flags & 0x40000000) slot = 4;
            else if (pc->op == ALIGN) {
                if (at & 4) { nop = makepcode(NOP); insertbefore(pc, nop); encode(nop, 1); at += 4; }
                deletepcode(pc);
            } else if (pc->op < CODE) at += 4;
        }
        at += slot;
    }
    F(void, 0x4a6ef0, (void *))(func);
}

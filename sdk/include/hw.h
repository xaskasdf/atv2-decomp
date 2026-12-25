/* The hardware as the libraries use it: registers in memory, the registers of VU0, and the instructions which C does not have.
   On the console every name is one access or one instruction. With SDK_PORTABLE they are calls of the functions declared
   here, which the port supplies (an emulated device, or nothing at all). Addresses and numbers are the console's. */
#ifndef SDK_INCLUDE_HW_H
#define SDK_INCLUDE_HW_H

/* control registers of VU0 by number: 0-15 = VI00-VI15, then */
#define VU0_STATUS  16
#define VU0_MAC     17
#define VU0_CLIP    18
#define VU0_R       20
#define VU0_I       21
#define VU0_Q       22
#define VU0_TPC     26
#define VU0_CMSAR0  27                  /* start address of a program */
#define VU0_FBRST   28                  /* force break, reset, stop at D and T bits: VU0 in bits 0-3, VU1 in bits 8-11 */
#define VU0_VPUSTAT 29                  /* what both are doing, in the same places */
#define VU0_CMSAR1  31                  /* writing it starts VU1 */

/* addresses of the registers: the two VIF, the GIF, the GS's status, the channels of the DMA controller */
#define VIF0_FBRST 0x10003810
#define VIF0_ERR   0x10003820
#define VIF0_MARK  0x10003830
#define VIF1_STAT  0x10003c00
#define VIF1_FBRST 0x10003c10
#define VIF1_ERR   0x10003c20
#define VIF1_MARK  0x10003c30
#define VIF1_CYCLE 0x10003c40
#define VIF1_MODE  0x10003c50
#define VIF1_NUM   0x10003c60
#define VIF1_MASK  0x10003c70
#define VIF1_CODE  0x10003c80
#define VIF1_ITOPS 0x10003c90
#define VIF1_BASE  0x10003ca0
#define VIF1_OFST  0x10003cb0
#define VIF1_TOPS  0x10003cc0
#define VIF1_ITOP  0x10003cd0
#define VIF1_TOP   0x10003ce0
#define VIF1_ROW0  0x10003d00
#define VIF1_ROW1  0x10003d10
#define VIF1_ROW2  0x10003d20
#define VIF1_ROW3  0x10003d30
#define VIF1_COL0  0x10003d40
#define VIF1_COL1  0x10003d50
#define VIF1_COL2  0x10003d60
#define VIF1_COL3  0x10003d70
#define VIF1_STAT_FIFO_FULL 0x10000000  /* 16 quadwords, the most its count can say */
#define VIF0_FIFO  0x10004000
#define VIF1_FIFO  0x10005000
#define GIF_CTRL   0x10003000
#define GS_CSR     0x12001000
#define DMA_VIF0     0x10008000
#define DMA_VIF1     0x10009000
#define DMA_GIF      0x1000a000
#define DMA_FROM_IPU 0x1000b000
#define DMA_TO_IPU   0x1000b400
#define DMA_SIF0     0x1000c000
#define DMA_SIF1     0x1000c400
#define DMA_SIF2     0x1000c800
#define DMA_FROM_SPR 0x1000d000
#define DMA_TO_SPR   0x1000d400

#ifndef SDK_PORTABLE

typedef int HwQuad __attribute__((mode(TI)));

#define HW_READ32(address)          (*(volatile unsigned int *)(address))
#define HW_READ64(address)          (*(volatile unsigned long *)(address))
#define HW_READ128(address)         (*(volatile HwQuad *)(address))
#define HW_WRITE32(address, value)  (*(volatile unsigned int *)(address) = (value))
#define HW_WRITE64(address, value)  (*(volatile unsigned long *)(address) = (value))
#define HW_WRITE128(address, value) (*(volatile HwQuad *)(address) = (value))
#define QUAD_CLEAR(quad)            ((quad) = 0)

#define HW_STR(x)  HW_STR_(x)          /* the number behind a name, as text */
#define HW_STR_(x) #x
/* a control register of VU0 to a variable; _ANY: in any order with its neighbours; and from a variable */
#define VU0_GET(reg, to)     __asm__ volatile ("cfc2 %0,$" HW_STR(reg) : "=r" (to))
#define VU0_GET_ANY(reg, to) __asm__ ("cfc2 %0,$" HW_STR(reg) : "=r" (to))
#define VU0_PUT(reg, from)   __asm__ volatile ("ctc2 %0,$" HW_STR(reg) : : "r" (from))
/* set bits of control register reg; `scratch` is a variable for the value on its way, and keeps it */
#define VU0_SET_BITS(reg, bits, scratch) \
    __asm__ volatile ("cfc2 %0,$" HW_STR(reg) "\n\tori %0,%0," HW_STR(bits) "\n\tctc2 %0,$" HW_STR(reg) : "+r" (scratch))
/* vector register n from memory */
#define VU0_LOAD(n, from)    __asm__ volatile ("lqc2 $vf" #n ",%0" : : "m" (from))

#else

typedef struct { unsigned int w[4]; } HwQuad;

extern unsigned int hwRead32(unsigned int address);
extern unsigned long long hwRead64(unsigned int address);
extern HwQuad hwRead128(unsigned int address);
extern void hwWrite32(unsigned int address, unsigned int value);
extern void hwWrite64(unsigned int address, unsigned long long value);
extern void hwWrite128(unsigned int address, HwQuad value);
extern unsigned int hwReadVu0Control(int reg);
extern void hwWriteVu0Control(int reg, unsigned int value);
extern void hwWriteVu0Vector(int n, const void *from);
extern void hwReadVu0Memory(unsigned int quad, void *to);           /* in quadwords; from 0x400 on the registers of VU1 */
extern void hwWriteVu0Memory(unsigned int quad, const void *from);
extern void hwStartVu0(unsigned int address);

#define HW_READ32(address)          hwRead32(address)
#define HW_READ64(address)          hwRead64(address)
#define HW_READ128(address)         hwRead128(address)
#define HW_WRITE32(address, value)  hwWrite32(address, value)
#define HW_WRITE64(address, value)  hwWrite64(address, value)
#define HW_WRITE128(address, value) hwWrite128(address, value)
#define QUAD_CLEAR(quad)            ((quad).w[0] = (quad).w[1] = (quad).w[2] = (quad).w[3] = 0)
#define VU0_GET(reg, to)     ((to) = hwReadVu0Control(reg))
#define VU0_GET_ANY(reg, to) ((to) = hwReadVu0Control(reg))
#define VU0_SET_BITS(reg, bits, scratch) ((scratch) = hwReadVu0Control(reg) | (bits), hwWriteVu0Control(reg, scratch))
#define VU0_PUT(reg, from)   hwWriteVu0Control(reg, from)
#define VU0_LOAD(n, from)    hwWriteVu0Vector(n, &(from))

#endif

/* ---- What the EE can do and C cannot say: one name for each instruction, or for the one register which it reaches. The
   functions of the libraries use only these names; the instructions themselves stand here and nowhere else.
   With SDK_PORTABLE: what orders memory or interrupts is nothing at all, for a program without interrupt handlers and with
   one processor; what has no meaning outside the console stops the program with a message (hwNotPossible). */

#define SR_EIE 0x10000                  /* cop0_status(): interrupts on */

#ifndef SDK_PORTABLE

/* wait until loads, stores and cache operations are done; wait until the pipeline is empty: from here on what was written to
   coprocessor 0 counts */
#define sync_memory()    __asm__ volatile ("sync")
#define sync_pipeline()  __asm__ volatile ("sync.p")

/* interrupts of the processor. `di` may take effect late: read cop0_status() until it shows them off */
#define interrupts_on()  __asm__ volatile ("ei")
#define interrupts_off() __asm__ volatile ("di")

/* the registers of coprocessor 0, by their numbers */
#define COP0_READ(n)     ({ unsigned int value_; __asm__ volatile ("mfc0 %0,$" #n : "=r" (value_)); value_; })
#define COP0_WRITE(n, v) __asm__ volatile ("mtc0 %0,$" #n : : "r" (v))
#define COP0_CLEAR(n)    __asm__ volatile ("mtc0 $0,$" #n)

#define cop0_index()          COP0_READ(0)      /* the entry of the TLB which tlb_*() work on; negative: tlb_probe() found none */
#define cop0_entry_lo0()      COP0_READ(2)      /* an entry: the even page, */
#define cop0_entry_lo1()      COP0_READ(3)      /* the odd page, */
#define cop0_page_mask()      COP0_READ(5)      /* their size, */
#define cop0_entry_hi()       COP0_READ(10)     /* and the address */
#define cop0_count()          COP0_READ(9)      /* cycles of the processor, mod 2^32 */
#define cop0_status()         COP0_READ(12)
#define get_cop0_status(to)   __asm__ volatile ("mfc0 %0,$12" : "=r" (to))    /* straight into the variable, too */
#define set_cop0_status(v)    COP0_WRITE(12, v)
#define cop0_tag_lo()         COP0_READ(28)     /* what cache_load_tag() read */
#define set_cop0_index(v)     COP0_WRITE(0, v)
#define set_cop0_entry_lo0(v) COP0_WRITE(2, v)
#define set_cop0_entry_lo1(v) COP0_WRITE(3, v)
#define set_cop0_page_mask(v) COP0_WRITE(5, v)
#define set_cop0_entry_hi(v)  COP0_WRITE(10, v)
/* the entries below `wired` are never replaced at random. It is read straight into the variable `to`: with a value of its own
   between them, as above, the compiler chooses other registers in the kernel's ExpandScratchPad */
#define get_cop0_wired(to)    __asm__ volatile ("mfc0 %0,$6" : "=r" (to))
#define set_cop0_wired(v)     COP0_WRITE(6, v)
#define clear_cop0_entry_lo0() COP0_CLEAR(2)    /* the same with 0 */
#define clear_cop0_entry_lo1() COP0_CLEAR(3)
#define clear_cop0_page_mask() COP0_CLEAR(5)
#define clear_cop0_wired()     COP0_CLEAR(6)

/* the TLB, through the registers above */
#define tlb_probe()        __asm__ volatile ("tlbp")    /* look for the entry of entry_hi */
#define tlb_read()         __asm__ volatile ("tlbr")
#define tlb_write()        __asm__ volatile ("tlbwi")
#define tlb_write_random() __asm__ volatile ("tlbwr")   /* the processor chooses the entry, not a wired one */

/* one line of the data cache by its place: `index` is the address modulo 4096, `way` 0 or 1, a number written out */
#define CACHE_INDEX(op, index, way)              __asm__ volatile ("cache " #op "," #way "(%0)" : : "r" (index))
#define cache_load_tag(index, way)               CACHE_INDEX(0x10, index, way)
#define cache_write_back_invalidate(index, way)  CACHE_INDEX(0x14, index, way)
#define cache_invalidate(index, way)             CACHE_INDEX(0x16, index, way)

/* the register $gp: where the small variables of the running program are */
#define global_pointer()        ({ int value_; __asm__ volatile ("move %0,$28" : "=r" (value_)); value_; })
#define set_global_pointer(v)   __asm__ volatile ("move $28,%0" : : "r" (v))

/* outside the functions: a variable which is this register, for the rest of the file. The compiler neither saves it nor uses it
   for anything else, so a function can change the return address or the stack pointer of its caller */
#define FILE_REGISTER(type, name, number) register type name __asm__ ("$" #number)
/* no instruction: the compiler may not count on what the variable holds, and sets it again */
#define forget(variable) __asm__ volatile ("" : "=r" (variable))

/* `register int i IN_T9;`: a variable which lives in the register $t9 */
#define IN_T9 __asm__ ("$25")

#else

extern int printf(const char *, ...);
extern void abort(void);
static __inline__ unsigned int hwNotPossible(const char *what)
{
    printf("%s: only the console can do this\n", what);
    abort();
    return 0;
}

#define sync_memory()         ((void)0)
#define sync_pipeline()       ((void)0)
#define interrupts_on()       ((void)0)
#define interrupts_off()      ((void)0)
#define cop0_status()         0                 /* "interrupts are off": nobody waits for them or turns them on again */
#define cop0_index()          hwNotPossible("cop0_index")
#define cop0_entry_lo0()      hwNotPossible("cop0_entry_lo0")
#define cop0_entry_lo1()      hwNotPossible("cop0_entry_lo1")
#define cop0_page_mask()      hwNotPossible("cop0_page_mask")
#define cop0_entry_hi()       hwNotPossible("cop0_entry_hi")
#define get_cop0_wired(to)    ((to) = hwNotPossible("get_cop0_wired"))
#define cop0_count()          hwNotPossible("cop0_count")
#define set_cop0_index(v)     hwNotPossible("set_cop0_index")
#define set_cop0_entry_lo0(v) hwNotPossible("set_cop0_entry_lo0")
#define set_cop0_entry_lo1(v) hwNotPossible("set_cop0_entry_lo1")
#define set_cop0_page_mask(v) hwNotPossible("set_cop0_page_mask")
#define set_cop0_entry_hi(v)  hwNotPossible("set_cop0_entry_hi")
#define set_cop0_wired(v)     hwNotPossible("set_cop0_wired")
#define clear_cop0_entry_lo0() hwNotPossible("clear_cop0_entry_lo0")
#define clear_cop0_entry_lo1() hwNotPossible("clear_cop0_entry_lo1")
#define clear_cop0_page_mask() hwNotPossible("clear_cop0_page_mask")
#define clear_cop0_wired()     hwNotPossible("clear_cop0_wired")
#define tlb_probe()           hwNotPossible("tlb_probe")
#define tlb_read()            hwNotPossible("tlb_read")
#define tlb_write()           hwNotPossible("tlb_write")
#define tlb_write_random()    hwNotPossible("tlb_write_random")
/* a processor whose DMA sees its caches needs none of these */
#define cop0_tag_lo()                            0
#define cache_load_tag(index, way)               ((void)0)
#define cache_write_back_invalidate(index, way)  ((void)0)
#define cache_invalidate(index, way)             ((void)0)
#define global_pointer()        ((int)hwNotPossible("global_pointer"))
#define get_cop0_status(to)     ((to) = 0)
#define set_cop0_status(v)      hwNotPossible("set_cop0_status")
#define FILE_REGISTER(type, name, number) static type name
#define forget(variable)        ((void)0)
#define set_global_pointer(v)   hwNotPossible("set_global_pointer")
#define IN_T9

#endif

#endif

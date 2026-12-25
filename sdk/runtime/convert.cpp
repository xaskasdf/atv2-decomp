// cc: mwcc-3.0.3-loop8
/* The Metrowerks C++ runtime: conversions and comparisons which call libgcc. */
typedef unsigned long u64;
extern "C" int __cmpdf2(double, double);

/* 0x0034f640 (64 B) */
extern "C" float _f_ulltof(u64 v)
{
    if ((long)v > 0) return (float)(long)v;
    float half = (float)(long)(v >> 1 | v & 1);
    return half + half;
}

/* 0x0034f680 (32 B) */
extern "C" int _d_fne(double a, double b) { return __cmpdf2(a, b) != 0; }

/* 0x0034f6a0 (32 B) */
extern "C" int _d_flt(double a, double b) { return __cmpdf2(a, b) < 0; }

/* 0x0034f6c0 (32 B) */
extern "C" int _d_fgt(double a, double b) { return __cmpdf2(a, b) > 0; }

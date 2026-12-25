// cc: 2.9+2.96 -O2 -G0
/* libscf: the console's settings (language, clock...). On a development machine (T10000) they come from a table that the
   program fills. */
#include "../include/kernel.h"

/* the byte of the second word of the settings */
struct OsdConfig2 {
    u_char format : 4;
    u_char summerTime : 1;
    u_char timeNotation : 1;
    u_char dateNotation : 2;
};

extern struct ScfT10K s_scf; /* 0x00412198 */
extern char s_romName[]; /* 0x004121a0 */

/* 0x00363608 (160 B) */
char *GetRomName(void)
{
    int fd;

    if (s_romName[0] == 0) {
        fd = sceOpen("rom0:ROMVER", 1);
        if (fd == -1)
            scePrintf("Can't open rom0:ROMVER\n");
        if (sceRead(fd, s_romName, 14) == -1)
            scePrintf("Can't read rom error\n");
        sceClose(fd);
    }
    return s_romName;
}

/* 0x003636a8 (64 B) */
int IsT10K(void)
{
    if (s_romName[0] == 0)
        GetRomName();
    return s_romName[4] == 'T';
}

/* 0x003636e8 (96 B) */
int sceScfGetLanguage(void)
{
    struct OsdConfig c;
    int r;

    GetOsdConfigParam(&c);
    if (IsT10K())
        r = s_scf.language;
    else {
        GetOsdConfigParam(&c);
        if (c.version == 0)
            r = c.japanese;
        else {
            r = c.language;
        }
    }
    return r;
}

/* 0x00363748 (32 B) */
void sceScfSetT10kConfig(void *c)
{
    __builtin_memcpy((char *)&s_scf, (char *)c, 8);
}

/* 0x00363768 (64 B) */
int sceScfGetAspect(void)
{
    struct OsdConfig c;

    if (IsT10K())
        return s_scf.aspect;
    GetOsdConfigParam(&c);
    return c.aspect;
}

/* 0x003637a8 (64 B) */
int sceScfGetSpdif(void)
{
    struct OsdConfig c;

    if (IsT10K())
        return s_scf.spdif;
    GetOsdConfigParam(&c);
    return c.spdif;
}

/* 0x003637e8 (80 B) minutes from Greenwich */
int sceScfGetTimeZone(void)
{
    struct OsdConfig c;
    int r;

    if (IsT10K())
        r = s_scf.timeZone;
    else {
        GetOsdConfigParam(&c);
        r = c.timeZone;
        if (c.version == 0)
            r = 540;
    }
    return r;
}

/* 0x00363838 (104 B) */
int sceScfGetDateNotation(void)
{
    struct OsdConfig c;
    struct OsdConfig2 c2;
    int r;

    if (IsT10K())
        r = s_scf.dateNotation;
    else {
        GetOsdConfigParam(&c);
        if (c.version == 0)
            r = 0;
        else {
            GetOsdConfigParam2(&c2, 1, 1);
            r = c2.dateNotation;
        }
    }
    return r;
}

/* 0x003638a0 (104 B) */
int sceScfGetSummerTime(void)
{
    struct OsdConfig c;
    struct OsdConfig2 c2;
    int r;

    if (IsT10K())
        r = s_scf.summerTime;
    else {
        GetOsdConfigParam(&c);
        if (c.version == 0)
            r = 0;
        else {
            GetOsdConfigParam2(&c2, 1, 1);
            r = c2.summerTime;
        }
    }
    return r;
}

/* 0x00363908 (104 B) */
int sceScfGetTimeNotation(void)
{
    struct OsdConfig c;
    struct OsdConfig2 c2;
    int r;

    if (IsT10K())
        r = s_scf.timeNotation;
    else {
        GetOsdConfigParam(&c);
        if (c.version == 0)
            r = 0;
        else {
            GetOsdConfigParam2(&c2, 1, 1);
            r = c2.timeNotation;
        }
    }
    return r;
}

/* 0x00363970 (48 B) */
u_char tobcd(u_char v)
{
    return (u_int)v / 10 * 6 + v;
}

/* 0x003639a0 (32 B) */
u_char frombcd(u_char v)
{
    u_char hi = (v >> 4) * 6;

    return v - hi;
}

/* 0x003639c0 (104 B) */
void frombcd_all(struct Clock *t)
{
    t->year = frombcd(t->year);
    t->month = frombcd(t->month);
    t->day = frombcd(t->day);
    t->hour = frombcd(t->hour);
    t->minute = frombcd(t->minute);
    t->second = frombcd(t->second);
}

/* 0x00363a28 (104 B) */
void tobcd_all(struct Clock *t)
{
    t->year = tobcd(t->year);
    t->month = tobcd(t->month);
    t->day = tobcd(t->day);
    t->hour = tobcd(t->hour);
    t->minute = tobcd(t->minute);
    t->second = tobcd(t->second);
}

/* 0x00363a90 (184 B) */
void adddate(struct Clock *t)
{
    char days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    t->day++;
    if (t->year % 4 == 0)
        days[1] = 29;
    if (t->day > days[t->month - 1]) {
        t->day = 1;
        t->month++;
        if (t->month == 13) {
            if (t->year == 99)
                t->year = 0;
            else
                t->year++;
            t->month = 1;
        }
    }
}

/* 0x00363b48 (168 B) */
void subdate(struct Clock *t)
{
    char days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    t->day--;
    if (t->year % 4 == 0)
        days[1] = 29;
    if (t->day == 0) {
        t->month--;
        if (t->month == 0) {
            if (t->year == 0)
                t->year = 99;
            else
                t->year--;
            t->month = 12;
        }
        t->day = days[t->month - 1];
    }
}

/* 0x00363bf0 (48 B) */
void addhour(struct Clock *t)
{
    t->hour++;
    if (t->hour == 24) {
        t->hour = 0;
        adddate(t);
    }
}

/* 0x00363c20 (40 B) */
void subhour(struct Clock *t)
{
    if (t->hour == 0) {
        t->hour = 23;
        subdate(t);
    } else
        t->hour--;
}

/* 0x00363c48 (140 B) add minutes (or take them) to a clock in BCD */
void AdjustTime(struct Clock *t, int minutes)
{
    int m;

    frombcd_all(t);
    m = t->minute + minutes;
    if (m >= 0) {
        while (m > 60) {
            m -= 60;
            addhour(t);
        }
    } else {
        while (m < 0) {
            m += 60;
            subhour(t);
        }
    }
    t->minute = m;
    tobcd_all(t);
}

/* 0x00363cd8 (8 B) the clock runs on Japanese time */
void sceScfGetGMTfromRTC(struct Clock *t)
{
    AdjustTime(t, -540);
}

/* 0x00363ce0 (72 B) */
void sceScfGetLocalTimefromRTC(struct Clock *t)
{
    int zone, summer;

    zone = sceScfGetTimeZone();
    summer = sceScfGetSummerTime() * 60 - 540;
    AdjustTime(t, zone + summer);
}

// cc: 2.96 -O2 -G0
/* Medius DME library: table of the messages which arrive in fragments. Names are ours: the executable holds none for this file. */
#include "dme.h"

void *RtMalloc(u32 size); /* 0x00396b18 */

enum { ENTRY_FREE, ENTRY_USED = 2 };
#define ENTRY_COUNT 256
#define ENTRY_LIFE 30000        /* ms */

typedef struct {                /* where the fragments come from */
    int connection;
    int client;
    int sequence;
    u8 msgClass;
    u8 msgType;
} FragmentSource;

typedef struct {                /* 44 bytes */
    int state;
    int count;                  /* of the fragments */
    int total;                  /* bytes */
    int received;
    FragmentSource from;
    u32 time;
    void *map;                  /* one byte for each fragment: is it here? */
    void *data;
} Reassembly;

typedef struct {                /* 20 bytes */
    u8 msgClass;
    u8 msgType;
    u16 size;
    u16 count;
    u16 index;
    u8 sequence;
    int total;
    int offset;
} FragmentHeader;

Reassembly g_reassembly[11264 / sizeof(Reassembly)]; /* 0x0050e678 */

int timeGetMs(u32 *time); /* 0x0037ef78 */
void RtFree(void *pointer); /* 0x00396b58 */

/* 0x003a5028 (760 B) finds the entry of a fragment's message, or takes a new one */
int ReassemblyFind(int connection, int client, FragmentHeader *header, Reassembly **found)
{
    u32 i;
    u32 offset;
    int free = -1;
    Reassembly *e;
    FragmentSource *q;

    if (found == 0) return DME_ERR_BAD_ARG;
    *found = 0;
    if (header == 0) return DME_ERR_BAD_ARG;
    if (connection < 0 || connection >= 4 && connection != CLIENT_SERVER) return DME_ERR_BAD_ARG;
    if ((client < -1 || client > 255) && client != CLIENT_SERVER) return DME_ERR_BAD_ARG;
    for (i = 0; i < ENTRY_COUNT; i++) {
        switch (g_reassembly[i].state) {
        case ENTRY_USED:
            /* the offset of the entry's .from is computed by hand here: &g_reassembly[i].from adds in another order */
            offset = i * sizeof(Reassembly) + (u32)&((Reassembly *)0)->from;
            q = (FragmentSource *)((char *)g_reassembly + offset);
            if (connection == q->connection && client == g_reassembly[i].from.client && header->count == g_reassembly[i].count
                && header->total == g_reassembly[i].total && header->sequence == (u8)g_reassembly[i].from.sequence) {
                if (header->msgClass == q->msgClass) {
                    if (header->msgType == q->msgType) *found = &g_reassembly[i];
                }
            }
            break;
        case ENTRY_FREE:
            if (free == -1) free = i;
            break;
        default:
            if (g_reassembly[i].data != 0) {
                RtFree(&g_reassembly[i].data);
                g_reassembly[i].data = 0;
            }
            if (g_reassembly[i].map != 0) {
                RtFree(&g_reassembly[i].map);
                g_reassembly[i].map = 0;
            }
            g_reassembly[i].state = ENTRY_FREE;
            if (free == -1) free = i;
            break;
        }
    }
    if (*found == 0) {
        if (free != -1) {
            e = &g_reassembly[free];
            e->state = ENTRY_USED;
            e->count = header->count;
            e->total = header->total;
            e->received = 0;
            e->from.connection = connection;
            e->from.client = client;
            e->from.sequence = header->sequence;
            e->from.msgClass = header->msgClass;
            e->from.msgType = header->msgType;
            e->data = RtMalloc(header->total);
            e->map = RtMalloc(header->count);
            if (e->data == 0 || e->map == 0) {
                if (e->data != 0) {
                    RtFree(&e->data);
                    e->data = 0;
                }
                if (e->map != 0) {
                    RtFree(&e->map);
                    e->map = 0;
                }
                e->state = ENTRY_FREE;
                return DME_ERR_NO_MEMORY;
            }
            *found = e;
        } else {
            return DME_ERR_TABLE_FULL;
        }
    }
    return 0;
}

/* 0x003a5320 (240 B) frees the entries which are too old */
int ReassemblyUpdate(void)
{
    u32 now;
    u32 i;

    timeGetMs(&now);
    for (i = 0; i < ENTRY_COUNT; i++) {
        if (g_reassembly[i].state == ENTRY_USED) {
            if (now - g_reassembly[i].time > ENTRY_LIFE) {
                if (g_reassembly[i].data != 0) {
                    RtFree(&g_reassembly[i].data);
                    g_reassembly[i].data = 0;
                }
                if (g_reassembly[i].map != 0) {
                    RtFree(&g_reassembly[i].map);
                    g_reassembly[i].map = 0;
                }
                g_reassembly[i].state = ENTRY_FREE;
            }
        }
    }
    return 0;
}

/* 0x003a5410 (48 B) */
int ReassemblyClear(void)
{
    memset(g_reassembly, 0, ENTRY_COUNT * sizeof(Reassembly));
    return 0;
}

// cc: 2.96 -O2 -G0
/* Medius client library 1.41.0022: message IDs. An object of its own: its only string is not aligned as those which follow. */
#include "medius.h"

int sprintf(char *, const char *, ...); /* 0x0036f400 */

/* 0x003abdf0 (40 B) makes sure that a text in a message ends */
int MediusTerminateString(char *text, int size)
{
    if (text == 0) return -99;
    if (size > 0) text[size - 1] = 0;
    else text[0] = 0;
    return 0;
}

/* 0x003abe18 (48 B) */
int MakeMessageID(const char *name, int number, int unused, char *id)
{
    sprintf(id, "%s.%d", name, number);
    return 0;
}

/* 0x003abe48 (176 B) the opposite: name, and the number in two parts */
int ParseMessageID(char *id, char *name, unsigned int *high, unsigned int *low)
{
    char *p = id;
    int length = 0;
    unsigned int number;

    while (*p != '.') {
        p++;
        length++;
    }
    if (*p == '.') p++;
    strncpy(name, id, length - 1);
    number = atoi(p);
    *high = (number >> 7) & 0x1ff;
    *low = number & 0x7f;
    return 0;
}

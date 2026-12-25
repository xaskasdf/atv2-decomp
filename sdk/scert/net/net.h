/* Results of the lower layers of the network library: sockets (net.c), the device under them (dev.c), clock, rings, memory, traffic.
   The types are in net.h and inet.h. Names are ours, from what the code does. */
#ifndef SDK_SCERT_NET_NET_H
#define SDK_SCERT_NET_NET_H
#include "../inc/net.h"
#include "../inc/inet.h"
#include "../inc/libc.h"

enum {
    SOCK_OK = 0, SOCK_ERR_FAILED = 1, SOCK_ERR_ARG = 2, SOCK_ERR_KIND = 3,
    SOCK_ERR_STATE = 4,                 /* started already, or not started */
    SOCK_ERR_NOT_INIT = 5, SOCK_ERR_MEMORY = 9, SOCK_ERR_NULL = 10, SOCK_ERR_NOT_OPEN = 11,
    SOCK_ERR_WRONG_KIND = 12,           /* this call is for another kind of socket */
    SOCK_ERR_CLOSED = 13                /* by the other side */
};
enum { SOCK_STREAM = 0, SOCK_DATAGRAM = 1, SOCK_LISTEN = 2, SOCK_SHORT = 3 };      /* NetType.kind; SOCK_SHORT: messages of two bytes */
enum { TIME_OK = 0, TIME_ERR_FAILED = 1, TIME_ERR_ARG = 2, TIME_ERR_TOO_LONG = 3 };
enum { RING_OK = 0, RING_ERR_COUNT = 1, RING_ERR_ARG = 2, RING_ERR_MEMORY = 3, RING_ERR_NO_SCRATCH = 4 };   /* COUNT: not so many bytes, or no room */
enum { MEM_OK = 0, MEM_ERR = 1 };
enum { BUF_OK = 0, BUF_ERR_FAILED = 1, BUF_ERR_ARG = 2, BUF_ERR_MEMORY = 3, BUF_ERR_DMA = 4 };

#define HEADER_SIZE 64                  /* of an InetBuffer and of each InetPacket: one cache line */
#define DATA_SIZE 4096                  /* after the header of an InetBuffer */
#endif

//
// Doom Chosen: the network module of the web version (MIT license, see chosen/LICENSE).
//
// Browsers can't send UDP. In the web build this file replaces nw_sdl.c (SDL3_net): datagrams go to the
// in-page virtual UDP of chosen/webnet.cpp, where the relay tunnel (chosen/netrelay.cpp, a WebSocket)
// picks them up. Every address is 127.0.0.1; only the port counts. No LAN search and no master server
// in a browser: online lobbies only.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "chosen/webnet.h"
#include "doomtype.h"
#include "i_printf.h"
#include "i_system.h"
#include "m_argv.h"
#include "m_misc.h"
#include "nw_defs.h"
#include "nw_packet.h"
#include "nw_sdl.h"
#include "z_zone.h"

#define DEFAULT_PORT 2342

typedef struct
{
    nw_addr_t nw_addr;
    uint16_t port;
} webaddr_t;

static int port = DEFAULT_PORT;
static int sock = -1, query_sock = -1;
static webaddr_t **table;
static int table_size;

static nw_addr_t *FindAddress(uint16_t p, nw_module_t *module)
{
    int empty = -1;

    for (int i = 0; i < table_size; ++i)
    {
        if (table[i] && table[i]->port == p && table[i]->nw_addr.module == module)
        {
            return &table[i]->nw_addr;
        }
        if (empty < 0 && !table[i])
        {
            empty = i;
        }
    }
    if (empty < 0)
    {
        int n = table_size ? table_size * 2 : 16;
        webaddr_t **t = Z_Malloc(sizeof(*t) * n, PU_STATIC, 0);
        memset(t, 0, sizeof(*t) * n);
        if (table)
        {
            memcpy(t, table, sizeof(*t) * table_size);
            Z_Free(table);
        }
        empty = table_size;
        table = t;
        table_size = n;
    }
    webaddr_t *e = Z_Malloc(sizeof(*e), PU_STATIC, 0);
    e->port = p;
    e->nw_addr.refcount = 0;
    e->nw_addr.handle = e;
    e->nw_addr.module = module;
    table[empty] = e;
    return &e->nw_addr;
}

static void FreeAddress(nw_addr_t *addr)
{
    for (int i = 0; i < table_size; ++i)
    {
        if (table[i] && &table[i]->nw_addr == addr)
        {
            Z_Free(table[i]);
            table[i] = NULL;
            return;
        }
    }
}

static boolean Open(int *s, uint16_t bind_port)
{
    if (*s >= 0)
    {
        return true;
    }
    *s = vnet_socket();
    if (*s < 0 || vnet_bind(*s, bind_port) != 0)
    {
        if (*s >= 0)
        {
            vnet_close(*s);
        }
        *s = -1;
        return false;
    }
    return true;
}

static void SendOn(int s, nw_addr_t *addr, nw_packet_t *packet)
{
    if (s >= 0)
    {
        vnet_sendto(s, ((webaddr_t *)addr->handle)->port, packet->data, packet->len);
    }
}

static boolean RecvOn(int s, nw_module_t *module, nw_addr_t **addr, nw_packet_t **packet)
{
    static byte buf[4096];
    uint16_t from = 0;
    int n;

    if (s < 0 || (n = vnet_recvfrom(s, &from, buf, sizeof(buf))) <= 0)
    {
        return false;
    }
    *packet = NW_NewPacket(n);
    memcpy((*packet)->data, buf, n);
    (*packet)->len = n;
    *addr = FindAddress(from, module);
    return true;
}

static void ArgPort(void)
{
    int p = M_CheckParmWithArgs("-port", 1);
    if (p > 0)
    {
        port = M_ParmArgToInt(p);
    }
}

static boolean InitClient(void)
{
    ArgPort();
    if (!Open(&sock, 0))
    {
        I_Error("Unable to open a socket");
    }
    return true;
}

static boolean InitServer(void)
{
    ArgPort();
    if (!Open(&sock, (uint16_t)port))
    {
        I_Error("Unable to bind to port %i", port);
    }
    return true;
}

static void SendPacket(nw_addr_t *addr, nw_packet_t *packet)
{
    SendOn(sock, addr, packet);
}

static boolean RecvPacket(nw_addr_t **addr, nw_packet_t **packet)
{
    return RecvOn(sock, &nw_sdl_module, addr, packet);
}

static void AddrToString(nw_addr_t *addr, char *buffer, int buffer_len)
{
    M_snprintf(buffer, buffer_len, "127.0.0.1:%i", ((webaddr_t *)addr->handle)->port);
}

// "host:port" or "host": only the port counts in a browser
static nw_addr_t *ResolveFor(nw_module_t *module, const char *address)
{
    const char *colon = address ? strrchr(address, ':') : NULL;
    int p = colon ? atoi(colon + 1) : DEFAULT_PORT;
    return FindAddress((uint16_t)(p > 0 ? p : DEFAULT_PORT), module);
}

static nw_addr_t *ResolveAddress(const char *address)
{
    return ResolveFor(&nw_sdl_module, address);
}

static void Shutdown(void)
{
    if (sock >= 0)
    {
        vnet_close(sock);
        sock = -1;
    }
}

int NW_SDL_Port(void)
{
    return port;
}

void NW_ResetSocket(void)
{
    Shutdown();
}

static boolean QueryInit(void)
{
    return Open(&query_sock, 0);
}

static void QueryShutdown(void)
{
    if (query_sock >= 0)
    {
        vnet_close(query_sock);
        query_sock = -1;
    }
}

static void QuerySend(nw_addr_t *addr, nw_packet_t *packet)
{
    SendOn(query_sock, addr, packet);
}

static boolean QueryRecv(nw_addr_t **addr, nw_packet_t **packet)
{
    return RecvOn(query_sock, &nw_sdl_query_module, addr, packet);
}

static nw_addr_t *QueryResolve(const char *address)
{
    return ResolveFor(&nw_sdl_query_module, address);
}

nw_module_t nw_sdl_module =
{
    InitClient,
    InitServer,
    SendPacket,
    RecvPacket,
    AddrToString,
    FreeAddress,
    ResolveAddress,
    Shutdown,
};

nw_module_t nw_sdl_query_module =
{
    QueryInit,
    QueryInit,
    QuerySend,
    QueryRecv,
    AddrToString,
    FreeAddress,
    QueryResolve,
    QueryShutdown,
};

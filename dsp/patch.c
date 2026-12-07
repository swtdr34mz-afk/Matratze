/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* The cables as the engine uses them: the jacks a cable, a mult or a splitter joins are one net (a passive
 * connection, as with real cables and mults); an input in a net gets the sum of the outputs in it. */
#include "jacks.h"
#include <string.h>

#define MZ_JINFO(e, id, label, dir, scope) { id, label, dir, scope },
const mz_jack_info mz_jacks[MZ_NJACK] = { MZ_JACKS(MZ_JINFO) };
#undef MZ_JINFO

int mz_jack_find(const char *id)
{
    for (int i = 0; i < MZ_NJACK; i++)
        if (strcmp(mz_jacks[i].id, id) == 0)
            return i;
    return -1;
}

static int root(short *par, int x)
{
    while (par[x] != x) {
        par[x] = par[par[x]];
        x = par[x];
    }
    return x;
}
static void join(short *par, int a, int b)
{
    a = root(par, a);
    b = root(par, b);
    if (a != b)
        par[a] = (short)b;
}

void mz_patch_build(mz_patch *p, const mz_cable *cables, int ncables)
{
    short par[MZ_NNODE];
    unsigned char plugged[MZ_NNODE];
    memset(p, 0, sizeof(*p));
    memset(plugged, 0, sizeof(plugged));
    for (int i = 0; i < MZ_NNODE; i++)
        par[i] = (short)i;
    /* the mults: their four jacks are wired together */
    for (int k = 1; k < 4; k++) {
        join(par, J_MULT1_A, J_MULT1_A + k);
        join(par, J_MULT2_A, J_MULT2_A + k);
    }
    /* a splitter's seven jacks too */
    for (int h = 0; h < MZ_MAXHUB; h++)
        for (int k = 1; k < MZ_HUBJACKS; k++)
            join(par, mz_hub_node(h, 0), mz_hub_node(h, k));
    for (int i = 0; i < ncables; i++) {
        int a = cables[i].a, b = cables[i].b;
        if (a < 0 || b < 0 || a >= MZ_NNODE || b >= MZ_NNODE || a == b)
            continue;
        plugged[a] = plugged[b] = 1;
        join(par, a, b);
    }
    for (int in = 0; in < MZ_NJACK; in++) {
        if (mz_jacks[in].dir != 'I' || !plugged[in])
            continue;
        p->patched[in] = 1;
        int r = root(par, in);
        for (int o = 0; o < MZ_NJACK && p->nsrc[in] < MZ_MAXSRC; o++)
            if (mz_jacks[o].dir == 'O' && plugged[o] && root(par, o) == r)
                p->src[in][p->nsrc[in]++] = (short)o;
    }
}

#include "net.h"
#include <stddef.h>

static bool number(const char **s, int max, int *out)
{
    const char *p=*s;
    int x=0;
    while (*p>='0' && *p<='9') {
        x=x*10+(*p++-'0');
        if (x>max || p-*s>3) return false;
    }
    if (p==*s) return false;
    *s=p;
    *out=x;
    return true;
}

static bool address(const char **s, uint32_t *ip)
{
    uint32_t x=0;
    for (int i=0;i<4;i++) {
        int octet;
        if (i && *(*s)++!='.') return false;
        if (!number(s,255,&octet)) return false;
        x=(x<<8)|octet;
    }
    *ip=x;
    return true;
}

bool parse_ip(const char *s, uint32_t *out)
{
    return address(&s,out) && !*s;
}

bool parse_prefix(const char *s, Prefix *out)
{
    return address(&s,&out->ip) && *s++=='/' && number(&s,32,&out->bits) && !*s;
}

uint32_t mask(int bits) { return bits ? UINT32_MAX<<(32-bits) : 0; }

Prefix covering(uint32_t a, uint32_t b)
{
    int bits=32;
    for (uint32_t diff=a^b;diff;diff>>=1) bits--;
    return (Prefix){a&mask(bits),bits};
}

int longest(uint32_t ip, const Route *routes, int count)
{
    int best=-1;
    for (int i=0;i<count;i++) {
        Prefix p=routes[i].prefix;
        if (!((ip^p.ip)&mask(p.bits)) &&
            (best<0 || p.bits>routes[best].prefix.bits)) best=i;
    }
    return best;
}

void empty(Graph *g, int n)
{
    g->n=n;
    for (int a=0;a<n;a++)
        for (int b=0;b<n;b++) g->w[a][b]=a==b ? 0 : INF;
}

void link_cost(Graph *g, int a, int b, int w) { g->w[a][b]=g->w[b][a]=w; }

static int minimum(int n, unsigned used, const int *d)
{
    int v=-1;
    for (int i=0;i<n;i++)
        if (!(used&(1u<<i)) && d[i]<INF && (v<0 || d[i]<d[v])) v=i;
    return v;
}

int dijkstra(const Graph *g, int src, Step out[N])
{
    Step s={0};
    for (int i=0;i<g->n;i++) {
        s.dist[i]=i==src ? 0 : INF;
        s.prev[i]=s.hop[i]=-1;
    }
    int count=0;
    while ((s.picked=minimum(g->n,s.settled,s.dist))>=0) {
        int u=s.picked;
        s.settled|=1u<<u;
        for (int v=0;v<g->n;v++) {
            int alt=s.dist[u]+g->w[u][v];
            if (alt<s.dist[v]) {
                s.dist[v]=alt;
                s.prev[v]=u;
                s.hop[v]=u==src ? v : s.hop[u];
            }
        }
        out[count++]=s;
    }
    return count;
}

int via(const Graph *g, const Round *r, int s, int k, int t)
{
    int sum=g->w[s][k]+r->d[k][t];
    return k==s || sum>=INF ? INF : sum;
}

int vectors(const Graph *g, Round out[N])
{
    for (int s=0;s<g->n;s++) for (int t=0;t<g->n;t++) {
        int w=g->w[s][t];
        out[0].d[s][t]=w;
        out[0].hop[s][t]=w && w<INF ? t : -1;
    }
    // Round zero knows one edge. One extra exchange confirms convergence
    // and resolves tied hops using the final advertised distances.
    for (int i=1;i<g->n;i++) {
        bool changed=false;
        for (int s=0;s<g->n;s++) for (int t=0;t<g->n;t++) {
            int best=s==t ? 0 : INF, hop=-1;
            for (int k=0;k<g->n;k++) {
                int cost=via(g,&out[i-1],s,k,t);
                if (cost<best) { best=cost; hop=k; }
            }
            out[i].d[s][t]=best;
            out[i].hop[s][t]=hop;
            changed |= best!=out[i-1].d[s][t];
        }
        if (!changed) return i+1;
    }
    return g->n;
}

const char *tree(int n, int src, const int d[N], const int p[N], Graph *g)
{
    empty(g,n);
    if (d[src]!=0 || p[src]!=-1) return "Source needs 0 and no parent";
    for (int v=0;v<n;v++) {
        if (v==src) continue;
        if (d[v]==INF && p[v]==-1) continue;
        int u=p[v];
        if (u<0 || u>=n || d[v]>=INF || d[u]>=d[v])
            return "Need a reachable, closer parent";
        // Strict descent to the sole root excludes cycles.
        if (d[v]-d[u]>MAX_LINK) return "Parent edge exceeds 9999";
        link_cost(g,u,v,d[v]-d[u]);
    }
    return NULL;
}

const char *metric_graph(const Graph *m, Graph *g)
{
    empty(g,m->n);
    for (int a=0;a<m->n;a++) {
        if (m->w[a][a]) return "Self distance must be zero";
        for (int b=a+1;b<m->n;b++) {
            int d=m->w[a][b];
            if (d!=m->w[b][a] || d<=0) return "Need symmetric positive costs";
            bool needed=d<INF;
            for (int k=0;k<m->n;k++) if (k!=a && k!=b) {
                int detour=m->w[a][k]+m->w[k][b];
                if (detour<d) return "Shorter detour contradicts table";
                if (detour==d) needed=false;
            }
            // Positive costs let every omitted pair split into shorter pairs.
            if (needed && d>MAX_LINK) return "Required link exceeds 9999";
            if (needed) link_cost(g,a,b,d);
        }
    }
    return NULL;
}

const char *trace_graph(int n, int src, int changes[N][N], int rows,
                        Graph *g, int *next, int d[N])
{
    empty(g,n);
    unsigned used=0;
    for (int v=0;v<n;v++) d[v]=v==src ? 0 : INF;
    *next=src;
    for (int i=0;i<rows;i++) {
        int u=*next;
        if (u<0) return "No further reachable node";
        used|=1u<<u;
        for (int v=0;v<n;v++) {
            int x=changes[i][v];
            if (x==INF) continue;
            if ((used&(1u<<v)) || x>=d[v] || x<=d[u])
                return "Enter only strict improvements";
            if (x-d[u]>MAX_LINK) return "Implied link exceeds 9999";
            link_cost(g,u,v,x-d[u]);
            d[v]=x;
        }
        *next=minimum(n,used,d);
    }
    return NULL;
}

static bool fits_columns(const Graph *g, int src, int costs[N][N])
{
    Step t[N];
    for (int k=0;k<g->n;k++) if (g->w[src][k]<INF && k!=src) {
        int last=dijkstra(g,k,t)-1;
        for (int v=0;v<g->n;v++) if (v!=src) {
            int x=g->w[src][k]+t[last].dist[v];
            if ((x>=INF ? INF : x)!=costs[k][v]) return false;
        }
    }
    return true;
}

const char *via_graph(int n, int src, int costs[N][N], Graph *g)
{
    empty(g,n);
    // Via k to k is exactly the local link. Differences within a column
    // cancel that link and lower-bound every other edge by triangle inequality.
    for (int k=0;k<n;k++) if (k!=src) {
        int w=costs[k][k];
        if (w==INF) {
            for (int v=0;v<n;v++) if (v!=src && costs[k][v]!=INF)
                return "Missing via cost to neighbor itself";
        } else {
            if (w<1 || w>MAX_LINK) return "Invalid direct cost to neighbor";
            link_cost(g,src,k,w);
        }
    }
    // Use every admissible edge at its lower bound. If any witness exists,
    // all its shortest paths remain available and none can become shorter
    // than the prescribed columns (each difference telescopes along a path).
    for (int a=0;a<n;a++) for (int b=a+1;b<n;b++) if (a!=src && b!=src) {
        int lower=1;
        for (int k=0;k<n;k++) if (k!=src && costs[k][k]!=INF) {
            int x=costs[k][a],y=costs[k][b];
            if ((x==INF)!=(y==INF)) { lower=INF; break; }
            int diff=x>y ? x-y : y-x;
            if (diff>lower) lower=diff;
        }
        if (lower<=MAX_LINK) link_cost(g,a,b,lower);
    }
    if (!fits_columns(g,src,costs)) return "Inconsistent stable via costs";
    // Strip speculative edges whenever all supplied columns still replay.
    for (int a=0;a<n;a++) for (int b=a+1;b<n;b++)
        if (a!=src && b!=src && g->w[a][b]!=INF) {
            int w=g->w[a][b];
            link_cost(g,a,b,INF);
            if (!fits_columns(g,src,costs)) link_cost(g,a,b,w);
        }
    return NULL;
}

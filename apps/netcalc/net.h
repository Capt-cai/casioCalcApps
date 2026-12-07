#ifndef NET_H
#define NET_H
#include <stdbool.h>
#include <stdint.h>

enum { N=8, MAX_LINK=9999, MAX_DIST=(N-1)*MAX_LINK, INF=1000000, ROUTES=24 };
typedef struct { uint32_t ip; int bits; } Prefix;
typedef struct { Prefix prefix; int port; } Route;
bool parse_ip(const char *s, uint32_t *out);
bool parse_prefix(const char *s, Prefix *out);
uint32_t mask(int bits);
Prefix covering(uint32_t a, uint32_t b);
int longest(uint32_t ip, const Route *routes, int count);

typedef struct { int n, w[N][N]; } Graph;
typedef struct { int picked, dist[N], prev[N], hop[N]; unsigned settled; } Step;
typedef struct { int d[N][N], hop[N][N]; } Round;
void empty(Graph *g, int n);
void link_cost(Graph *g, int a, int b, int w);
int dijkstra(const Graph *g, int src, Step out[N]);
int vectors(const Graph *g, Round out[N]);
int via(const Graph *g, const Round *advertised, int src, int neighbor, int dst);
// Inverses return NULL on success. Only use the output on success.
const char *tree(int n, int src, const int dist[N], const int prev[N], Graph *g);
const char *metric_graph(const Graph *table, Graph *g);
// Each row records only strict improvements after settling its minimum.
// INF means no change. A successful prefix also identifies the next vertex.
const char *trace_graph(int n, int src, int changes[N][N], int rows,
                        Graph *g, int *next, int dist[N]);
// Stable via[k][v] at one router. An all-INF column means no such neighbor.
// The source destination is omitted. Other cells include the first link cost.
const char *via_graph(int n, int src, int costs[N][N], Graph *g);
#endif

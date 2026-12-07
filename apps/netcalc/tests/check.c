#include "../net.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void ip_tests(void)
{
    uint32_t a,b;
    Prefix p;
    assert(parse_ip("192.168.1.255",&a) && a==0xc0a801ff);
    assert(parse_ip("192.168.2.0",&b));
    p=covering(a,b);
    assert(p.bits==22 && p.ip==0xc0a80000);
    assert(covering(a,a).bits==32 && covering(0,UINT32_MAX).bits==0);
    assert(!parse_ip("256.0.0.0",&a) && !parse_ip("1..2.3",&a));
    assert(!parse_prefix("1.2.3.4/33",&p) && !parse_prefix("1.2.3/4",&p));
    assert(!parse_prefix("1.2.3.4/",&p) && !parse_prefix("1.2.3.4/1x",&p));
    assert(parse_prefix("255.255.255.255/32",&p));
    Route r[33];
    for (int i=0;i<=32;i++) {
        r[i]=(Route){{UINT32_MAX,i},i};
        assert(mask(i)==(uint32_t)(0xffffffffULL<<(32-i)));
        assert(longest(UINT32_MAX,r,i+1)==i);
    }
    assert(longest(0,r,33)==0 && longest(0,r+1,32)==-1);
    r[32]=r[31];
    assert(longest(UINT32_MAX,r,33)==31);
}

static void invalid(void)
{
    Graph m,g;
    empty(&m,3);
    link_cost(&m,0,1,2);
    link_cost(&m,1,2,3);
    assert(metric_graph(&m,&g));
    link_cost(&m,0,2,6);
    assert(metric_graph(&m,&g));
    link_cost(&m,0,2,5);
    assert(!metric_graph(&m,&g) && g.w[0][2]==INF);
    m.w[0][2]=4;
    assert(metric_graph(&m,&g));
    int d[N]={0,2,3},p[N]={-1,2,1},next,changes[N][N]={{INF,1,2},{INF,INF,2}};
    int columns[N][N]={{0},{INF,2,3},{INF,INF,INF}};
    assert(!via_graph(3,0,columns,&g) && g.w[1][2]==1);
    columns[1][2]=1;
    assert(via_graph(3,0,columns,&g));
    columns[1][1]=INF;
    assert(via_graph(3,0,columns,&g));
    assert(tree(3,0,d,p,&g));
    assert(trace_graph(3,0,changes,2,&g,&next,d));
}

static void check(Graph g)
{
    int n=g.n;
    Graph m=g,h;
    for (int k=0;k<n;k++) for (int a=0;a<n;a++) for (int b=0;b<n;b++)
        if (m.w[a][k]+m.w[k][b]<m.w[a][b]) m.w[a][b]=m.w[a][k]+m.w[k][b];
    Round r[N];
    int last=vectors(&g,r)-1;
    assert(!metric_graph(&m,&h));
    for (int s=0;s<n;s++) {
        Step t[N],replay[N];
        int len=dijkstra(&g,s,t),changes[N][N],next,d[N];
        int end=dijkstra(&h,s,replay)-1;
        Graph inferred;
        int columns[N][N];
        for (int k=0;k<n;k++) for (int v=0;v<n;v++)
            columns[k][v]=via(&g,&r[last],s,k,v);
        assert(!via_graph(n,s,columns,&inferred));
        Round replay_dv[N];
        int stable=vectors(&inferred,replay_dv)-1;
        for (int k=0;k<n;k++) for (int v=0;v<n;v++)
            assert(via(&inferred,&replay_dv[stable],s,k,v)==columns[k][v]);
        assert(!tree(n,s,t[len-1].dist,t[len-1].prev,&inferred));
        assert(dijkstra(&inferred,s,replay)==len);
        for (int v=0;v<n;v++) {
            int expected=m.w[s][v],hop=r[last].hop[s][v];
            assert(t[len-1].dist[v]==expected && r[last].d[s][v]==expected);
            assert(replay[len-1].dist[v]==expected && replay[len-1].prev[v]==t[len-1].prev[v]);
            if (v==s || expected==INF) assert(hop==-1);
            else {
                assert(hop>=0 && g.w[s][hop]+m.w[hop][v]==expected);
                int first=t[len-1].hop[v];
                assert(first>=0 && g.w[s][first]+m.w[first][v]==expected);
            }
            for (int i=0;i<len;i++)
                changes[i][v]=(v!=s && (!i || t[i].dist[v]<t[i-1].dist[v])) ? t[i].dist[v] : INF;
        }
        dijkstra(&h,s,replay);
        for (int v=0;v<n;v++) assert(replay[end].dist[v]==m.w[s][v]);
        assert(!trace_graph(n,s,changes,len,&inferred,&next,d) && next==-1);
        assert(dijkstra(&inferred,s,replay)==len);
        for (int i=0;i<len;i++) for (int v=0;v<n;v++) {
            assert(replay[i].picked==t[i].picked && replay[i].dist[v]==t[i].dist[v]);
            assert(replay[i].prev[v]==t[i].prev[v]);
        }
    }
}

int main(void)
{
    ip_tests();
    invalid();
    Graph g;
    for (int code=0;code<4096;code++) {
        empty(&g,4);
        int x=code;
        for (int a=0;a<4;a++) for (int b=0;b<a;b++,x/=4)
            if (x%4) link_cost(&g,a,b,x%4);
        check(g);
    }
    srand(21);
    for (int i=0;i<1000;i++) {
        empty(&g,2+rand()%7);
        for (int a=0;a<g.n;a++) for (int b=0;b<a;b++)
            if (rand()%2) link_cost(&g,a,b,1+rand()%MAX_LINK);
        check(g);
    }
    empty(&g,N);
    for (int i=1;i<N;i++) link_cost(&g,i-1,i,MAX_LINK);
    check(g);
    Round r[N];
    assert(vectors(&g,r)==N && r[N-1].d[0][7]==MAX_DIST);
    assert(r[1].d[0][2]==19998 && r[1].d[0][3]==INF);
    puts("PASS IPv4, invalid tables, 5097 graphs and inverse replay");
}

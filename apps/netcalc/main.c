#include "net.h"
#include <gint/display.h>
#include <gint/keyboard.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAVY C_RGB(2,7,12)
#define TEAL C_RGB(0,13,13)
#define LIGHT C_RGB(26,30,30)
#define MUTED C_RGB(9,12,15)
#define RED C_RGB(23,5,3)
#define NODE(i) ((i)<0 ? '-' : 'A'+(i))
#define Y(i) (49+18*(i))

static int digit(int k)
{
    const int keys[]={KEY_0,KEY_1,KEY_2,KEY_3,KEY_4,KEY_5,KEY_6,KEY_7,KEY_8,KEY_9};
    for (int i=0;i<10;i++) if (k==keys[i]) return i;
    return -1;
}

static void screen(const char *title)
{
    dclear(C_WHITE);
    drect(0,0,395,23,NAVY);
    dtext(9,5,C_WHITE,title);
}

static int read_key(const char *hint)
{
    drect(0,201,395,223,NAVY);
    dtext(6,206,C_WHITE,hint);
    dupdate();
    return getkey().key;
}

static void notice(const char *message)
{
    screen("Check input");
    dtext(9,80,RED,message);
    read_key("Any key   Return to edit");
}

static void highlight(int y)
{
    drect(3,y-2,392,y+14,LIGHT);
    drect(3,y-2,6,y+14,TEAL);
}

static int move(int k,int i,int n)
{
    if (k==KEY_UP) return (i+n-1)%n;
    if (k==KEY_DOWN) return (i+1)%n;
    return i;
}

static int menu(const char *title,const char **items,int n,int *sel)
{
    for (;;) {
        screen(title);
        for (int i=0;i<n;i++) {
            int y=44+i*33;
            if (i==*sel) highlight(y);
            dprint(14,y,NAVY,"%d   %s",i+1,items[i]);
        }
        int k=read_key("Number / EXE   Open          EXIT   Back");
        *sel=move(k,*sel,n);
        if (k==KEY_EXIT) return 0;
        if (digit(k)>0 && digit(k)<=n) { *sel=digit(k)-1; return *sel+1; }
        if (k==KEY_EXE) return *sel+1;
    }
}

// First typed character replaces the suggestion. DEL edits it in place.
static bool input(const char *title,const char *hint,char buf[32],bool ip)
{
    bool fresh=true;
    for (;;) {
        screen(title);
        dtext(9,48,MUTED,hint);
        highlight(87);
        dprint(12,87,NAVY,"%s_",buf);
        dtext(9,130,MUTED,"Type to replace    DEL erase    AC clear");
        if (ip) dtext(9,154,MUTED,"Use decimal point and division for /");
        int k=read_key("EXE   Save                   EXIT   Cancel");
        int len=strlen(buf);
        if (k==KEY_EXIT) return false;
        if (k==KEY_EXE) return true;
        if (k==KEY_DEL || k==KEY_ACON) {
            buf[k==KEY_DEL && len ? len-1 : 0]=0;
            fresh=false;
        }
        int c=digit(k)>=0 ? '0'+digit(k) : ip && k==KEY_DOT ? '.' : ip && k==KEY_DIV ? '/' : 0;
        if (c) {
            if (fresh) len=0;
            fresh=false;
            if (len<(ip ? 19 : 8)) { buf[len]=c; buf[len+1]=0; }
            else notice("Input too long");
        }
    }
}

static bool value(const char *title,int low,int high,int *v)
{
    char buf[32],hint[64];
    sprintf(buf,"%d",*v);
    sprintf(hint,"Whole number   %d to %d",low,high);
    while (input(title,hint,buf,false)) {
        long x=strtol(buf,NULL,10);
        if (*buf && x>=low && x<=high) { *v=x; return true; }
        notice("Number outside the displayed range");
    }
    return false;
}

static void dotted(char *buf,uint32_t x)
{
    sprintf(buf,"%d.%d.%d.%d",(int)(x>>24),(int)(x>>16&255),(int)(x>>8&255),(int)(x&255));
}

static void cidr(char *buf,Prefix p)
{
    dotted(buf,p.ip);
    sprintf(buf+strlen(buf),"/%d",p.bits);
}

static bool ask_ip(const char *title,uint32_t *ip)
{
    char buf[32];
    dotted(buf,*ip);
    while (input(title,"IPv4   e.g. 192.168.1.42",buf,true)) {
        uint32_t tmp;
        if (parse_ip(buf,&tmp)) { *ip=tmp; return true; }
        notice("Need four octets from 0 to 255");
    }
    return false;
}

static bool ask_prefix(Prefix *p)
{
    char buf[32];
    cidr(buf,*p);
    while (input("IPv4 prefix","Address / length   e.g. 10.1.2.3/24",buf,true)) {
        Prefix tmp;
        if (parse_prefix(buf,&tmp)) { *p=tmp; return true; }
        notice("Need IPv4 and /0 to /32");
    }
    return false;
}

static void ip_line(int row,const char *label,uint32_t ip)
{
    char buf[32];
    dotted(buf,ip);
    dtext(10,Y(row),MUTED,label);
    dtext(151,Y(row),NAVY,buf);
}

static void subnet(Prefix p)
{
    uint32_t m=mask(p.bits),lo=p.ip&m,hi=lo|~m;
    bool ordinary=p.bits<31;
    char buf[32];
    cidr(buf,(Prefix){lo,p.bits});
    screen("IPv4   /   Subnet");
    dprint(10,29,TEAL,"Network   %s",buf);
    ip_line(0,"Mask",m);
    ip_line(1,"Wildcard",~m);
    ip_line(2,"Last address",hi);
    ip_line(3,"First usable",lo+ordinary);
    ip_line(4,"Last usable",hi-ordinary);
    // /0 is one larger than UINT32_MAX. Avoid 64-bit printf on target.
    if (p.bits) sprintf(buf,"%lu",(unsigned long)(hi-lo+1));
    else strcpy(buf,"4294967296");
    dprint(10,Y(5),NAVY,"Addresses       %s",buf);
    dprint(10,Y(6),NAVY,"Usable          %lu",(unsigned long)(ordinary ? hi-lo-1 : hi-lo+1));
    dtext(10,Y(7),TEAL,ordinary ? "Last address is broadcast" :
        p.bits==31 ? "Point-to-point   /31" : "Single host   /32");
    read_key("Any key   Back");
}

static void lookup(void)
{
    static Route routes[ROUTES]={{{0,0},0},{{0x0a000000,8},1},{{0x0a010000,16},2}};
    static int count=3,sel;
    static uint32_t ip=0x0a010203;
    for (;;) {
        char buf[32];
        dotted(buf,ip);
        screen("Longest prefix   /   First row wins ties");
        dprint(9,29,NAVY,"Destination   %s",buf);
        int best=longest(ip,routes,count),start=sel>=6 ? sel-5 : 0;
        if (!count) dtext(9,Y(0),MUTED,"No routes. F2 adds a prefix.");
        for (int i=start;i<count && i<start+6;i++) {
            int y=Y(i-start);
            if (i==sel) highlight(y);
            cidr(buf,routes[i].prefix);
            dprint(10,y,NAVY,"%d",i+1);
            dtext(45,y,NAVY,buf);
            dprint(250,y,NAVY,"IF %d",routes[i].port);
            if (!((ip^routes[i].prefix.ip)&mask(routes[i].prefix.bits)))
                dtext(345,y,TEAL,i==best ? "BEST" : "yes");
        }
        if (best<0) dtext(9,Y(6),RED,"No matching route");
        else {
            cidr(buf,routes[best].prefix);
            dprint(9,Y(6),TEAL,"%s -> IF %d",buf,routes[best].port);
        }
        dprint(9,Y(7),MUTED,"%d/24 routes    DEL removes selected",count);
        int k=read_key("F1 IP    F2 Add    EXE Edit    EXIT Back");
        if (k==KEY_EXIT) return;
        if (count) sel=move(k,sel,count);
        if (k==KEY_F1) ask_ip("Destination",&ip);
        if (k==KEY_DEL && count) {
            for (int i=sel;i+1<count;i++) routes[i]=routes[i+1];
            count--;
            if (sel && sel==count) sel--;
        }
        if (k==KEY_F2 || (k==KEY_EXE && count)) {
            bool add=k==KEY_F2;
            if (add && count==ROUTES) { notice("24 routes maximum"); continue; }
            Route r=add ? (Route){{0,0},0} : routes[sel];
            if (ask_prefix(&r.prefix) && value("Output interface",0,999,&r.port)) {
                r.prefix.ip&=mask(r.prefix.bits);
                if (add) sel=count++;
                routes[sel]=r;
            }
        }
    }
}

static void ipv4(void)
{
    const char *items[]={"Longest prefix match","Subnet / mask / host range","Smallest prefix covering two IPs"};
    static Prefix p={0xc0a8012a,24};
    static uint32_t a=0xc0a801ff,b=0xc0a80200;
    int sel=0,op;
    while ((op=menu("IPv4   /   CIDR",items,3,&sel))) {
        if (op==1) lookup();
        if (op==2 && ask_prefix(&p)) subnet(p);
        if (op==3 && ask_ip("First IPv4",&a) && ask_ip("Second IPv4",&b)) subnet(covering(a,b));
    }
}

static void cost(int x,int y,int d)
{
    if (d==INF) dtext(x,y,MUTED,"inf");
    else dprint(x,y,NAVY,"%d",d);
}

static void history(const Step *t,int count,int n)
{
    int page=0;
    for (;;) {
        screen("Dijkstra   /   Distance, predecessor");
        dtext(10,29,MUTED,"N' in order");
        char order[N+1];
        for (int i=0;i<count;i++) {
            order[i]=NODE(t[i].picked);
            order[i+1]=0;
            dtext(10,Y(i),TEAL,order);
        }
        for (int v=page;v<n && v<page+3;v++) {
            int x=126+90*(v-page);
            dprint(x,29,MUTED,"D(%c),p",NODE(v));
            for (int i=0;i<count;i++) {
                if (t[i].settled&(1u<<v)) dtext(x,Y(i),MUTED,"-");
                else if (t[i].dist[v]==INF) dtext(x,Y(i),MUTED,"inf");
                else dprint(x,Y(i),NAVY,"%d,%c",t[i].dist[v],NODE(t[i].prev[v]));
            }
        }
        int k=read_key("Left/Right Columns   - settled   EXIT");
        if (k==KEY_EXIT) return;
        if (k==KEY_LEFT && page) page-=3;
        if (k==KEY_RIGHT && page+3<n) page+=3;
    }
}

static void steps(const Graph *g,int src)
{
    static Step t[N];
    int last=dijkstra(g,src,t)-1,i=0;
    for (;;) {
        Step *s=&t[i];
        char title[64],order[N+1];
        for (int j=0;j<=i;j++) order[j]=NODE(t[j].picked);
        order[i+1]=0;
        sprintf(title,"Dijkstra   %d/%d    N' = %s   %s",i+1,last+1,order,i==last?"Final":"");
        screen(title);
        dtext(9,29,MUTED,"To");
        dtext(50,29,MUTED,"D");
        dtext(117,29,MUTED,"Prev");
        dtext(173,29,MUTED,"Hop");
        dtext(226,29,MUTED,"Path");
        for (int v=0;v<g->n;v++) {
            int y=Y(v);
            if (v==s->picked) highlight(y);
            dprint(10,y,NAVY,"%c%s",NODE(v),(s->settled>>v)&1 ? "*" : "");
            cost(50,y,s->dist[v]);
            dprint(123,y,NAVY,"%c",NODE(s->prev[v]));
            dprint(180,y,NAVY,"%c",NODE(s->hop[v]));
            if (s->dist[v]<INF) {
                int path[N],n=0;
                for (int u=v;u>=0;u=s->prev[u]) path[n++]=u;
                for (int j=0;j<n;j++)
                    dprint(226+20*j,y,TEAL,"%c%s",NODE(path[n-1-j]),j+1<n?"-":"");
            }
        }
        int k=read_key("L/R Step   F1 All rows   F6 Final   EXIT");
        if (k==KEY_F1) history(t,last+1,g->n);
        if (k==KEY_EXIT) return;
        if (k==KEY_RIGHT && i<last) i++;
        if (k==KEY_LEFT && i) i--;
        if (k==KEY_F6) i=last;
    }
}

static void dv(const Graph *g,int s)
{
    static Round r[N];
    int last=vectors(g,r)-1,i=0,page=0;
    bool matrix=true;
    for (;;) {
        char title[64];
        sprintf(title,"Distance Vector   t=%d    %s",i,i==last?"Stable":i?"Exchange":"Direct");
        screen(title);
        if (matrix) {
            dtext(9,29,MUTED,"From");
            for (int a=0;a<g->n;a++) {
                if (a==s) highlight(Y(a));
                dprint(12,Y(a),NAVY,"%c",NODE(a));
            }
            for (int b=page;b<g->n && b<page+5;b++) {
                int x=73+(b-page)*64;
                dprint(x,29,TEAL,"%c",NODE(b));
                for (int a=0;a<g->n;a++) cost(x,Y(a),r[i].d[a][b]);
            }
        } else {
            dprint(8,29,MUTED,"%c to",NODE(s));
            dtext(65,29,MUTED,"Best");
            dtext(125,29,MUTED,"Hop");
            for (int v=0;v<g->n;v++) {
                dprint(10,Y(v),NAVY,"%c",NODE(v));
                cost(65,Y(v),r[i].d[s][v]);
                dprint(132,Y(v),TEAL,"%c",NODE(r[i].hop[s][v]));
            }
            if (!i) dtext(186,29,MUTED,"Direct links only");
            else {
                int count=0;
                for (int k=0;k<g->n;k++) if (k!=s && g->w[s][k]<INF) {
                    int col=count++-page;
                    if (col<0 || col>=3) continue;
                    int x=184+col*69;
                    dprint(x,29,MUTED,"via %c",NODE(k));
                    for (int v=0;v<g->n;v++) cost(x,Y(v),via(g,&r[i-1],s,k,v));
                }
                if (!count) dtext(184,29,MUTED,"Isolated");
                if (page && page>=count) { page=0; continue; }
            }
        }
        int k=read_key("L/R Time  F1 View  F2 Cols  F6 End  EXIT");
        if (k==KEY_EXIT) return;
        int old=s;
        s=move(k,s,g->n);
        if (s!=old) page=0;
        if (k==KEY_RIGHT && i<last) i++;
        if (k==KEY_LEFT && i) i--;
        if (k==KEY_F6) i=last;
        if (k==KEY_F1) { matrix=!matrix; page=0; }
        if (k==KEY_F2) page=matrix ? (page || g->n<=5 ? 0 : 5) : page+3;
    }
}

typedef struct { int a,b; } Pair;

static int pairs(const Graph *g,Pair *p,bool all)
{
    int n=0;
    for (int a=0;a<g->n;a++) for (int b=a+1;b<g->n;b++)
        if (all || g->w[a][b]<INF) p[n++]=(Pair){a,b};
    return n;
}

static void diagram(const Graph *g,const char *title,bool vector,int src)
{
    const int cx[]={116,183,210,183,116,49,22,49};
    const int cy[]={49,67,113,159,177,159,113,67};
    int x[N],y[N],sel=0;
    Pair p[N*N];
    int n=pairs(g,p,false);
    for (int i=0;i<g->n;i++) {
        int pos=(i*8+g->n/2)/g->n;
        x[i]=cx[pos]; y[i]=cy[pos];
    }
    for (;;) {
        screen(title);
        int start=sel/8*8;
        dprint(247,29,MUTED,"Links   %d/%d",n?sel+1:0,n);
        for (int i=0;i<n;i++) {
            int a=p[i].a,b=p[i].b;
            dline(x[a],y[a],x[b],y[b],MUTED);
            if (i<start || i>=start+8) continue;
            int row=Y(i-start);
            if (i==sel) drect(240,row-2,392,row+14,LIGHT);
            dprint(247,row,i==sel?RED:NAVY,"%c-%c",NODE(a),NODE(b));
            cost(317,row,g->w[a][b]);
        }
        // Label unambiguous midpoints. The selected link always gets priority
        // at crossings, and the side list retains every weight.
        for (int i=0;i<n;i++) if (i!=sel) {
            int a=p[i].a,b=p[i].b,mx=(x[a]+x[b])/2,my=(y[a]+y[b])/2;
            bool clear=true;
            for (int j=0;j<n;j++) if (j!=i) {
                int dx=mx-(x[p[j].a]+x[p[j].b])/2,dy=my-(y[p[j].a]+y[p[j].b])/2;
                if (abs(dx)<40 && abs(dy)<19) clear=false;
            }
            if (clear) {
                int w=g->w[a][b],half=w<10?5:w<100?9:w<1000?14:18;
                drect(mx-half,my-8,mx+half,my+8,C_WHITE);
                dprint(mx-half+1,my-6,TEAL,"%d",w);
            }
        }
        if (n) {
            int a=p[sel].a,b=p[sel].b,mx=(x[a]+x[b])/2,my=(y[a]+y[b])/2;
            dline(x[a],y[a],x[b],y[b],RED);
            dline(x[a]+1,y[a],x[b]+1,y[b],RED);
            int w=g->w[a][b],half=w<10?5:w<100?9:w<1000?14:18;
            drect(mx-half,my-8,mx+half,my+8,C_WHITE);
            dprint(mx-half+1,my-6,RED,"%d",w);
        }
        for (int i=0;i<g->n;i++) {
            drect(x[i]-10,y[i]-10,x[i]+10,y[i]+10,NAVY);
            dprint(x[i]-4,y[i]-6,C_WHITE,"%c",NODE(i));
        }
        int k=read_key("Up/Down Link    F6 Table    EXIT Back");
        if (k==KEY_EXIT) return;
        if (n) sel=move(k,sel,n);
        if (k==KEY_F6) {
            if (vector) dv(g,src);
            else steps(g,src);
        }
    }
}

// Forward entry and both symmetric DV inverses share an upper triangle.
enum Mode { FORWARD, DIRECT, FINAL };
static void edit_pairs(Graph *g,int *src,bool vector,enum Mode mode)
{
    Pair p[N*N];
    int sel=0;
    for (;;) {
        int n=pairs(g,p,true),start=sel/8*8;
        char title[64];
        if (mode==FORWARD)
            sprintf(title,"%s   %d nodes   F3 Start %c",vector?"DV":"Dijkstra",g->n,NODE(*src));
        else strcpy(title,mode==FINAL?"Final distances   /   All pairs":"Round 0   /   Direct costs");
        screen(title);
        dprint(9,29,MUTED,"Pair %d/%d    EXE Edit    DEL Set inf",sel+1,n);
        for (int i=start;i<n && i<start+8;i++) {
            int y=Y(i-start),a=p[i].a,b=p[i].b;
            if (i==sel) highlight(y);
            dprint(14,y,NAVY,"%c - %c",NODE(a),NODE(b));
            cost(110,y,g->w[a][b]);
        }
        dtext(214,Y(0),TEAL,"Undirected");
        dtext(214,Y(1),MUTED,mode==FINAL?"inf = unreachable":"inf = no link");
        dtext(214,Y(3),MUTED,"Up/Down   Pair");
        dtext(214,Y(4),MUTED,"Left/Right   Page");
        int k=read_key(mode==FORWARD?"F1 New   F2 Graph   F6 Table   EXIT":"F6 Build graph                 EXIT Back");
        if (k==KEY_EXIT) return;
        sel=move(k,sel,n);
        if (k==KEY_LEFT) sel=sel>=8 ? sel-8 : 0;
        if (k==KEY_RIGHT) sel=sel+8<n ? sel+8 : n-1;
        int a=p[sel].a,b=p[sel].b;
        if (k==KEY_DEL) link_cost(g,a,b,INF);
        if (k==KEY_EXE) {
            int w=g->w[a][b]==INF ? 1 : g->w[a][b];
            sprintf(title,"%c - %c   %s",NODE(a),NODE(b),mode==FINAL?"Final distance":"Direct cost");
            if (value(title,1,mode==FINAL?MAX_DIST:MAX_LINK,&w)) link_cost(g,a,b,w);
        }
        if (mode==FORWARD) {
            if (k==KEY_F1) {
                int size=g->n;
                if (value("Replace graph with empty one",2,N,&size)) {
                    empty(g,size); *src=sel=0;
                }
            }
            if (k==KEY_F2) diagram(g,"Direct link costs",vector,*src);
            if (k==KEY_F3) *src=(*src+1)%g->n;
            if (k==KEY_F6) {
                if (vector) dv(g,*src);
                else steps(g,*src);
            }
        } else if (k==KEY_F6) {
            if (mode==DIRECT) diagram(g,"Exact links from round 0",true,0);
            else {
                Graph result;
                const char *err=metric_graph(g,&result);
                if (err) notice(err);
                else diagram(&result,"One minimal graph   /   Extra links unknown",true,0);
            }
        }
    }
}

static bool node(const char *title,int n,int *v)
{
    char hint[64];
    int index=*v<0 ? 1 : *v+1;
    sprintf(hint,"%s   1=A ... %d=%c",title,n,NODE(n-1));
    if (!value(hint,1,n,&index)) return false;
    *v=index-1;
    return true;
}

static void parents(int n,int src)
{
    int d[N],p[N],sel=(src+1)%n;
    for (int i=0;i<n;i++) { d[i]=i==src ? 0 : INF; p[i]=-1; }
    for (;;) {
        screen("Final Dijkstra table   /   DEL unreachable");
        dtext(10,29,MUTED,"To             Distance          Parent");
        for (int i=0;i<n;i++) {
            if (i==sel) highlight(Y(i));
            dprint(10,Y(i),NAVY,"%c",NODE(i));
            cost(104,Y(i),d[i]);
            dprint(237,Y(i),NAVY,"%c",NODE(p[i]));
            if (i==src) dtext(288,Y(i),TEAL,"Source");
        }
        int k=read_key("EXE Edit    F6 Build tree    EXIT Back");
        if (k==KEY_EXIT) return;
        sel=move(k,sel,n);
        if (k==KEY_DEL && sel!=src) { d[sel]=INF; p[sel]=-1; }
        if (k==KEY_EXE && sel!=src) {
            int x=d[sel]==INF ? 1 : d[sel],u=p[sel];
            if (value("Final distance",1,MAX_DIST,&x) && node("Parent",n,&u)) {
                d[sel]=x; p[sel]=u;
            }
        }
        if (k==KEY_F6) {
            Graph g;
            const char *err=tree(n,src,d,p,&g);
            if (err) notice(err);
            else diagram(&g,"Path tree only   /   Extra links unknown",false,src);
        }
    }
}

static void trace(int n,int src)
{
    int changes[N][N],row=0,sel=(src+1)%n;
    for (int i=0;i<n;i++) for (int v=0;v<n;v++) changes[i][v]=INF;
    for (;;) {
        Graph g;
        int u,d[N];
        // Only validated rows are advanced. Editing an earlier row invalidates
        // later rows because their settlement order might change.
        trace_graph(n,src,changes,row,&g,&u,d);
        char title[64];
        sprintf(title,"Step %d   Add %c   Enter only lower D",row+1,NODE(u));
        screen(title);
        dtext(10,29,MUTED,"To");
        dtext(68,29,MUTED,"Before");
        dtext(176,29,MUTED,"New D");
        dtext(273,29,MUTED,"Parent");
        for (int v=0;v<n;v++) {
            if (v==sel) highlight(Y(v));
            dprint(10,Y(v),NAVY,"%c",NODE(v));
            cost(68,Y(v),d[v]);
            if (changes[row][v]!=INF) {
                cost(176,Y(v),changes[row][v]);
                dprint(273,Y(v),TEAL,"%c",NODE(u));
            } else dtext(176,Y(v),MUTED,"same");
        }
        int k=read_key("EXE D  DEL Undo  L/R Step  F6 Finish  EXIT");
        if (k==KEY_EXIT) return;
        sel=move(k,sel,n);
        if (k==KEY_LEFT && row) row--;
        if (k==KEY_DEL || k==KEY_EXE) {
            int x=changes[row][sel];
            if (x==INF) x=1;
            if (k==KEY_DEL || value("New total distance",1,MAX_DIST,&x)) {
                changes[row][sel]=k==KEY_DEL ? INF : x;
                for (int i=row+1;i<n;i++) for (int v=0;v<n;v++) changes[i][v]=INF;
            }
        }
        if (k==KEY_RIGHT || k==KEY_F6) {
            const char *err=trace_graph(n,src,changes,row+1,&g,&u,d);
            if (err) notice(err);
            else if (k==KEY_RIGHT && u>=0) row++;
            else diagram(&g,"One graph   /   No later improvements",false,src);
        }
    }
}

static void columns(int n,int src)
{
    int c[N][N],neighbor=(src+1)%n,sel=neighbor;
    for (int k=0;k<n;k++) for (int v=0;v<n;v++) c[k][v]=INF;
    for (;;) {
        char title[64];
        sprintf(title,"Stable at %c   /   Via %c   (include link)",NODE(src),NODE(neighbor));
        screen(title);
        dtext(10,29,MUTED,"To       Total cost");
        for (int v=0;v<n;v++) {
            if (v==sel) highlight(Y(v));
            dprint(10,Y(v),NAVY,"%c",NODE(v));
            if (v==src) dtext(73,Y(v),MUTED,"omit");
            else cost(73,Y(v),c[neighbor][v]);
        }
        dtext(178,Y(0),TEAL,"One column per neighbor");
        dtext(178,Y(2),MUTED,"Left/Right changes via");
        dtext(178,Y(3),MUTED,"Include cost to neighbor");
        dtext(178,Y(4),MUTED,"Leave other columns inf");
        int k=read_key("EXE Edit    DEL inf    F6 Graph    EXIT");
        if (k==KEY_EXIT) return;
        sel=move(k,sel,n);
        if (k==KEY_LEFT || k==KEY_RIGHT) {
            int delta=k==KEY_LEFT ? n-1 : 1;
            do { neighbor=(neighbor+delta)%n; } while (neighbor==src);
        }
        if (k==KEY_DEL) c[neighbor][sel]=INF;
        if (k==KEY_EXE && sel!=src) {
            int x=c[neighbor][sel]==INF ? 1 : c[neighbor][sel];
            sprintf(title,"From %c via %c to %c",NODE(src),NODE(neighbor),NODE(sel));
            if (value(title,1,N*MAX_LINK,&x)) c[neighbor][sel]=x;
        }
        if (k==KEY_F6) {
            Graph g;
            const char *err=via_graph(n,src,c,&g);
            if (err) notice(err);
            else diagram(&g,"One graph matching stable via costs",true,src);
        }
    }
}

static void routing(Graph *shared,int *src,bool vector)
{
    const char *dj[]={"Graph -> step table","Final D, parent -> path tree","Step changes -> possible graph"};
    const char *dv_items[]={"Cost graph -> vector tables","Round 0 table -> exact graph","Final distances -> minimal graph",
                            "Stable via costs -> possible graph"};
    int sel=0,op;
    while ((op=menu(vector?"Distance Vector":"Dijkstra",vector?dv_items:dj,vector?4:3,&sel))) {
        if (op==1) { edit_pairs(shared,src,vector,FORWARD); continue; }
        int n=4,s=0;
        if (!value("New table   /   Number of nodes",2,N,&n)) continue;
        if (vector && op==4) {
            if (node("Router",n,&s)) columns(n,s);
        } else if (vector) {
            Graph m;
            empty(&m,n);
            edit_pairs(&m,&s,true,op==2?DIRECT:FINAL);
        } else if (node("Source",n,&s)) {
            if (op==2) parents(n,s);
            else trace(n,s);
        }
    }
}

int main(void)
{
    Graph g;
    empty(&g,4);
    link_cost(&g,0,1,2);
    link_cost(&g,0,2,6);
    link_cost(&g,1,2,1);
    link_cost(&g,1,3,5);
    link_cost(&g,2,3,2);
    const char *items[]={"IPv4 prefix and subnet","Dijkstra","Distance Vector","Input and table help"};
    int sel=0,src=0,op;
    while ((op=menu("NetCalc    /    Routing                         1.0",items,4,&sel))) {
        if (op==1) ipv4();
        if (op==2 || op==3) routing(&g,&src,op==3);
        if (op==4) {
            screen("NetCalc   /   Quick reference");
            dtext(9,Y(0),NAVY,"A-H = 1-8. Undirected costs 1-9999.");
            dtext(9,Y(1),NAVY,"Both solvers share the sample graph.");
            dtext(9,Y(2),NAVY,"F1 New clears it. No disk saves.");
            dtext(9,Y(3),NAVY,"inf = unreachable. * = settled.");
            dtext(9,Y(4),NAVY,"Dijkstra ties settle A first, keep parent.");
            dtext(9,Y(5),NAVY,"DV via = link + previous round distance.");
            dtext(9,Y(6),NAVY,"Final tables can hide unused links.");
            dtext(9,Y(7),NAVY,"Trace edits clear later rows.");
            read_key("Any key   Back");
        }
    }
    return 1;
}

// symmetric_search: find small lottery designs C(v,k,t,m) (every m-set shares at least t points with some block; m = t gives covering designs)
// that are unions of block orbits under a permutation group. One base block stands for |G| blocks, and the work is done on orbits ("classes") of m-sets.
//
// 1. Greedy: add block orbits until only a small share FRAC of the m-sets is uncovered.
// 2. Annealing: pick an uncovered m-set T, find block images that share exactly t-1 points with T, and swap one point so that T is covered.
//    Of R candidate swaps the one that uncovers least is kept, and it is accepted by simulated annealing on the number of uncovered m-sets.
//    The loss is read from the list of classes that only this block covers, the gain from the list of uncovered classes, both with vector popcounts.
// 3. When nothing is uncovered the design is saved, the least useful orbits are removed and the search goes on.
// 4. At the end the last uncovered m-sets are repaired with extra orbits, and the design is saved if it is the smallest so far.
//
// build: g++ -O3 -march=native -std=c++17 -w -o symmetric_search symmetric_search.cpp      (fastest on processors with AVX-512 VPOPCNTDQ; runs on others too)
// usage: symmetric_search v k t m GROUP seconds seed out.txt [T=0.5] [FRAC=0.0006] [COOL=0.5] [R=16] [start.txt]
//        GROUP = c,f,h1,h2,...  the last f points are fixed, the others form c cycles of equal length u, which G rotates together;
//        h1,h2,... are units mod u that multiply every cycle. 0,0 = no symmetry. Add @d to rotate by multiples of d only (d divides u).
//        start.txt: a design with this symmetry or more. Starting from a finished design with a smaller group, T near 0.4 and FRAC near 0.00001 often shrinks it further.
// limits: v <= 63, 4 bytes of memory per m-set plus about 40 bytes per class, fewer than 65535 block orbits.
#include <bits/stdc++.h>
#include <sys/mman.h>
#if defined(__AVX512VPOPCNTDQ__)&&defined(__AVX512F__)
#include <immintrin.h>
#define FAST 1
#endif
using namespace std;typedef uint64_t u64;typedef uint32_t u32;
#ifdef FAST
static inline unsigned cmp8(const u64*p,u64 x,int c,bool ge){__m512i n=_mm512_popcnt_epi64(_mm512_and_si512(_mm512_set1_epi64(x),_mm512_loadu_si512(p))),y=_mm512_set1_epi64(c);return ge?_mm512_cmpge_epi64_mask(n,y):_mm512_cmpeq_epi64_mask(n,y);}
#else
static inline unsigned cmp8(const u64*p,u64 x,int c,bool ge){unsigned r=0;for(int i=0;i<8;i++){int n=__builtin_popcountll(p[i]&x);r|=(unsigned)(ge?n>=c:n==c)<<i;}return r;}
#endif
// cmp8: bit i says whether p[i] and x share at least (or exactly) c points, for eight sets p[0..7] at once
static int v,k,t,m,ng;static u64 C[72][20];static u32*cls;static vector<vector<int>>G;static vector<vector<u64>>GT;static vector<vector<uint8_t>>GI;
struct Cl{u32 sum,pos;uint16_t cnt,w;};static vector<Cl>K;static vector<u64>rep;static long cost=0;
static vector<u32>unc;static vector<u64>UR,UW; // uncovered classes with representative and weight
struct Crit{vector<u32>c;vector<u64>T,W;};    // classes covered only by this block, the covered image aligned with the block, weight
static vector<u64>B;static vector<vector<u64>>IB;static vector<Crit>Q;static vector<int>act,where_,freeslot;static vector<u32>dirty;
static u64 s0;static inline u64 rn(){s0^=s0<<13;s0^=s0>>7;s0^=s0<<17;return s0;}static inline u32 rnd(u32 n){return ((rn()>>32)*n)>>32;}static inline double ru(){return ((rn()>>11)+1)*(1.0/9007199254740993.0);}
static double now(){return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();}
static inline int pc(u64 x){return __builtin_popcountll(x);}
static void img(u64 b,vector<u64>&o){o.assign(ng+8,0);while(b){const u64*g=GT[__builtin_ctzll(b)].data();b&=b-1;for(int i=0;i<ng;i++)o[i]|=g[i];}}
static inline void uadd(u32 c){K[c].pos=unc.size();unc.push_back(c);UR.push_back(rep[c]);UW.push_back(K[c].w);cost+=K[c].w;}
static inline void urem(u32 c){u32 p=K[c].pos,l=unc.back();unc[p]=l;K[l].pos=p;UR[p]=UR.back();UW[p]=UW.back();unc.pop_back();UR.pop_back();UW.pop_back();cost-=K[c].w;}
static inline void cadd(u32 c,u32 b){Crit&q=Q[b];K[c].pos=q.c.size();q.c.push_back(c);q.T.push_back(0);q.W.push_back(K[c].w);dirty.push_back(c);}
static inline void crem(u32 c,u32 b){Crit&q=Q[b];u32 p=K[c].pos,l=q.c.back();q.c[p]=l;K[l].pos=p;q.T[p]=q.T.back();q.W[p]=q.W.back();q.c.pop_back();q.T.pop_back();q.W.pop_back();}
static inline void inc(u32 c,u32 b){Cl&x=K[c];if(x.cnt==0)urem(c);else if(x.cnt==1)crem(c,x.sum);x.cnt++;x.sum+=b;if(x.cnt==1)cadd(c,b);}
static inline void dec(u32 c,u32 b){Cl&x=K[c];if(x.cnt==1)crem(c,b);x.cnt--;x.sum-=b;if(x.cnt==0)uadd(c);else if(x.cnt==1)cadd(c,x.sum);}
static void align_(){ // find, for every new sole-cover class, the image of its representative that the block covers
  for(u32 c:dirty){if(K[c].cnt!=1)continue;u32 b=K[c].sum;Crit&q=Q[b];u32 p=K[c].pos;if(q.T[p])continue;const u64*I=IB[b].data();
    for(int g=0;g<ng;g+=8){unsigned h=cmp8(I+g,rep[c],t,true);if(g+8>ng)h&=(1u<<(ng-g))-1;if(h){int i=g+__builtin_ctz(h);u64 y=0,r=rep[c];const uint8_t*z=GI[i].data();while(r){y|=1ull<<z[__builtin_ctzll(r)];r&=r-1;}q.T[p]=y;break;}}}
  dirty.clear();}
template<class F>static void ext(const int*S,int s,int r,const int*O,int no,F&&f){ // all sets S + r points of O, as ranks
  if(r==0){u64 q=0;for(int i=0;i<s;i++)q+=C[S[i]][i+1];f(q);return;}
  if(r==1){u64 lo=0,hi=0;for(int i=0;i<s;i++)hi+=C[S[i]][i+2];int j=0;for(int a=0;a<no;a++){int o=O[a];while(j<s&&S[j]<o){lo+=C[S[j]][j+1];hi-=C[S[j]][j+2];j++;}f(lo+hi+C[o][j+1]);}return;}
  int Z[20];for(int a=r-1;a<no;a++){int o=O[a],j=0;while(j<s&&S[j]<o){Z[j]=S[j];j++;}Z[j]=o;for(int i=j;i<s;i++)Z[i+1]=S[i];ext(Z,s+1,r-1,O,a,f);}}
static vector<array<uint8_t,20>>subs[20],subA;static vector<u64>rk;static vector<u32>cb;
static void mksub(int n,int j,vector<array<uint8_t,20>>&o){o.clear();vector<int>e(j);iota(e.begin(),e.end(),0);if(j>n)return;while(1){array<uint8_t,20>a{};for(int i=0;i<j;i++)a[i]=e[i];o.push_back(a);int i=j-1;while(i>=0&&e[i]==n-j+i)i--;if(i<0)break;e[i]++;for(int q=i+1;q<j;q++)e[q]=e[q-1]+1;}}
static void tocls(){size_t n=rk.size();cb.resize(n);for(size_t i=0;i<n;i++){if(i+32<n)__builtin_prefetch(&cls[rk[i+32]]);u32 c=cls[rk[i]];cb[i]=c;__builtin_prefetch(&K[c],1);}}
static void hits(u64 b){rk.clear();int P[72],O[72],a=0,no=0;for(int i=0;i<v;i++)if(b>>i&1)P[a++]=i;else O[no++]=i;for(int j=t;j<=min(k,m);j++){if(m-j>no)continue;for(auto&s:subs[j]){int S[20];for(int i=0;i<j;i++)S[i]=P[s[i]];ext(S,j,m-j,O,no,[&](u64 r){rk.push_back(r);});}}tocls();}
static void side(u64 A,int z,int w){rk.clear();int P[72],O[72],no=0,na=0;for(int i=0;i<v;i++){if(A>>i&1)P[na++]=i;else if(i!=z&&i!=w)O[no++]=i;} // m-sets with t-1 points of A, z, and none of w
  for(auto&s:subA){int S[20],q=0;bool in=false;for(int i=0;i<t-1;i++){int p=P[s[i]];if(!in&&z<p){S[q++]=z;in=true;}S[q++]=p;}if(!in)S[q++]=z;ext(S,t,m-t,O,no,[&](u64 r){rk.push_back(r);});}tocls();}
static int olen(u64 b){int st=0;for(auto&g:G){u64 y=0,x=b;while(x){y|=1ull<<g[__builtin_ctzll(x)];x&=x-1;}st+=y==b;}return ng/st;}
static long total(){long s=0;for(int i:act)s+=olen(B[i]);return s;}
static int addb(u64 b){int i;if(freeslot.empty()){i=B.size();B.push_back(b);IB.emplace_back();Q.emplace_back();where_.push_back(0);}else{i=freeslot.back();freeslot.pop_back();B[i]=b;}img(b,IB[i]);where_[i]=act.size();act.push_back(i);hits(b);for(u32 c:cb)inc(c,i);return i;}
static void remb(int i){hits(B[i]);for(u32 c:cb)dec(c,i);int p=where_[i];act[p]=act.back();where_[act[p]]=p;act.pop_back();freeslot.push_back(i);}
static long save(const char*f){vector<u64>o,I;for(int i:act){img(B[i],I);o.insert(o.end(),I.begin(),I.begin()+ng);}sort(o.begin(),o.end());o.erase(unique(o.begin(),o.end()),o.end());string tmp=string(f)+".tmp";FILE*p=fopen(tmp.c_str(),"w");for(u64 b:o){bool q=0;while(b){fprintf(p,q?" %d":"%d",__builtin_ctzll(b)+1);q=1;b&=b-1;}fputc('\n',p);}fclose(p);rename(tmp.c_str(),f);return o.size();}
static vector<uint8_t>hm;
// weight of the uncovered classes that a block with images I[0..ng-1] would cover
static long ugain(const u64*I){size_t n=UR.size(),q=(n+7)/8;if(!n)return 0;hm.assign(q,0);UR.reserve(n+8);UW.reserve(n+8);const u64*R=UR.data();
  for(size_t a=0;a<q;a+=64){size_t e=min(q,a+64);for(int g=0;g<ng;g++){u64 x=I[g];for(size_t i=a;i<e;i++)hm[i]|=cmp8(R+8*i,x,t,true);}}
  if(n&7)hm[q-1]&=(1<<(n&7))-1;long r=0;for(size_t i=0;i<q;i++){unsigned h=hm[i];while(h){r+=UW[8*i+__builtin_ctz(h)];h&=h-1;}}return r;}
// weight of the classes that only this block covers and that it would lose by becoming nb
static inline long closs(Crit&q,u64 nb){size_t n=q.T.size(),i=0;const u64*T=q.T.data(),*W=q.W.data();long r=0;
#ifdef FAST
  __m512i x=_mm512_set1_epi64(nb),tt=_mm512_set1_epi64(t),s=_mm512_setzero_si512();for(;i+8<=n;i+=8)s=_mm512_mask_add_epi64(s,_mm512_cmplt_epi64_mask(_mm512_popcnt_epi64(_mm512_and_si512(x,_mm512_loadu_si512(T+i))),tt),s,_mm512_loadu_si512(W+i));r=_mm512_reduce_add_epi64(s);
#endif
  for(;i<n;i++)if(pc(T[i]&nb)<t)r+=W[i];return r;}
int main(int ac,char**av){if(ac<9){puts("usage: symmetric_search v k t m GROUP seconds seed out.txt [T] [FRAC] [COOL] [R] [start.txt]");return 1;}
  v=atoi(av[1]);k=atoi(av[2]);t=atoi(av[3]);m=atoi(av[4]);vector<int>gs;int step=1;{string z=av[5];size_t p=z.find('@');if(p!=string::npos){step=atoi(z.c_str()+p+1);z=z.substr(0,p);}stringstream s(z);string x;while(getline(s,x,','))gs.push_back(atoi(x.c_str()));}double secs=atof(av[6]);s0=atoll(av[7])*0x9E3779B97F4A7C15ull+12345;for(int i=0;i<9;i++)rn();const char*of=av[8];
  double TT=ac>9?atof(av[9]):.5,frac=ac>10?atof(av[10]):.0006,cool=ac>11?atof(av[11]):.5;int R=ac>12?atoi(av[12]):16;
  for(int n=0;n<72;n++){C[n][0]=1;for(int j=1;j<20;j++)C[n][j]=n?C[n-1][j-1]+C[n-1][j]:0;}
  int cy=gs[0],fx=gs.size()>1?gs[1]:0,u=cy?(v-fx)/cy:1;if(v>63||step<1||(cy&&(cy*u+fx!=v||u%step))){puts("bad group");return 1;}vector<int>H{1};for(size_t i=2;i<gs.size();i++){int h=gs[i];if(__gcd(h,u)!=1){puts("bad group");return 1;}for(size_t q=0;q<H.size();q++){int z=(long)H[q]*h%u;if(find(H.begin(),H.end(),z)==H.end())H.push_back(z);}}
  if(cy==0){vector<int>g(v);iota(g.begin(),g.end(),0);G.push_back(g);}else for(int h:H)for(int a=0;a<u;a+=step){vector<int>g(v);for(int c=0;c<cy;c++)for(int i=0;i<u;i++)g[c*u+i]=c*u+(int)(((long)i*h+a)%u);for(int i=cy*u;i<v;i++)g[i]=i;G.push_back(g);}
  ng=G.size();GT.assign(v,vector<u64>(ng+8));GI.assign(ng,vector<uint8_t>(v));for(int g=0;g<ng;g++)for(int i=0;i<v;i++){GT[i][g]=1ull<<G[g][i];GI[g][G[g][i]]=i;}
  double t0=now();u64 M=C[v][m];cls=(u32*)mmap(0,M*4,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);madvise(cls,M*4,MADV_HUGEPAGE);memset(cls,255,M*4);
  {const int CB=11;int nc=(v+CB-1)/CB;vector<u32>RT((size_t)nc*(m+1)<<CB);for(int c=0;c<nc;c++)for(int b=0;b<=m;b++)for(int x=0;x<1<<CB;x++){u64 r=0;int i=b;for(int j=0;j<CB;j++)if(x>>j&1){i++;if(i<=m&&c*CB+j<v)r+=C[c*CB+j][i];}RT[((size_t)(c*(m+1)+b)<<CB)|x]=r;}
    auto rnk=[&](u64 x){u64 r=0;int b=0;for(int c=0;c<nc;c++){int y=x&((1<<CB)-1);x>>=CB;r+=RT[((size_t)(c*(m+1)+b)<<CB)|y];b+=__builtin_popcount(y);}return r;};
    vector<u64>I,q(ng);vector<int>e(m);iota(e.begin(),e.end(),0);rep.reserve(M/ng*1.05+1000);K.reserve(M/ng*1.05+1000);
    for(u64 r=0;r<M;r++){if(cls[r]==~0u){u64 x=0;for(int z:e)x|=1ull<<z;u32 id=rep.size(),n=0;img(x,I);for(int g=0;g<ng;g++){q[g]=rnk(I[g]);__builtin_prefetch(&cls[q[g]],1);}for(int g=0;g<ng;g++)if(cls[q[g]]==~0u){cls[q[g]]=id;n++;}rep.push_back(x);K.push_back({0,0,0,(uint16_t)n});}
      int j=0;while(j<m-1&&e[j]+1==e[j+1]){e[j]=j;j++;}e[j]++;}}
  u32 nc=rep.size();unc.resize(nc);iota(unc.begin(),unc.end(),0);for(u32 i=0;i<nc;i++)K[i].pos=i;UR=rep;UW.resize(nc);for(u32 i=0;i<nc;i++)UW[i]=K[i].w;cost=M;for(int j=t;j<=min(k,m);j++)mksub(k,j,subs[j]);mksub(k-1,t-1,subA);
  vector<u32>stamp(nc,0);u32 st=0;size_t hn=0;for(int j=t;j<=min(k,m);j++)hn+=C[k][j]*C[v-k][m-j];vector<u64>NI;
  auto gain=[&](u64 b){if(UR.size()*ng/8<hn*4){img(b,NI);return ugain(NI.data());}hits(b);st++;long g=0;for(u32 c:cb)if(!K[c].cnt&&stamp[c]!=st){stamp[c]=st;g+=K[c].w;}return g;};
  fprintf(stderr,"classes %u group %d setup %.1fs\n",nc,ng,now()-t0);
  if(ac>13){ifstream f(av[13]);string l;unordered_set<u64>seen;vector<u64>I;while(getline(f,l)){istringstream s(l);int x;u64 b=0;while(s>>x)b|=1ull<<(x-1);if(!b||seen.count(b))continue;img(b,I);seen.insert(I.begin(),I.begin()+ng);addb(b);}}
  auto rimg=[&](u64 r){const vector<int>&g=G[rnd(ng)];u64 y=0;while(r){y|=1ull<<g[__builtin_ctzll(r)];r&=r-1;}return y;};
  auto cover=[&](int tries,int pick){u64 best=0;double bs=-1;for(int q=0;q<tries;q++){u64 b=rimg(UR[rnd(UR.size())]);while(pc(b)>k)b&=~(1ull<<rnd(v));
      while(pc(b)<k){u64 zb=0;int zc=-1;for(int y=0;y<pick;y++){u64 z=rimg(UR[rnd(UR.size())]);int c=pc(z&b);if(c>zc&&(z&~b))zc=c,zb=z;}zb&=~b;if(!zb)zb=(1ull<<rnd(v))&~b;while(zb&&pc(b)<k){b|=zb&-zb;zb&=zb-1;}}
      double g=(double)gain(b)/olen(b);if(g>bs)bs=g,best=b;}addb(best);};
  double ts=now();while(cost>frac*M)cover(4,3);align_();
  long bestn=1L<<60;fprintf(stderr,"greedy %zu orbits %ld blocks %.1fs, search starts at %.1fs\n",act.size(),total(),now()-ts,now()-t0);
  double t1=now()-t0,tb=now(),lastimp=0;long it=0,acc=0,zero=0;auto done=[&]{long n=total();if(n<bestn){bestn=save(of);lastimp=now()-t0;}};secs+=t1;
  auto drop=[&]{int bi=0;double bg=1e99;for(int i:act){double s=0;for(u64 x:Q[i].W)s+=x;s=(s+ng*.5)/olen(B[i])*(1+.15*ru());if(s<bg)bg=s,bi=i;}remb(bi);align_();};
  double Tn=TT*ng;
  while(true){if((it&15)==0){double el=now()-t0;if(el>=secs)break;Tn=TT*ng*pow(cool,(el-t1)/(secs-t1));if(now()-tb>10){tb=now();fprintf(stderr,"%.0fs orbits %zu cost %ld (%.4f%%) it %ld acc %.3f best %ld\n",el,act.size(),cost,100.*cost/M,it,(double)acc/it,bestn);}}
    if(unc.empty()){done();zero++;double lim=max(1.0,frac*M*max(.02,pow(1-(now()-t0-t1)/(secs-t1),1.5)));do drop();while(cost<lim&&act.size()>1);continue;}
    it++;u64 T=UR[rnd(UR.size())];int nb=act.size(),bf=-1,bx=0,by=0,cn=0;double bs=1e99;long bl=0;
    for(int z=0,ai=rnd(nb);z<nb&&cn<R;z++,ai=ai+1==nb?0:ai+1){int i=act[ai];const u64*I=IB[i].data();for(int g=0;g<ng;g+=8){unsigned mk=cmp8(I+g,T,t-1,false);if(g+8>ng)mk&=(1u<<(ng-g))-1;
        while(mk){int h=g+__builtin_ctz(mk);mk&=mk-1;u64 ys=T&~I[h],xs=I[h]&~T;u64 xx=xs;while(xx){int x=GI[h][__builtin_ctzll(xx)];xx&=xx-1;u64 yy=ys;while(yy){int y=GI[h][__builtin_ctzll(yy)];yy&=yy-1;long l=closs(Q[i],B[i]^1ull<<x^1ull<<y);double s=l-Tn*log(ru());if(s<bs)bs=s,bl=l,bf=i,bx=x,by=y;}}if(++cn>=R)break;}if(cn>=R)break;}}
    double lim=-Tn*log(ru());if(bf<0){bf=act[rnd(nb)];do bx=rnd(v);while(!(B[bf]>>bx&1));do by=rnd(v);while(B[bf]>>by&1);lim=1e30;bl=0;}
    NI.resize(ng+8);{const u64*I=IB[bf].data(),*a=GT[bx].data(),*b=GT[by].data();for(int g=0;g<ng;g++)NI[g]=I[g]^a[g]^b[g];}
    if(bl-ugain(NI.data())>lim)continue;acc++;u64 A=B[bf]&~(1ull<<bx);side(A,bx,by);for(u32 c:cb)dec(c,bf);side(A,by,bx);for(u32 c:cb)inc(c,bf);B[bf]=A|1ull<<by;memcpy(IB[bf].data(),NI.data(),ng*8);align_();}
  long left=cost;size_t nb=act.size();if(!unc.empty()){while(!unc.empty()){cover(24,12);if(total()>=bestn)break;}
    if(unc.empty()){align_();{auto l=act;for(int i:l)if(Q[i].c.empty()){u64 b=B[i];remb(i);if(!unc.empty()){addb(b);}align_();}}
      if(unc.empty())done();else puts("prune error");}
    fprintf(stderr,"repair: %zu orbits %ld uncovered -> %zu orbits %ld blocks, uncovered %ld\n",nb,left,act.size(),total(),cost);}
  printf("%d,%d,%d,%d group %s best %ld lastimp %.0f it %ld acc %.4f zero %ld T %g frac %g R %d seed %s search %.0fs\n",v,k,t,m,av[5],bestn,lastimp,it,(double)acc/max(1L,it),zero,TT,frac,R,av[7],secs-t1);
}

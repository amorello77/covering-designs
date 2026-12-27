// Second implementation, by Claude, of ChatGPT's support argument for Theorem 14 (written from the text of the proof, not from FaceCheck.cs).
// support_check m total k : can `total` words of the form FHH (g = 4, q = 2^m) cover when position i is full in exactly k of them?
// Differences from FaceCheck.cs: - every k-set A of pairs is reached as (representative (k-1)-set) + one more pair, so no enumeration by projections
//   and no canonical form is needed at the last level;  - all 2^(q-1) supports are tried, with no recursion;  - own subspace and target lists.
// A support S (entries at i of the other words) is rejected if some test P misses S, or if |S| + #{x in S : one word cannot do} > total-k.
#include <bits/stdc++.h>
#include <thread>
#include <atomic>
using namespace std; typedef uint64_t u; typedef uint32_t w32;
int m,q,n;                                                             // n = q-1; vector x <-> bit x-1
struct Row{int P,B,C;}; vector<Row> R; vector<vector<int>> G;
vector<int> PS;                                                        // list of the spaces P in use (as masks), index = id
vector<int> rowP; vector<u> rowMask; vector<vector<u>> hitBy;          // hitBy[pair] = bitset over rows
vector<vector<u>> sup; int RW,SW;                                      // sup[id] = bitset over missing sets M that contain P
vector<vector<int>> ofx;                                               // ids of P containing x
int bitOf(int x){return 1<<(x-1);}
void init(){
  set<int> all; for(int a=0;a<q;a++)for(int b=0;b<q;b++)for(int c=0;c<q;c++)for(int d=0;d<q;d++){int s=0;for(int e=0;e<16;e++){int x=(e&1?a:0)^(e&2?b:0)^(e&4?c:0)^(e&8?d:0);if(x)s|=bitOf(x);}all.insert(s);}
  auto dim=[](int s){return __builtin_ctz(__builtin_popcount(s)+1);};
  map<int,int> id; long tot=0;
  for(int P:all)for(int B:all)for(int C:all)if(3*m-dim(P)-dim(B)-dim(C)==m&&!(P&B&C)){tot++;int d=dim(P);if(d==1||d==2){if(!id.count(P)){id[P]=PS.size();PS.push_back(P);}
     rowP.push_back(id[P]);rowMask.push_back((u)B|(u)C<<n);R.push_back({P,B,C});}}
  RW=(R.size()+63)/64;hitBy.assign(n*n,vector<u>(RW));
  for(size_t r=0;r<R.size();r++)for(int a=0;a<n;a++)for(int b=0;b<n;b++)if((R[r].B>>a&1)&&(R[r].C>>b&1))hitBy[a*n+b][r/64]|=1ull<<(r%64);
  SW=max(1,(1<<n)/64);sup.assign(PS.size(),vector<u>(SW));
  for(size_t i=0;i<PS.size();i++)for(int M=0;M<1<<n;M++)if((PS[i]&~M)==0)sup[i][M/64]|=1ull<<(M%64);
  ofx.resize(n);for(int x=0;x<n;x++)for(size_t i=0;i<PS.size();i++)if(PS[i]>>x&1)ofx[x].push_back(i);
  vector<int> im(m);function<void(int)> rec=[&](int k){if(k==m){vector<int> T(q);set<int> s;for(int x=0;x<q;x++){int y=0;for(int j=0;j<m;j++)if(x>>j&1)y^=im[j];T[x]=y;s.insert(y);}if((int)s.size()==q)G.push_back(T);return;}
    for(im[k]=1;im[k]<q;im[k]++)rec(k+1);};rec(0);
  printf("q=%d: %ld targets missed by the diagonals, %zu used, %zu spaces P, group order %zu\n",q,tot,R.size(),PS.size(),G.size());
}
// returns a surviving support (0 = none)
int survives(const int*A,int k,int total){
  int F=total-k; if(F<0)return 0; const u full=(1ull<<2*n)-1; u al[64]; bool act[64]={}; for(size_t i=0;i<PS.size();i++)al[i]=full;
  for(int w=0;w<RW;w++){u h=0;for(int j=0;j<k;j++)h|=hitBy[A[j]][w];h=~h;if(w==RW-1&&R.size()%64)h&=(1ull<<(R.size()%64))-1;while(h){int r=w*64+__builtin_ctzll(h);h&=h-1;al[rowP[r]]&=rowMask[r];act[rowP[r]]=1;}}
  static thread_local vector<u> bad;bad.assign(SW,0);for(size_t i=0;i<PS.size();i++)if(act[i])for(int w=0;w<SW;w++)bad[w]|=sup[i][w];
  int lim=1<<n;
  for(int w=0;w<SW;w++){u g=~bad[w];while(g){int M=w*64+__builtin_ctzll(g);g&=g-1;if(M>=lim)break;int S=(lim-1)&~M,c=__builtin_popcount(S);if(c>F)continue;
    for(int x=0;x<n&&c<=F;x++)if(S>>x&1){u o=full;for(int i:ofx[x])if(act[i]&&(PS[i]&S)==1<<x)o&=al[i];if(!o)c++;}
    if(c<=F)return S?S:-1;}}
  return 0;
}
int main(int c,char**a){m=atoi(a[1]);int total=atoi(a[2]),K=atoi(a[3]);q=1<<m;n=q-1;init();int N=n*n;
  vector<vector<int>> act(G.size(),vector<int>(N));for(size_t g=0;g<G.size();g++)for(int p=0;p<N;p++)act[g][p]=(G[g][p/n+1]-1)*n+G[g][p%n+1]-1;
  auto canon=[&](vector<int> s){vector<int> best=s,t(s.size());for(auto&g:act){for(size_t i=0;i<s.size();i++)t[i]=g[s[i]];sort(t.begin(),t.end());if(t<best)best=t;}return best;};
  vector<vector<int>> reps={{}};int T=max(1u,thread::hardware_concurrency());
  for(int k=1;k<K;k++){vector<vector<int>> cand;for(auto&r:reps)for(int p=0;p<N;p++)if(find(r.begin(),r.end(),p)==r.end()){auto s=r;s.push_back(p);cand.push_back(s);}
    vector<vector<int>> can(cand.size());atomic<size_t> nx{0};vector<thread> th;for(int t=0;t<T;t++)th.emplace_back([&]{size_t i;while((i=nx++)<cand.size())can[i]=canon(cand[i]);});for(auto&x:th)x.join();
    set<vector<int>> s(can.begin(),can.end());reps.assign(s.begin(),s.end());printf("orbits of %d-sets: %zu\n",k,reps.size());fflush(stdout);}
  // Burnside count for the k-sets themselves
  {vector<__int128> sum(K+1);for(auto&g:act){vector<long long> p(K+1);p[0]=1;vector<char> s(N);for(int i=0;i<N;i++)if(!s[i]){int l=0;for(int j=i;!s[j];j=g[j])s[j]=1,l++;for(int d=K;d>=l;d--)p[d]+=p[d-l];}for(int d=0;d<=K;d++)sum[d]+=p[d];}
   printf("orbits of %d-sets by Burnside: %lld\n",K,(long long)(sum[K]/G.size()));}
  // control: the k-sets of shift families (a_i = 0) must survive at total = q
  {mt19937 rng(7);int good=0,low=0,tr=200;for(int t=0;t<tr;t++){vector<int> z(q);iota(z.begin(),z.end(),0);shuffle(z.begin(),z.end(),rng);int a1=z[q-1],a2=z[q-2];int A[8];for(int j=0;j<K;j++)A[j]=((z[j]^a1)-1)*n+(z[j]^a2)-1;good+=survives(A,K,q)!=0;low+=survives(A,K,q-1)!=0;}
   printf("control: %d of %d full sets from shift families survive with %d words, %d with %d words\n",good,tr,q,low,q-1);}
  atomic<size_t> nx{0};atomic<long> tested{0},surv{0};vector<thread> th;mutex mu;
  for(int t=0;t<T;t++)th.emplace_back([&]{size_t i;while((i=nx++)<reps.size()){int A[8];for(int j=0;j<K-1;j++)A[j]=reps[i][j];for(int p=0;p<N;p++){if(find(A,A+K-1,p)!=A+K-1)continue;A[K-1]=p;tested++;int s=survives(A,K,total);if(s&&surv++<3){lock_guard<mutex> l(mu);printf("  survivor A=");for(int j=0;j<K;j++)printf("(%d,%d)",A[j]/n+1,A[j]%n+1);printf(" S=%x\n",s);}}}});
  for(auto&x:th)x.join();
  printf("m=%d total=%d k=%d: %ld sets tested (every orbit at least once), %ld survive\n",m,total,K,tested.load(),surv.load());}

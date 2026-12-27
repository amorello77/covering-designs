// check_normals file g q t [drop] : COMPLETE check by normal spaces, no sampling, no knowledge of the construction.
// 1. Reads the blocks. Every slice must be empty, whole, or an affine hyperplane; the normal is computed from the slice.
// 2. Groups blocks into words; every word must contain all 2^(#halves) offset choices.
// 3. For every set O of >= 2 occupied groups and every tuple of subspaces N_i (i in O) of normals with
//    sum codim N_i = t-|O| (each <= m; m alone if |O| = 1) some word must be F or have its normal in N_i for all i in O.
// Why enough: a t-set has codim N_i <= s_i-1, and shrinking N_i only makes covering harder.
// drop: remove word number `drop` (control).
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u; const int L=20; typedef array<u,L> BS;
int main(int c,char**a){int g=atoi(a[2]),q=atoi(a[3]),t=atoi(a[4]),m=__builtin_ctz(q),drop=c>5?atoi(a[5]):-1;assert(q<=64);
 u full=q==64?~0ull:(1ull<<q)-1;map<u,pair<int,int>> H;for(int x=1;x<q;x++){u s=0;for(int p=0;p<q;p++)if(__builtin_parity(p&x))s|=1ull<<p;H[s]={x,1};H[full^s]={x,0};}
 ifstream f(a[1]);string l;map<vector<int>,set<int>> W;size_t nb=0;
 while(getline(f,l)){istringstream s(l);int x,n=0;vector<u> sl(g);while(s>>x){x--;assert(x>=0&&x<g*q);assert(!(sl[x/q]>>(x%q)&1));sl[x/q]|=1ull<<(x%q);n++;}if(!n)continue;assert(n==g*q/2);nb++;
  vector<int> w;int off=0;for(int i=0;i<g;i++){if(!sl[i])w.push_back(-1);else if(sl[i]==full)w.push_back(0);else{auto it=H.find(sl[i]);if(it==H.end()){puts("slice is not a hyperplane coset");return 1;}w.push_back(it->second.first);off|=it->second.second<<i;}}
  if(!W[w].insert(off).second){puts("repeated block");return 1;}}
 vector<vector<int>> V;for(auto&p:W){int h=0;for(int x:p.first)h+=x>0;if(p.second.size()!=(1u<<h)){puts("incomplete word");return 1;}V.push_back(p.first);}
 printf("%s: %zu blocks form %zu complete words\n",a[1],nb,V.size());if(drop>=0)V.erase(V.begin()+drop);
 int nw=(V.size()+63)/64;assert(nw<=L);
 vector<vector<u>> S(m+1);S[m]={1};{set<u> cur={1};for(int d=1;d<=m;d++){set<u> n;for(u s:cur)for(int x=1;x<q;x++)if(!(s>>x&1)){u r=s;for(int y=0;y<q;y++)if(s>>y&1)r|=1ull<<(x^y);n.insert(r);}cur=n;S[m-d].assign(n.begin(),n.end());}} // S[codim]
 vector<vector<vector<BS>>> A(g,vector<vector<BS>>(m+1));
 for(int i=0;i<g;i++)for(int k=0;k<=m;k++)for(u s:S[k]){BS b{};for(size_t w=0;w<V.size();w++)if(V[w][i]==0||(V[w][i]>0&&(s>>V[w][i]&1)))b[w/64]|=1ull<<(w%64);A[i][k].push_back(b);}
 u tot=0,miss=0;
 for(int O=1;O<1<<g;O++){vector<int> o;for(int i=0;i<g;i++)if(O>>i&1)o.push_back(i);int h=o.size();if(h>t)continue;int R=h==1?m:t-h;u T=0,M=0;
  function<void(int,int,const BS&)> rec=[&](int d,int r,const BS&b){if(r>(h-d)*m)return;
   if(d==h-1){for(auto&x:A[o[d]][r]){u z=0;for(int i=0;i<nw;i++)z|=b[i]&x[i];T++;M+=!z;}return;}
   for(int k=0;k<=min(m,r);k++)for(auto&x:A[o[d]][k]){BS n;for(int i=0;i<nw;i++)n[i]=b[i]&x[i];rec(d+1,r-k,n);}};
  BS e;e.fill(~0ull);if(V.size()%64)e[nw-1]=(1ull<<(V.size()%64))-1;rec(0,R,e);tot+=T;miss+=M;}
 printf("  %llu normal-space patterns, %llu missed%s\n",tot,miss,drop>=0?"  (control: one word removed)":"");}

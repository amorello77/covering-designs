// check_blocks file v k t : reads blocks only, tests EVERY t-subset of 1..v
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u;
const int W=80; u pt[256][W]; int v,k,t,nw; u long total=0,missed=0;
void rec(int s,int d,const u*c){ if(d==t-1){for(int p=s;p<v;p++){u o=0;for(int i=0;i<nw;i++)o|=c[i]&pt[p][i];total++;missed+=!o;}return;}
 for(int p=s;p<=v-(t-d);p++){u n[W];for(int i=0;i<nw;i++)n[i]=c[i]&pt[p][i];rec(p+1,d+1,n);} }
int main(int c,char**a){v=atoi(a[2]);k=atoi(a[3]);t=atoi(a[4]);ifstream f(a[1]);string l;int b=0;
 while(getline(f,l)){istringstream s(l);int x;set<int>S;while(s>>x)S.insert(x);if(S.empty())continue;if((int)S.size()!=k||*S.begin()<1||*S.rbegin()>v){puts("BAD BLOCK");return 1;}for(int y:S)pt[y-1][b/64]|=1ull<<(b%64);if(++b>W*64){puts("too many");return 1;}}
 nw=(b+63)/64;u n[W];for(auto&x:n)x=~0ull;rec(0,0,n);printf("%s: %d blocks, %llu subsets, %llu missed\n",a[1],b,(u)total,(u)missed);}

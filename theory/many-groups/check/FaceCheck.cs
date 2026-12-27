// FaceCheck.cs. Zero means full only in a word. Subspaces use a 15-bit mask
// of their NONZERO members. Vectors are integers 1..15, addition is XOR.
// PowerShell 7: Add-Type -Path ./FaceCheck.cs -CompilerOptions '/optimize'
// [FaceCheck]::Main()   (or compile as a .NET 8 console program)
using System;
using System.Numerics;
using System.Collections.Generic;
using System.Linq;
using System.Threading.Tasks;
public class FaceCheck {
    static int pop(int a) => BitOperations.PopCount((uint)a);
    static int index(int a) => BitOperations.TrailingZeroCount((uint)a);
    static int bit(int x) => 1<<(x-1);
    static int[] points = Enumerable.Range(1,15).ToArray();
    static List<int[]> group = new List<int[]>();
    static int[] spaces;
    static int[][] lines;
    static int[][] blocked;
    static int[] first,choices;
    const int All = (1<<30)-1;
    static void Init(){
        // Every ordered basis gives one simultaneous change of normal coordinates.
        foreach(int a in points) foreach(int b in points)
        foreach(int c in points) foreach(int d in points){
            int[] t = new int[16];
            for(int i=1;i<16;i++)
                t[i]=((i&1)>0?a:0)^((i&2)>0?b:0)^((i&4)>0?c:0)^((i&8)>0?d:0);
            if(t.Distinct().Count()==16)group.Add(t);
        }
        if(group.Count!=20160)throw new Exception();
        // Enumerate all subspaces independently of their chosen basis.
        var S=new HashSet<int>[5];
        for(int i=0;i<=4;i++)S[i]=new HashSet<int>();
        S[0].Add(0);
        for(int i=0;i<4;i++)foreach(int v in S[i])foreach(int x in points)
        if((v&bit(x))==0){
            int w=v|bit(x);
            for(int a=v;a!=0;a&=a-1)w|=bit((index(a)+1)^x);
            S[i+1].Add(w);
        }
        if(!S.Select(s=>s.Count).SequenceEqual(new[]{1,15,35,15,1}))throw new Exception();
        spaces=S[1].Concat(S[2]).ToArray();
        lines=points.Select(x=>S[2].Where(p=>(p&bit(x))!=0).ToArray()).ToArray();
        var rows=new List<(int p,int a,int b)>();
        for(int i=0;i<=4;i++)for(int j=4-i;j<=4;j++)
        foreach(int p in S[i])foreach(int a in S[j])foreach(int b in S[8-i-j])
            if((p&a&b)==0)rows.Add((p,a,b));
        if(rows.Count!=12483)throw new Exception();
        Console.WriteLine("normal triples missed by diagonals: "+rows.Count);
        // For the necessary-condition test use dim N_i=1,2 only.
        var R=rows.Where(t=>pop(t.p)==1||pop(t.p)==3).ToArray();
        first=R.Select(t=>t.p).ToArray();
        choices=R.Select(t=>t.a|(t.b<<15)).ToArray();
        blocked=new int[256][];
        foreach(int a in points)foreach(int b in points)
            blocked[16*a+b]=R.Select(t=>((t.a&bit(a))!=0&&(t.b&bit(b))!=0)?1:0).ToArray();
        Console.WriteLine("rows used: "+R.Length);
    }
    // One word full at i is coded 16*a+b with nonzero normals (a,b).
    // P is its sorted first projection over all such words. No rank filter.
    static int Code(int[] tuple){
        int val=0;foreach(int x in tuple)val=16*val+x;return val;
    }
    static IEnumerable<int[]> Projections(int[] p,int pos,int start){
        if(pos==p.Length){yield return (int[])p.Clone();yield break;}
        for(int a=start;a<=15;a++){
            p[pos]=a;
            foreach(var v in Projections(p,pos+1,a))yield return v;
        }
    }
    static void Pairs(int[] p,List<int[]> stab,int pos,int[] w,bool[] seen,List<int[]> output){
        if(pos<w.Length){
            int start=(pos>0 && p[pos]==p[pos-1])?(w[pos-1]&15)+1:1;
            for(int b=start;b<=15;b++){
                w[pos]=16*p[pos]+b;
                Pairs(p,stab,pos+1,w,seen,output);
            }
            return;
        }
        int key=0;
        foreach(int v in w)key=key*16+(v&15);
        if(seen[key])return;
        output.Add((int[])w.Clone());
        int[] tmp=new int[w.Length];
        foreach(var t in stab){
            for(int j=0;j<w.Length;j++)tmp[j]=16*t[w[j]>>4]+t[w[j]&15];
            Array.Sort(tmp);
            key=0;foreach(int v in tmp)key=key*16+(v&15);
            seen[key]=true;
        }
    }
    // For each first normal space P, restrict the options of a sole
    // remaining word with first normal in P. 0 mask forces >=2 words.
    int[] allowed=new int[32768];
    int required, budget;
    bool survives(int[] fixedWords,int total){
        budget=total-fixedWords.Length;
        foreach(int p in spaces)allowed[p]=All;
        for(int t=0;t<first.Length;t++){
            bool hit=false;
            foreach(int v in fixedWords)if(blocked[v][t]!=0){hit=true;break;}
            if(!hit)allowed[first[t]]&=choices[t];
        }
        int optional=0;
        for(int j=0;j<15;j++)if(allowed[1<<j]==All)optional|=1<<j;
        required=15-budget;
        return search(0,optional,0);
    }
    // Enumerate the missing set M of first normals. A plane with residual
    // tests cannot be entirely missing. All bits not in M count as present
    // when testing that particular M, including those still eligible to drop.
    bool search(int M,int eligible,int size){
        if(size>=required){
            int extra=size-required;
            for(int j=0;j<15&&extra>=0;j++)if((M&(1<<j))==0){
                int options=allowed[1<<j];
                foreach(int p in lines[j])if((p&~M)==(1<<j))options&=allowed[p];
                if(options==0)extra--;
            }
            if(extra>=0)return true;
        }
        while(eligible!=0 && size+pop(eligible)>=required){
            int b=eligible&-eligible;eligible-=b;
            int next=M|b, rem=eligible;bool ok=true;
            foreach(int p in lines[index(b)]){
                if(allowed[p]==All)continue;
                int m=p&~next;
                if(m==0){ok=false;break;}
                if((m&(m-1))==0)rem&=~m;
            }
            if(ok&&search(next,rem,size+1))return true;
        }
        return false;
    }
    static int[] Shift(int[] zs){
        // a_i=0, labels at the other positions are the first two unused indices.
        int[] other=Enumerable.Range(0,16).Except(zs).Take(2).ToArray();
        return zs.Select(z=>16*(z^other[0])+(z^other[1])).ToArray();
    }
    public static void Main(){
        Init();
        var check=new FaceCheck();int controls=0;
        for(int k=3;k<=5;k++)foreach(var t in group.Take(32)){
            var A=Shift(t.Take(k).ToArray());
            if(!check.survives(A,16)||check.survives(A,15))throw new Exception("control failed");
            controls++;
        }
        Console.WriteLine("paired controls: "+controls);
        for(int k=3;k<=5;k++){
            var seen=new HashSet<int>();int total=0;
            foreach(var p in Projections(new int[k],0,1)){
                if(seen.Contains(Code(p)))continue;
                var stab=new List<int[]>();
                foreach(var t in group){
                    int[] a=p.Select(x=>t[x]).OrderBy(x=>x).ToArray();
                    seen.Add(Code(a));
                    if(a.SequenceEqual(p))stab.Add(t);
                }
                var data=new List<int[]>();
                Pairs(p,stab,0,new int[k],new bool[1<<(4*k)],data);
                Parallel.For(0,6,i=>{
                    var worker=new FaceCheck();
                    for(int j=i;j<data.Count;j+=6)
                        if(worker.survives(data[j],15))
                            throw new Exception("not excluded: "+string.Join(",",data[j]));
                });
                Console.WriteLine("P="+string.Join(",",p)+" cases="+data.Count+" survivors=0");
                total+=data.Count;
            }
            Console.WriteLine("k="+k+" total="+total+" survivors=0");
        }
    }
}

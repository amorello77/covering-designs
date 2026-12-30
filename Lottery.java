import java.nio.file.*;
import java.util.*;

// Lottery designs C(v,k,t,m): every m-subset must share at least t points with some block.
// Marks every such m-subset by its rank and counts the marks. When m = t this is an ordinary covering check.
public class Lottery {
    int v,k,t,m;
    long[][] choose = new long[101][21];
    long[] found;
    int[] row;
    boolean[] inBlock;
    int[] below; // below[p] = block points smaller than p

    // Choose "left" more points, all smaller than p, of which at least "need" must lie in the block.
    void mark(int p, int left, int need, long base) {
        if(need<=0){ fill(base, base+choose[p][left]); return; } // all remaining choices have consecutive ranks
        if(need>left || below[p]<need) return;
        if(need==left){ // every remaining point has to lie in the block
            for(int i=below[p]-1;i>=need-1;i--) mark(row[i], left-1, need-1, base+choose[row[i]][left]);
            return;
        }
        for(int q=p-1;q>=left-1;q--) mark(q, left-1, inBlock[q] ? need-1 : need, base+choose[q][left]);
    }
    void fill(long from, long to) {
        if(from>=to) return;
        int a=(int)(from>>>6), b=(int)((to-1)>>>6);
        long first=-1L<<(from&63), last=-1L>>>(63-((to-1)&63));
        if(a==b){ found[a]|=first&last; return; }
        found[a]|=first;
        for(int i=a+1;i<b;i++) found[i]=-1L;
        found[b]|=last;
    }
    void check(Path file) throws Exception {
        String name=file.getFileName().toString();
        int[] spec=Arrays.stream(name.replace(".txt","").split("[,=]")).mapToInt(Integer::parseInt).toArray();
        if(spec.length!=5)throw new Exception(name);
        v=spec[0];k=spec[1];t=spec[2];m=spec[3];
        if(v>100||t<1||t>m||m>20||m>v||t>k||k>v)throw new Exception(name);
        for(int i=0;i<=v;i++){
            choose[i][0]=1;
            for(int j=1;j<=Math.min(i,m);j++)choose[i][j]=Math.addExact(choose[i-1][j-1],choose[i-1][j]);
        }
        found=new long[Math.toIntExact((choose[v][m]+63)/64)];
        var seen=new HashSet<String>();
        for(String line:Files.readAllLines(file)){
            row=Arrays.stream(line.trim().split("\\s+")).mapToInt(s->Integer.parseInt(s)-1).distinct().sorted().toArray();
            if(row.length!=k || row[0]<0 || row[k-1]>=v || !seen.add(Arrays.toString(row)))
                throw new Exception(name+" malformed or duplicate block");
            inBlock=new boolean[v]; for(int p:row)inBlock[p]=true;
            below=new int[v+1]; for(int p=0;p<v;p++)below[p+1]=below[p]+(inBlock[p]?1:0);
            mark(v,m,t,0);
        }
        long covered=0;
        for(long b:found)covered+=Long.bitCount(b);
        if(covered!=choose[v][m] || seen.size()!=spec[4])throw new Exception(name+" count mismatch "+covered+" vs "+choose[v][m]);
        System.out.printf("%d,%d,%d,%d,%d,%d,PASS%n",v,k,t,m,seen.size(),covered);
    }
    public static void main(String[] args)throws Exception{
        var fs=Files.walk(Path.of(args[0])).filter(f->f.toString().endsWith(".txt")).sorted().toList();
        if(fs.isEmpty())throw new Exception("No designs");
        System.out.println("v,k,t,m,blocks,covered,validation");
        for(var f:fs)new Lottery().check(f);
    }
}

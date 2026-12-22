import java.nio.file.*;
import java.util.*;

// For each sorted (t-1)-prefix collect possible final points, then count all distinct tuples.
// Prefixes have ordinary dictionary order. No search state or original design is used.
public class Audit {
    int v,k,t;
    int[][] choose = new int[101][10];
    long[] low, high, suffixLow, suffixHigh;
    int[] block;
    void add(int start, int slots, int index, int min) {
        int offset = index + choose[v-min][slots];
        for(int j=start;j<k-slots;j++){
            int point=block[j];
            int next=offset-choose[v-point][slots];
            if(slots==1){
                low[next]|=suffixLow[j+1];
                high[next]|=suffixHigh[j+1];
            } else add(j+1,slots-1,next,point+1);
        }
    }
    void check(Path file) throws Exception {
        String name=file.getFileName().toString();
        int[] spec=Arrays.stream(name.replace(".txt","").split("[,=]")).mapToInt(Integer::parseInt).toArray();
        v=spec[0];k=spec[1];t=spec[2];
        if(spec.length!=5||spec[3]!=t||v>100||t<2||t>8||t>k||k>v)throw new Exception(name);
        for(int i=0;i<=v;i++){
            choose[i][0]=1;
            for(int j=1;j<=Math.min(i,t);j++)
                choose[i][j]=Math.addExact(choose[i-1][j],choose[i-1][j-1]);
        }
        low=new long[choose[v][t-1]]; high=new long[low.length];
        suffixLow=new long[k+1]; suffixHigh=new long[k+1];
        var seen=new HashSet<String>();
        for(String line:Files.readAllLines(file)){
            block=Arrays.stream(line.trim().split("\\s+")).mapToInt(s->Integer.parseInt(s)-1).sorted().toArray();
            if(block.length!=k || block[0]<0 || block[k-1]>=v || !seen.add(Arrays.toString(block)))
                throw new Exception(name+" malformed or duplicate block");
            for(int j=k-1;j>=0;j--){
                int p=block[j];
                if(j>0 && p==block[j-1])throw new Exception("Repeated point");
                suffixLow[j]=suffixLow[j+1]|(p<64 ? 1L<<p : 0);
                suffixHigh[j]=suffixHigh[j+1]|(p>=64 ? 1L<<(p-64) : 0);
            }
            add(0,t-1,0,0);
        }
        long total=0;
        for(int i=0;i<low.length;i++)total+=Long.bitCount(low[i])+Long.bitCount(high[i]);
        if(total!=choose[v][t] || seen.size()!=spec[4])throw new Exception(name+" count mismatch "+total+" vs "+choose[v][t]);
        System.out.printf("%d,%d,%d,%d,%d,PASS%n",v,k,t,seen.size(),total);
    }
    public static void main(String[] args)throws Exception{
        var fs=Files.walk(Path.of(args[0])).filter(f->f.toString().endsWith(".txt")).sorted().toList();
        if(fs.isEmpty())throw new Exception("No designs");
        System.out.println("v,k,t,blocks,covered,validation");
        for(var f:fs)new Audit().check(f);
    }
}

import java.nio.file.*;
import java.util.*;
class Direct {
    long[] found;
    int[][] c=new int[101][10];
    int[] row;
    void mark(int end,int d,int base){
        if(d==1){
            for(int i=0;i<end;i++){
                int p=base+row[i];
                found[p>>>6]|=1L<<(p&63);
            }
        }else for(int i=d-1;i<end;i++)mark(i,d-1,base+c[row[i]][d]);
    }
    void verify(Path p)throws Exception{
        int[] h=Arrays.stream(p.getFileName().toString().split("[,=.]")).limit(5).mapToInt(Integer::parseInt).toArray();
        int v=h[0],k=h[1],t=h[2];
        for(int i=0;i<=v;i++){
            c[i][0]=1;
            for(int j=1;j<=Math.min(i,t);j++)c[i][j]=Math.addExact(c[i-1][j-1],c[i-1][j]);
        }
        found=new long[(c[v][t]+63)/64];
        var lines=Files.readAllLines(p);
        if(lines.size()!=h[4])throw new Exception("row count");
        for(String line:lines){
            row=Arrays.stream(line.trim().split("\\s+")).mapToInt(s->Integer.parseInt(s)-1).distinct().sorted().toArray();
            if(row.length!=k||row[0]<0||row[k-1]>=v)throw new Exception("bad row");
            mark(k,t,0);
        }
        long covered=0;
        for(long b:found)covered+=Long.bitCount(b);
        if(covered!=c[v][t])throw new Exception("gap in "+p);
        System.out.printf("%d,%d,%d,%d,%d,PASS%n",v,k,t,lines.size(),covered);
    }
    public static void main(String[] args)throws Exception{
        System.out.println("v,k,t,blocks,covered,validation");
        for(var f:Files.walk(Path.of(args[0])).filter(x->x.toString().endsWith(".txt")).sorted().toList())new Direct().verify(f);
    }
}

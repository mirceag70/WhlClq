/* Exhaustive quartet extension certificate, with arbitrary C,D entries.
 * Inspired by reviewer r1 ext.c; this implementation groups identical
 * uncovered-row masks and checks every returned leaf by direct adjacency.
 * Input: 2880 ASCII bits, lexicographic (a,b,c,d), marking old blind points.
 * No injectivity is imposed on C or D. Equality rigidity forces A-injectivity,
 * so A indexes the four rows without loss of generality; B is injective.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static uint16_t blind[4][6][10], forbidden[16];
static int B[4], C[4], D[4];
static uint64_t count = 0, injective = 0, bc = 0, nodes = 0;
static int failed = 0;

static int valid_leaf(void) {
    int a,b,c,d,r;
    for(a=0;a<4;++a) for(b=0;b<6;++b) for(c=0;c<10;++c)
        for(d=0;d<12;++d) if(blind[a][b][c] & (1u<<d)) {
            int covered=0;
            for(r=0;r<4;++r)
                if(r!=a && B[r]!=b && C[r]!=c && D[r]!=d) covered=1;
            if(!covered) return 0;
        }
    return 1;
}

static void visit(int k) {
    int d,m,r;
    if(k==4) {
        int is_injective=1;
        if(!valid_leaf()) { fprintf(stderr,"Direct leaf check failed\n"); failed=1; return; }
        ++count;
        for(r=0;r<4;++r) for(m=r+1;m<4;++m)
            if(C[r]==C[m] || D[r]==D[m]) is_injective=0;
        injective+=is_injective;
        return;
    }
    for(d=0;d<12;++d) {
        int okay=1;
        D[k]=d; ++nodes;
        /* Only constraints whose final row has just been assigned can fail. */
        for(m=1<<k;m<(2<<k);++m) if(forbidden[m] & (1u<<d)) {
            int equal=1;
            for(r=0;r<k;++r) if((m & (1<<r)) && D[r]!=d) { equal=0; break; }
            if(equal) { okay=0; break; }
        }
        if(okay) visit(k+1);
        if(failed) return;
    }
}

int main(int argc,char**argv) {
    FILE* input;
    char bits[2881];
    int a,b,c,d,i=0,code,r;
    if(argc!=2 || !(input=fopen(argv[1],"rb"))) { fprintf(stderr,"Expected blind-set file\n"); return 1; }
    if(fread(bits,1,2881,input)!=2880 || ferror(input)) { fclose(input); return 2; }
    fclose(input);
    for(a=0;a<4;++a) for(b=0;b<6;++b) for(c=0;c<10;++c) for(d=0;d<12;++d) {
        char bit=bits[i++];
        if(bit!='0' && bit!='1') return 3;
        if(bit=='1') blind[a][b][c]|=(uint16_t)(1u<<d);
    }
    for(B[0]=0;B[0]<6;++B[0]) for(B[1]=0;B[1]<6;++B[1])
    for(B[2]=0;B[2]<6;++B[2]) for(B[3]=0;B[3]<6;++B[3]) {
        if(B[0]==B[1] || B[0]==B[2] || B[0]==B[3] || B[1]==B[2] || B[1]==B[3] || B[2]==B[3]) continue;
        for(code=0;code<10000;++code) {
            int rest=code, impossible=0;
            ++bc; memset(forbidden,0,sizeof(forbidden));
            for(r=0;r<4;++r) { C[r]=rest%10; rest/=10; }
            for(a=0;a<4 && !impossible;++a) for(b=0;b<6 && !impossible;++b)
            for(c=0;c<10;++c) if(blind[a][b][c]) {
                int mask=0;
                for(r=0;r<4;++r) if(r!=a && B[r]!=b && C[r]!=c) mask|=1<<r;
                if(!mask) { impossible=1; break; }
                forbidden[mask]|=blind[a][b][c];
            }
            if(!impossible) visit(0);
            if(failed) return 4;
        }
    }
    printf("{\"bc_pairs\":%llu,\"extensions\":%llu,\"cd_injective\":%llu,\"d_nodes\":%llu}\n",
           (unsigned long long)bc,(unsigned long long)count,
           (unsigned long long)injective,(unsigned long long)nodes);
    return 0;
}

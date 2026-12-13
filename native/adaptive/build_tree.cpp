// Build the certificate for W(7). Run the independent verify_adaptive_w7.py afterwards.
// Usage: ./build_tree > tree28.txt
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>
#include <vector>
using namespace std;

using Row = array<int,6>;
constexpr Row dim = {2,4,6,10,12,16};
constexpr int N = 92160, budget = 28;
Row row[N];
mt19937 rng(1);
int nodes=0, deepest=0, longest=0;
int tag[6][N], freq[6][N], maskval[6][N];

bool answer(int i,int x) {
    for(int j=0;j<6;++j) if(row[i][j]==row[x][j]) return false;
    return true;
}

int choose(const vector<int>& S,int depth) {
    const int left=budget-depth;
    const int size=int(S.size());
    // Axis-parallel lines already as long as the remaining budget.
    vector<pair<int,int>> lines;
    int stride=1;
    for(int j=5;j>=1;--j) {
        if(left>=2 && min(size,dim[j])>=left) {
            for(int x:S) {
                int id=x-stride*row[x][j];
                if(tag[j][id]!=nodes) {
                    tag[j][id]=nodes;
                    freq[j][id]=maskval[j][id]=0;
                }
                maskval[j][id]|=1<<row[x][j];
                if(++freq[j][id]==left) lines.emplace_back(j,id);
            }
        }
        stride*=dim[j];
    }
    // A child has one fewer query. At most one line per direction
    // can retain 'left' values there. Longer lines are impossible.
    auto feasible=[&](int test) {
        int count[2][6]{};
        for(auto [j,id]:lines) {
            int m=freq[j][id];
            int pos=m-((maskval[j][id]>>row[test][j])&1);
            for(int i=0;i<6;++i)
                if(i!=j && row[id][i]==row[test][i]) pos=0;
            if(pos>left || m-pos>left) return false;
            if(pos==left && ++count[1][j]>=2) return false;
            if(m-pos==left && ++count[0][j]>=2) return false;
        }
        return true;
    };
    int chosen=-1,score=0;
    auto try_query=[&](int i) {
        if(!feasible(i)) return;
        int n=0;
        for(int x:S) n+=answer(i,x);
        if(min(n,size-n)>score) {
            score=min(n,size-n);
            chosen=i;
        }
    };
    for(int t=0;t<256 && score<size/2;++t) try_query(rng()%N);
    if(!score)
        for(int i=0;i<N && score<size/2;++i) try_query(i);
    if(!score) {
        fprintf(stderr,"No feasible query at depth %d for %d states\n",depth,size);
        exit(1);
    }
    return chosen;
}

void emit(const vector<int>& S,int depth,bool zeros) {
    if(S.empty() || depth>budget) exit(2);
    if(S.size()==1) {
        printf("%d\n",-1-S.front());
        if(depth>deepest) deepest=depth,longest=0;
        if(depth==deepest) ++longest;
        return;
    }
    ++nodes;
    int q;
    if(zeros && depth<12) {
        int j=depth/2;
        q=depth%2;
        for(int i=1;i<6;++i) q=q*dim[i]+j%dim[i];
    } else q=choose(S,depth);
    printf("%d\n",q);
    vector<int> child[2];
    for(int x:S) child[answer(q,x)].push_back(x);
    emit(child[0],depth+1,zeros);
    emit(child[1],depth+1,false);
}

int main(int argc,char **argv) {
    if(argc>1) rng.seed(atoi(argv[1]));
    for(int i=0;i<N;++i) {
        int x=i;
        for(int j=5;j>=0;--j) {
            row[i][j]=x%dim[j];
            x/=dim[j];
        }
    }
    vector<int> S(N);
    iota(S.begin(),S.end(),0);
    emit(S,0,true);
    fprintf(stderr,"internal %d, depth %d, deepest leaves %d\n",nodes,deepest,longest);
}

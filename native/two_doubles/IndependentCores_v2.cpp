#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using Map=std::array<unsigned,4>;using Bits=std::vector<uint64_t>;
struct Q{Map b,c;std::array<uint64_t,4> foot{};unsigned cmask=0;};
void Need(bool b,const char* s){if(!b)throw std::runtime_error(s);}
unsigned Cover(const Q& q,unsigned a,unsigned b,unsigned c){unsigned n=0;for(unsigned r=0;r<4;++r)n+=r==a||q.b[r]==b||q.c[r]==c;return n;}
int main(int argc,char** argv){try{Need(argc==2,"Owner catalogue");std::ifstream in(argv[1]);Need(bool(in),"Input");std::string line;std::getline(in,line);uint64_t candidates=0,edges=0,dfs=0,prefixes=0;unsigned models=0,maximum=0,cliques=0;auto start=std::chrono::steady_clock::now();
    std::ofstream summary("independent_core_v2_models.csv");summary<<"model,candidates,edges,cliques\n";
    while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream s(line);unsigned id;Q own[2]{{{0,1,2,3},{0,0,1,2}}, {}};Need(bool(s>>id),"Id");for(auto& v:own[1].b)Need(bool(s>>v),"B");for(auto& v:own[1].c)Need(bool(s>>v),"C");++models;
        std::array<int,240> cap{};for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<10;++c)cap[(a*6+b)*10+c]=int(5-std::max(Cover(own[0],a,b,c),Cover(own[1],a,b,c)));
        std::vector<Q> list;
        for(unsigned b0=0;b0<6;++b0)for(unsigned b1=0;b1<6;++b1)for(unsigned b2=0;b2<6;++b2)for(unsigned b3=0;b3<6;++b3){Q q{{b0,b1,b2,b3},{}};unsigned bm=0;for(auto b:q.b)bm|=1u<<b;if(std::popcount(bm)!=4)continue;
            std::array<unsigned,4> domains{};bool baseok=true;
            for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<10;++c){unsigned covered=0;for(unsigned r=0;r<4;++r)covered+=r==a||q.b[r]==b;if(int(covered)>cap[(a*6+b)*10+c])baseok=false;}
            if(!baseok)continue;
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<10;++c)if(c!=0&&c!=3){bool ok=true;for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b){unsigned covered=0;for(unsigned t=0;t<4;++t)covered+=t==a||q.b[t]==b||t==r;if(int(covered)>cap[(a*6+b)*10+c])ok=false;}if(ok)domains[r]|=1u<<c;}
            std::function<void(unsigned,unsigned)> generate=[&](unsigned r,unsigned used){if(r==4){Q out=q;out.cmask=used;for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<10;++c){unsigned n=Cover(out,a,b,c);Need(int(n)<=cap[(a*6+b)*10+c],"Direct complete candidate prefix check");++prefixes;if(n>=3){unsigned bit=(a*6+b)*10+c;out.foot[bit/64]|=uint64_t(1)<<(bit%64);}}list.push_back(out);return;}unsigned choices=domains[r]&~used;while(choices){unsigned c=std::countr_zero(choices);choices&=choices-1;q.c[r]=c;generate(r+1,used|(1u<<c));}};generate(0,0);
        }
        unsigned n=unsigned(list.size()),words=(n+63)/64;maximum=std::max(maximum,n);candidates+=n;std::vector<Bits> graph(n,Bits(words));uint64_t modelEdges=0;
        for(unsigned i=0;i<n;++i)for(unsigned j=i+1;j<n;++j){bool ok=true;for(unsigned w=0;w<4;++w)if(list[i].foot[w]&list[j].foot[w])ok=false;if(ok){graph[i][j/64]|=uint64_t(1)<<(j%64);graph[j][i/64]|=uint64_t(1)<<(i%64);++modelEdges;}}
        edges+=modelEdges;unsigned modelCliques=0;
        std::function<void(unsigned,Bits,unsigned,unsigned)> find=[&](unsigned depth,Bits available,unsigned once,unsigned twice){++dfs;if(depth==4){++modelCliques;return;}unsigned count=0;for(auto w:available)count+=std::popcount(w);if(count<4-depth)return;
            for(unsigned word=0;word<words;++word)while(available[word]){unsigned bit=std::countr_zero(available[word]),v=word*64+bit;available[word]&=available[word]-1;Need((list[v].cmask&twice)==0,"Point-reservation triple-colour lemma");Bits next(words);for(unsigned w=0;w<words;++w)next[w]=available[w]&graph[v][w];find(depth+1,std::move(next),once|list[v].cmask,twice|(once&list[v].cmask));}
        };
        Bits full(words,~uint64_t(0));if(words&&n%64)full.back()=(uint64_t(1)<<(n%64))-1;find(0,std::move(full),0,0);cliques+=modelCliques;summary<<id<<','<<n<<','<<modelEdges<<','<<modelCliques<<'\n';summary.flush();Need(std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<240,"Self-deadline, not complete");
    }
    Need(models==139,"All owner models visited");Need(cliques==0,"No core expected");
    std::cout<<"INDEPENDENT_CORE_V2_RESULT {\"status\":\"PASS\",\"owner_models\":"<<models<<",\"full_quartet_candidates\":"<<candidates<<",\"maximum_candidates_per_model\":"<<maximum<<",\"compatibility_edges\":"<<edges<<",\"clique_DFS_nodes\":"<<dfs<<",\"four_quartet_cores\":"<<cliques<<",\"direct_candidate_prefix_checks\":"<<prefixes<<",\"exhausted_catalogue\":true,\"scope\":\"independent full-C-map enumeration and exact four-clique exclusion\"}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <vector>
using M=std::array<unsigned,4>;
void Need(bool b,const char* s){if(!b)throw std::runtime_error(s);}
unsigned AB(const M& p,unsigned a,unsigned b){unsigned result=0;for(unsigned r=0;r<4;++r)if(r==a||p[r]==b)result|=1u<<r;return result;}
bool Edge(const M& p,unsigned x,const M& q,unsigned y){for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)if(std::popcount(AB(p,a,b)&~(1u<<x))+std::popcount(AB(q,a,b)&~(1u<<y))>3)return false;return true;}
bool Domain(const M& p,unsigned row,unsigned colour){M ownerB{0,1,2,3},ownerC{0,0,1,2};for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b){unsigned owner=AB(ownerB,a,b);for(unsigned r=0;r<4;++r)if(ownerC[r]==colour)owner|=1u<<r;if(std::popcount(owner)+std::popcount(AB(p,a,b)|(1u<<row))>5)return false;}return true;}
int main(){try{auto started=std::chrono::steady_clock::now();std::vector<M> maps;for(unsigned code=0;code<1296;++code){unsigned v=code,used=0;M p{};bool ok=true;for(unsigned a=0;a<4;++a){p[a]=v%6;v/=6;used|=1u<<p[a];if(p[a]==2&&a!=3)ok=false;if(p[a]==3&&a!=2)ok=false;}if(ok&&std::popcount(used)==4)maps.push_back(p);}std::sort(maps.begin(),maps.end());Need(maps.size()==84,"All restricted maps by integer coding");
    std::array<std::array<unsigned,84>,84> cross{};std::array<std::array<unsigned,4>,84> domains{};for(unsigned i=0;i<84;++i){for(unsigned r=0;r<4;++r){domains[i][r]=252;for(unsigned c=0;c<2;++c)if(Domain(maps[i],r,c+1))domains[i][r]|=1u<<c;}for(unsigned j=0;j<84;++j)for(unsigned r=0;r<4;++r)for(unsigned s=0;s<4;++s)if(Edge(maps[i],r,maps[j],s))cross[i][j]|=1u<<(4*r+s);}
    std::vector<std::array<unsigned,3>> triples;for(unsigned i=0;i<84;++i)for(unsigned j=0;j<84;++j)if(cross[i][j]&(1u<<2))for(unsigned k=0;k<84;++k)if((cross[i][k]&(1u<<3))&&(cross[j][k]&(1u<<11)))triples.push_back({i,j,k});Need(triples.size()==1728,"All marked A0/2/3 models");
    uint64_t families=0,nodes=0;unsigned finished=0;bool found=false,complete=true;std::array<unsigned,5> answer{};std::array<int,20> saved{};
    std::ofstream summary("independent_blocks.csv");summary<<"block,families,nodes,found,complete\n";
    for(unsigned block=0;block<triples.size()&&!found&&complete;++block){auto t=triples[block];uint64_t before=families,beforeNodes=nodes;
        for(unsigned u=0;u<84&&!found&&complete;++u)for(unsigned v=u;v<84&&!found&&complete;++v){++families;std::array<unsigned,5> f{t[0],t[1],t[2],u,v};constexpr unsigned fixed=(1u<<0)|(1u<<6)|(1u<<11);unsigned left=((1u<<20)-1)&~fixed;std::array<unsigned,20> conflict{},allowed{};for(unsigned r=0;r<20;++r){allowed[r]=domains[f[r/4]][r%4];for(unsigned s=0;s<20;++s)if(r!=s&&(r/4==s/4||!(cross[f[r/4]][f[s/4]]&(1u<<(4*(r%4)+(s%4))))))conflict[r]|=1u<<s;}
            std::array<int,20> colour{};colour.fill(-1);
            std::function<bool(unsigned,unsigned)> solve=[&](unsigned remaining,unsigned used){++nodes;if(!remaining)return true;if((nodes&8191)==0&&std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count()>240){complete=false;return false;}if(!complete)return false;unsigned fresh=2+std::popcount(used&252),canonical=used|3;if(fresh<8)canonical|=1u<<fresh;unsigned chosen=20,best=9,bestDegree=0,choices=0;
                for(unsigned x=0;x<20;++x)if(remaining&(1u<<x)){unsigned forbidden=0,nb=conflict[x]&~remaining&left;while(nb){unsigned y=std::countr_zero(nb);nb&=nb-1;Need(colour[y]>=0,"Assigned-neighbour colour");forbidden|=1u<<unsigned(colour[y]);}unsigned options=allowed[x]&canonical&~forbidden,count=std::popcount(options),degree=std::popcount(conflict[x]&remaining);if(!count)return false;if(count<best||(count==best&&degree>bestDegree)){chosen=x;best=count;bestDegree=degree;choices=options;}}
                while(choices&&complete){unsigned c=std::countr_zero(choices);choices&=choices-1;colour[chosen]=int(c);if(solve(remaining&~(1u<<chosen),used|(1u<<c)))return true;}colour[chosen]=-1;return false;
            };
            if(solve(left,0)){found=true;answer=f;saved=colour;saved[0]=saved[6]=saved[11]=8;}
        }
        summary<<block<<','<<families-before<<','<<nodes-beforeNodes<<','<<found<<','<<complete<<'\n';summary.flush();if(!found&&complete)++finished;
    }
    uint64_t prefixes=0;if(found){std::array<M,6> bs{},cs{};bs[0]={0,1,2,3};cs[0]={0,0,1,2};for(unsigned g=0;g<5;++g){bs[g+1]=maps[answer[g]];for(unsigned a=0;a<4;++a){int x=saved[4*g+a];Need(x>=0&&x<=8,"Assigned colour");cs[g+1][a]=x==8?3:x<2?unsigned(x+1):unsigned(x+2);}}for(unsigned i=0;i<6;++i)for(unsigned j=i+1;j<6;++j)for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<10;++c){unsigned cov=0;for(unsigned g:{i,j})for(unsigned r=0;r<4;++r)cov+=r==a||bs[g][r]==b||cs[g][r]==c;Need(cov<=5,"Exact ABC witness verification");++prefixes;}std::ofstream out("independent_six_ABC.csv");out<<"group,a,b,c\n";for(unsigned g=0;g<6;++g)for(unsigned a=0;a<4;++a)out<<g+1<<','<<a+1<<','<<bs[g][a]+1<<','<<cs[g][a]+1<<'\n';}
    std::cout<<"INDEPENDENT_COLOUR_RESULT {\"status\":\"PASS\",\"restricted_Bmaps\":84,\"marked_Btriples\":"<<triples.size()<<",\"marked_blocks_exhausted\":"<<finished<<",\"Bfamilies_visited\":"<<families<<",\"colouring_DFS_nodes\":"<<nodes<<",\"found_ABC_family\":"<<(found?"true":"false")<<",\"exhausted_catalogue\":"<<(!found&&complete?"true":"false")<<",\"complete_flag\":"<<(complete?"true":"false")<<",\"explicit_class_capacity_pruning\":false,\"direct_ABCprefix_checks\":"<<prefixes<<",\"scope\":\"independent exact eight-colouring with named colour domains\"}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

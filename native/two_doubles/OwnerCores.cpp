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
using Map=std::array<unsigned,4>;
struct Group{Map b,c;};
void Need(bool b,const char* s){if(!b)throw std::runtime_error(s);}
bool PairC(const Map& p,const Map& q,unsigned x,unsigned y){for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b){unsigned mask=(1u<<x)|(1u<<(4+y));for(unsigned r=0;r<4;++r){if(r==a||p[r]==b)mask|=1u<<r;if(r==a||q[r]==b)mask|=1u<<(4+r);}if(std::popcount(mask)>5)return false;}return true;}
bool Allowed(const Group& owner,const Map& b,unsigned c,unsigned row){for(unsigned a=0;a<4;++a)for(unsigned v=0;v<6;++v){unsigned count=0;for(unsigned r=0;r<4;++r){count+=r==a||owner.b[r]==v||owner.c[r]==c;count+=r==a||b[r]==v||r==row;}if(count>5)return false;}return true;}
bool Base(const Group& owner,const Map& b){for(unsigned a=0;a<4;++a)for(unsigned v=0;v<6;++v)for(unsigned c=0;c<10;++c){unsigned count=0;for(unsigned r=0;r<4;++r){count+=r==a||owner.b[r]==v||owner.c[r]==c;count+=r==a||b[r]==v;}if(count>5)return false;}return true;}
int main(int argc,char** argv){try{Need(argc==2,"Owner catalogue path");auto start=std::chrono::steady_clock::now();std::ifstream in(argv[1]);Need(bool(in),"Catalogue");std::string line;std::getline(in,line);
    std::vector<Map> all;for(unsigned a=0;a<6;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<6;++c)for(unsigned d=0;d<6;++d){Map p{a,b,c,d};unsigned used=0;for(auto v:p)used|=1u<<v;if(std::popcount(used)==4)all.push_back(p);}
    uint64_t families=0,nodes=0;unsigned models=0,exhausted=0;bool found=false,complete=true;std::array<Group,6> result{};std::ofstream summaries("owner_core_summary.csv");summaries<<"model,Bmaps,Bfamilies,found\n";
    while(!found&&std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream s(line);unsigned id,twice,unused,specialCount;Group own[2]{{{0,1,2,3},{0,0,1,2}}, {}};Need(bool(s>>id),"Model id");for(auto& v:own[1].b)Need(bool(s>>v),"B");for(auto& v:own[1].c)Need(bool(s>>v),"C");Need(bool(s>>twice>>unused>>specialCount)&&twice==0,"Nonrepeated events model");++models;
        std::vector<unsigned> specials;for(auto q:own)for(auto c:q.c)if(c!=0&&c!=3&&std::find(specials.begin(),specials.end(),c)==specials.end())specials.push_back(c);Need(specials.size()==specialCount,"Special C count");std::sort(specials.begin(),specials.end());
        std::vector<Map> maps;for(auto b:all)if(Base(own[0],b)&&Base(own[1],b))maps.push_back(b);Need(maps.size()==unused,"Bmaps match catalogue");unsigned n=unsigned(maps.size());
        std::vector<std::array<unsigned,10>> domain(n);for(unsigned m=0;m<n;++m)for(auto c:specials)for(unsigned a=0;a<4;++a)if(Allowed(own[0],maps[m],c,a)&&Allowed(own[1],maps[m],c,a))domain[m][c]|=1u<<a;
        std::vector<std::vector<unsigned>> cross(n,std::vector<unsigned>(n));for(unsigned i=0;i<n;++i)for(unsigned j=0;j<n;++j)for(unsigned a=0;a<4;++a)for(unsigned b=0;b<4;++b)if(PairC(maps[i],maps[j],a,b))cross[i][j]|=1u<<(4*a+b);
        uint64_t before=families;std::array<unsigned,4> family{},answer{};std::array<int,16> colour{},saved{};
        auto test=[&](){++families;std::array<unsigned,16> graph{};for(unsigned i=0;i<4;++i)for(unsigned j=i+1;j<4;++j){unsigned es=cross[family[i]][family[j]];while(es){unsigned bit=std::countr_zero(es);es&=es-1;unsigned u=4*i+bit/4,v=4*j+bit%4;graph[u]|=1u<<v;graph[v]|=1u<<u;}}for(auto g:graph)if(!g)return;
            std::vector<unsigned> masks;for(auto c:specials){unsigned mask=0;for(unsigned g=0;g<4;++g)mask|=domain[family[g]][c]<<(4*g);if(std::popcount(mask)<2)return;masks.push_back(mask);}
            colour.fill(-1);std::vector<unsigned> free;for(unsigned c=0;c<10;++c)if(c!=0&&c!=3&&std::find(specials.begin(),specials.end(),c)==specials.end())free.push_back(c);
            std::function<bool(unsigned,unsigned)> match=[&](unsigned left,unsigned used){++nodes;if(!left)return true;unsigned v=16,degree=17;for(unsigned r=0;r<16;++r)if(left&(1u<<r)){unsigned d=std::popcount(graph[r]&left);if(d<degree){v=r;degree=d;}}if(!degree)return false;unsigned opts=graph[v]&left;while(opts){unsigned u=std::countr_zero(opts);opts&=opts-1;colour[v]=colour[u]=int(free[used]);if(match(left&~((1u<<v)|(1u<<u)),used+1))return true;}return false;};
            std::function<bool(unsigned,unsigned)> assign=[&](unsigned level,unsigned left){++nodes;if(level==specials.size())return match(left,0);unsigned vertices=masks[level]&left;while(vertices){unsigned v=std::countr_zero(vertices);vertices&=vertices-1;unsigned opts=graph[v]&vertices&left&masks[level];while(opts){unsigned u=std::countr_zero(opts);opts&=opts-1;colour[v]=colour[u]=int(specials[level]);if(assign(level+1,left&~((1u<<v)|(1u<<u))))return true;}}return false;};
            if(assign(0,65535)){found=true;answer=family;saved=colour;}
        };
        for(unsigned a=0;a<n&&!found&&complete;++a)for(unsigned b=a;b<n&&!found&&complete;++b)for(unsigned c=b;c<n&&!found&&complete;++c)for(unsigned d=c;d<n&&!found&&complete;++d){family={a,b,c,d};test();if(families%4096==0&&std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()>120)complete=false;}
        summaries<<id<<','<<n<<','<<families-before<<','<<found<<'\n';if(!found&&complete)++exhausted;
        if(found){result[0]=own[0];result[1]=own[1];for(unsigned g=0;g<4;++g){result[g+2].b=maps[answer[g]];for(unsigned a=0;a<4;++a)result[g+2].c[a]=unsigned(saved[4*g+a]);}}
        if(!complete)break;
    }
    uint64_t prefixes=0;if(found){std::ofstream rows("six_quartets_ABC.csv");rows<<"group,a,b,c\n";for(unsigned g=0;g<6;++g)for(unsigned a=0;a<4;++a)rows<<g+1<<','<<a+1<<','<<result[g].b[a]+1<<','<<result[g].c[a]+1<<'\n';for(unsigned i=0;i<6;++i)for(unsigned j=i+1;j<6;++j)for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<10;++c){++prefixes;unsigned cov=0;for(unsigned g:{i,j})for(unsigned r=0;r<4;++r)cov+=r==a||result[g].b[r]==b||result[g].c[r]==c;Need(cov<=5,"Independent direct ABC response");}}
    std::cout<<"OWNER_CORE_RESULT {\"status\":\"PASS\",\"owner_models_visited\":"<<models<<",\"owner_models_exhausted\":"<<exhausted<<",\"Bfamilies_tested\":"<<families<<",\"matching_nodes\":"<<nodes<<",\"found_six_quartets_ABC\":"<<(found?"true":"false")<<",\"exhausted_catalogue\":"<<(!found&&complete?"true":"false")<<",\"ABCpair_prefix_checks\":"<<prefixes<<",\"scope\":\"ABC necessary constraints; no D/E or quintets assigned\"}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

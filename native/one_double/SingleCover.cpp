#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <unordered_set>
#include <vector>
using M=std::array<unsigned,4>;
void Need(bool b,const char* s){if(!b)throw std::runtime_error(s);}
bool Pair(const M& p,unsigned x,const M& q,unsigned y){for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b){unsigned mask=(1u<<x)|(1u<<(4+y));for(unsigned r=0;r<4;++r){if(r==a||p[r]==b)mask|=1u<<r;if(r==a||q[r]==b)mask|=1u<<(4+r);}if(std::popcount(mask)>5)return false;}return true;}
bool Allowed(const M& b,unsigned c,unsigned row){M ownerB{0,1,2,3},ownerC{0,0,1,2};for(unsigned a=0;a<4;++a)for(unsigned v=0;v<6;++v){unsigned covered=0;for(unsigned r=0;r<4;++r){covered+=r==a||ownerB[r]==v||ownerC[r]==c;covered+=r==a||b[r]==v||r==row;}if(covered>5)return false;}return true;}
int main(){try{auto started=std::chrono::steady_clock::now();std::vector<M> maps;for(unsigned a=0;a<6;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<6;++c)for(unsigned d=0;d<6;++d){M p{a,b,c,d};unsigned used=0;bool ok=true;for(unsigned r=0;r<4;++r){used|=1u<<p[r];if(p[r]==2&&r!=3)ok=false;if(p[r]==3&&r!=2)ok=false;}if(ok&&std::popcount(used)==4)maps.push_back(p);}Need(maps.size()==84,"All restricted Bmaps");
    std::array<std::array<unsigned,84>,84> cross{};std::array<std::array<unsigned,2>,84> domains{};for(unsigned i=0;i<84;++i){for(unsigned c=1;c<=2;++c)for(unsigned a=0;a<4;++a)if(Allowed(maps[i],c,a))domains[i][c-1]|=1u<<a;for(unsigned j=0;j<84;++j)for(unsigned a=0;a<4;++a)for(unsigned b=0;b<4;++b)if(Pair(maps[i],a,maps[j],b))cross[i][j]|=1u<<(4*a+b);}
    std::vector<std::array<unsigned,3>> triples;for(unsigned i=0;i<84;++i)for(unsigned j=0;j<84;++j)if(cross[i][j]&(1u<<2))for(unsigned k=0;k<84;++k)if((cross[i][k]&(1u<<3))&&(cross[j][k]&(1u<<11)))triples.push_back({i,j,k});Need(triples.size()==1728,"All marked0/2/3 triples");
    uint64_t families=0,nodes=0,degreeRejected=0;unsigned finished=0;bool found=false,complete=true;std::array<unsigned,5> answer{};std::array<int,20> colours{},saved{};std::ofstream summary("marked_blocks.csv");summary<<"block,families,nodes,found,complete\n";
    for(unsigned block=0;block<triples.size()&&!found&&complete;++block){auto t=triples[block];uint64_t before=families,beforeNodes=nodes;
        for(unsigned u=0;u<84&&!found&&complete;++u)for(unsigned v=u;v<84&&!found&&complete;++v){++families;std::array<unsigned,5> family{t[0],t[1],t[2],u,v};std::array<unsigned,20> graph{};for(unsigned g=0;g<5;++g)for(unsigned h=g+1;h<5;++h){unsigned es=cross[family[g]][family[h]];while(es){unsigned bit=std::countr_zero(es);es&=es-1;unsigned x=4*g+bit/4,y=4*h+bit%4;graph[x]|=1u<<y;graph[y]|=1u<<x;}}
            constexpr unsigned fixed=(1u<<0)|(1u<<6)|(1u<<11);unsigned remaining=((1u<<20)-1)&~fixed;std::array<unsigned,2> dm{};for(unsigned c=0;c<2;++c)for(unsigned g=0;g<5;++g)dm[c]|=domains[family[g]][c]<<(4*g);colours.fill(-1);colours[0]=colours[6]=colours[11]=3;
            std::unordered_set<uint32_t> failed;
            std::function<bool(unsigned,unsigned,unsigned)> cover=[&](unsigned left,unsigned anon,unsigned special){++nodes;if(!left)return true;if((nodes&8191)==0&&std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count()>120){complete=false;return false;}if(!complete)return false;unsigned m=std::popcount(left),named=std::popcount(special),slots=anon+named;if(m>3*anon+2*named)return false;unsigned outside2=0,outside3=0,inside=0;for(unsigned r=0;r<20;++r)if(left&(1u<<r)){outside2+=r%4==2;outside3+=r%4==3;inside+=r%4<2;}unsigned maxTrip=std::min({anon,outside2,outside3,inside});if(m>2*slots+maxTrip)return false;uint32_t key=left|(anon<<20)|(special<<24);if(failed.contains(key))return false;unsigned x=20,degree=21;for(unsigned r=0;r<20;++r)if(left&(1u<<r)){unsigned d=std::popcount(graph[r]&left);if(d<degree){x=r;degree=d;}}
                unsigned neighbours=graph[x]&left;auto put=[&](unsigned mask,int colour,unsigned nextAnon,unsigned nextSpecial){for(unsigned r=0;r<20;++r)if(mask&(1u<<r))colours[r]=colour;return cover(left&~mask,nextAnon,nextSpecial);};
                if(anon){unsigned options=neighbours;while(options&&complete){unsigned y=std::countr_zero(options);options&=options-1;unsigned zs=graph[y]&options;while(zs&&complete){unsigned z=std::countr_zero(zs);zs&=zs-1;if(put((1u<<x)|(1u<<y)|(1u<<z),int(10-anon),anon-1,special))return true;}}}
                for(unsigned c=0;c<2&&complete;++c)if((special&(1u<<c))&&(dm[c]&(1u<<x))){unsigned opts=neighbours&dm[c];while(opts&&complete){unsigned y=std::countr_zero(opts);opts&=opts-1;if(put((1u<<x)|(1u<<y),int(c+1),anon,special&~(1u<<c)))return true;}if(put(1u<<x,int(c+1),anon,special&~(1u<<c)))return true;}
                if(anon){unsigned opts=neighbours;while(opts&&complete){unsigned y=std::countr_zero(opts);opts&=opts-1;if(put((1u<<x)|(1u<<y),int(10-anon),anon-1,special))return true;}if(put(1u<<x,int(10-anon),anon-1,special))return true;}
                failed.insert(key);return false;
            };
            if(cover(remaining,6,3)){found=true;answer=family;saved=colours;}else ++degreeRejected;
        }
        summary<<block<<','<<families-before<<','<<nodes-beforeNodes<<','<<found<<','<<complete<<'\n';summary.flush();if(!found&&complete)++finished;
    }
    uint64_t prefixChecks=0;if(found){std::array<M,6> bs{},cs{};bs[0]={0,1,2,3};cs[0]={0,0,1,2};for(unsigned g=0;g<5;++g){bs[g+1]=maps[answer[g]];for(unsigned a=0;a<4;++a){Need(saved[4*g+a]>=1&&saved[4*g+a]<=9,"Assigned C");cs[g+1][a]=unsigned(saved[4*g+a]);}}for(unsigned g=0;g<6;++g)for(unsigned h=g+1;h<6;++h)for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<10;++c){unsigned covered=0;for(unsigned k:{g,h})for(unsigned r=0;r<4;++r)covered+=r==a||bs[k][r]==b||cs[k][r]==c;++prefixChecks;Need(covered<=5,"Direct complete ABC response");}std::ofstream out("six_quartets_ABC.csv");out<<"group,a,b,c\n";for(unsigned g=0;g<6;++g)for(unsigned a=0;a<4;++a)out<<g+1<<','<<a+1<<','<<bs[g][a]+1<<','<<cs[g][a]+1<<'\n';}
    std::cout<<"SINGLE_COVER_RESULT {\"status\":\"PASS\",\"restricted_Bmaps\":84,\"marked_Btriples\":"<<triples.size()<<",\"marked_blocks_exhausted\":"<<finished<<",\"Bfamilies_visited\":"<<families<<",\"clique_cover_nodes\":"<<nodes<<",\"unsuccessful_families\":"<<degreeRejected<<",\"found_ABC_family\":"<<(found?"true":"false")<<",\"exhausted_catalogue\":"<<(!found&&complete?"true":"false")<<",\"complete_flag\":"<<(complete?"true":"false")<<",\"direct_ABCprefix_checks\":"<<prefixChecks<<",\"scope\":\"ABC-only necessary constraints, no D/E or quintets assigned\"}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <vector>
using Map=std::array<unsigned,4>;
struct Group{Map b,c;};
void Need(bool b,const char* s){if(!b)throw std::runtime_error(s);}
bool Compatible(const Group& p,const Group& q){for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<10;++c){unsigned count=0;for(unsigned r=0;r<4;++r){count+=r==a||p.b[r]==b||p.c[r]==c;count+=r==a||q.b[r]==b||q.c[r]==c;}if(count>5)return false;}return true;}
std::array<int,6> Events(const Group& q){std::array<int,6> t{};t.fill(-1);for(unsigned i=0;i<4;++i)for(unsigned j=i+1;j<4;++j)if(q.c[i]==q.c[j]){std::vector<unsigned> outside;for(unsigned r=0;r<4;++r)if(r!=i&&r!=j)outside.push_back(r);Need(outside.size()==2,"Outside pair");t[q.b[outside[0]]]=int(outside[1]);t[q.b[outside[1]]]=int(outside[0]);}return t;}
int main(){try{std::vector<Map> maps;for(unsigned a=0;a<6;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<6;++c)for(unsigned d=0;d<6;++d){Map p{a,b,c,d};unsigned mask=0;for(auto v:p)mask|=1u<<v;if(std::popcount(mask)==4)maps.push_back(p);}
    Group first{{0,1,2,3},{0,0,1,2}};auto e0=Events(first);
    std::ofstream out("owner_models.csv");out<<"model,b0,b1,b2,b3,c0,c1,c2,c3,events_twice,nonowner_Bmaps,owner_Csingles\n";
    uint64_t examined=0,compatible=0,noRepeated=0,withMaps=0;std::array<uint64_t,3> hist{};
    for(unsigned i=0;i<4;++i)for(unsigned j=i+1;j<4;++j){std::vector<unsigned> outside;for(unsigned r=0;r<4;++r)if(r!=i&&r!=j)outside.push_back(r);
        for(unsigned x:{1u,2u,4u})for(unsigned y:{1u,2u,4u,5u}){if(x==y||y==5&&x!=4)continue;if(x==4&&y==5){}else if(y==5)continue;Map cs{};cs[i]=cs[j]=3;cs[outside[0]]=x;cs[outside[1]]=y;
            for(auto b:maps){++examined;Group q{b,cs};if(!Compatible(first,q))continue;++compatible;auto e1=Events(q);unsigned twice=0;std::array<int,6> target{};target.fill(-1);for(unsigned v=0;v<6;++v){if(e0[v]>=0&&e1[v]>=0)++twice;else if(e0[v]>=0)target[v]=e0[v];else if(e1[v]>=0)target[v]=e1[v];}Need(twice<=2,"Two events per value");++hist[twice];if(twice)continue;++noRepeated;
                unsigned good=0;for(auto p:maps){bool ok=true;for(unsigned a=0;a<4;++a)if(target[p[a]]>=0&&unsigned(target[p[a]])!=a)ok=false;good+=ok;}
                withMaps+=good>0;std::set<unsigned> singles{1,2,x,y};out<<noRepeated;for(auto v:b)out<<','<<v;for(auto v:cs)out<<','<<v;out<<','<<twice<<','<<good<<','<<singles.size()<<'\n';
            }
        }
    }
    std::cout<<"DOUBLE_OWNER_RESULT {\"status\":\"PASS\",\"second_owner_models_examined\":"<<examined<<",\"compatible_owner_pairs\":"<<compatible<<",\"two_event_histogram\":["<<hist[0]<<','<<hist[1]<<','<<hist[2]<<"],\"zero_two_event_models\":"<<noRepeated<<",\"models_with_nonowner_Bmaps\":"<<withMaps<<",\"scope\":\"ABC owner-pair catalogue only, not W8separation\"}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

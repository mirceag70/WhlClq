#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using M=std::array<unsigned,4>;using Key=std::array<unsigned,8>;
void Need(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(int argc,char** argv){try{Need(argc==2,"Catalogue input");std::map<Key,unsigned> recorded;std::ifstream in(argv[1]);Need(bool(in),"Input");std::string line;std::getline(in,line);while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream s(line);unsigned id,twice,maps,singles;Key k{};Need(bool(s>>id),"Id");for(auto& x:k)Need(bool(s>>x),"Key");Need(bool(s>>twice>>maps>>singles)&&twice==0,"Scope");Need(recorded.emplace(k,maps).second,"No duplicate model key");}
    std::vector<M> bs;for(unsigned code=0;code<1296;++code){unsigned v=code;M b{};unsigned mask=0;for(auto& x:b){x=v%6;v/=6;mask|=1u<<x;}if(std::popcount(mask)==4)bs.push_back(b);}Need(bs.size()==360,"Complete integer-coded B injections");
    std::set<Key> found;uint64_t considered=0,prefixes=0;unsigned compatible=0;std::array<unsigned,3> counts{};
    M ownerB{0,1,2,3},ownerC{0,0,1,2};
    for(unsigned code=0;code<625;++code){unsigned v=code;M c{};std::array<unsigned,6> frequencies{};for(auto& x:c){x=1+v%5;v/=5;++frequencies[x];}if(frequencies[3]!=2)continue;bool valid=true;for(unsigned x:{1u,2u,4u,5u})if(frequencies[x]>1)valid=false;unsigned fresh=4;for(auto x:c)if(x>=4){if(x!=fresh)valid=false;++fresh;}if(!valid)continue;
        std::vector<unsigned> outside;for(unsigned a=0;a<4;++a)if(c[a]!=3)outside.push_back(a);Need(outside.size()==2,"Other singleton rows");
        for(auto b:bs){++considered;bool ok=true;for(unsigned a=0;a<4&&ok;++a)for(unsigned value=0;value<6&&ok;++value)for(unsigned colour=0;colour<10;++colour){unsigned mask=0;for(unsigned r=0;r<4;++r){if(r==a||ownerB[r]==value||ownerC[r]==colour)mask|=1u<<r;if(r==a||b[r]==value||c[r]==colour)mask|=1u<<(4+r);}++prefixes;if(std::popcount(mask)>5){ok=false;break;}}if(!ok)continue;++compatible;unsigned repeated=(b[outside[0]]==2||b[outside[0]]==3)+(b[outside[1]]==2||b[outside[1]]==3);++counts[repeated];if(repeated)continue;
            Key key{};for(unsigned a=0;a<4;++a){key[a]=b[a];key[a+4]=c[a];}Need(found.insert(key).second,"Unique generated key");Need(recorded.contains(key),"Full canonical key present");
            std::array<int,6> target{};target.fill(-1);target[2]=3;target[3]=2;target[b[outside[0]]]=int(outside[1]);target[b[outside[1]]]=int(outside[0]);unsigned n=0;for(auto p:bs){bool allowed=true;for(unsigned a=0;a<4;++a)if(target[p[a]]>=0&&unsigned(target[p[a]])!=a)allowed=false;n+=allowed;}Need(n==recorded.at(key),"Independent Bmap count per key");
        }
    }
    Need(found.size()==recorded.size()&&found.size()==139,"Exact full-key equality");Need(considered==15120&&compatible==193,"Complete model totals");
    std::cout<<"CATALOGUE_AUDIT_RESULT {\"status\":\"PASS\",\"integer_Ccodes\":625,\"second_owner_models\":"<<considered<<",\"compatible_pairs\":"<<compatible<<",\"two_event_histogram\":["<<counts[0]<<','<<counts[1]<<','<<counts[2]<<"],\"full_keys_compared\":"<<found.size()<<",\"direct_pair_prefix_checks\":"<<prefixes<<",\"mismatches\":0}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>
using M=std::array<unsigned,4>;using Key=std::array<unsigned,12>;
void Need(bool b,const char* s){if(!b)throw std::runtime_error(s);}
unsigned Mask(const M& p,unsigned a,unsigned b){unsigned m=0;for(unsigned r=0;r<4;++r)if(r==a||p[r]==b)m|=1u<<r;return m;}
bool Scalar(const M& p,unsigned x,const M& q,unsigned y){for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b){unsigned n=0;for(unsigned r=0;r<4;++r){n+=r==x||r==a||p[r]==b;n+=r==y||r==a||q[r]==b;}if(n>5)return false;}return true;}
bool Nonmark(const M& p,unsigned x,const M& q,unsigned y){for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)if(std::popcount(Mask(p,a,b)&~(1u<<x))+std::popcount(Mask(q,a,b)&~(1u<<y))>3)return false;return true;}
bool OwnerDomain(const M& p,unsigned x,unsigned colour){M cb{0,0,1,2};for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b){unsigned n=0;for(unsigned r=0;r<4;++r){n+=r==a||r==b||cb[r]==colour;n+=r==a||p[r]==b||r==x;}if(n>5)return false;}return true;}
M Swap(M p){M q{};auto sw=[](unsigned x){return x<2?1-x:x;};for(unsigned a=0;a<4;++a)q[a]=sw(p[sw(a)]);return q;}
int main(){try{M ob{0,1,2,3},oc{0,0,1,2};std::vector<M> all,restricted;unsigned baseChecks=0;
    for(unsigned code=0;code<1296;++code){unsigned n=code,used=0;M p{};for(auto& x:p){x=n%6;n/=6;used|=1u<<x;}if(std::popcount(used)!=4)continue;all.push_back(p);bool base=true;for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned c=0;c<10;++c){unsigned owner=0;for(unsigned r=0;r<4;++r)owner+=r==a||ob[r]==b||oc[r]==c;if(owner+std::popcount(Mask(p,a,b))>5)base=false;++baseChecks;}bool point=true;for(unsigned a=0;a<4;++a){if(p[a]==2&&a!=3)point=false;if(p[a]==3&&a!=2)point=false;}Need(base==point,"Owner base caps iff two point restrictions");if(base)restricted.push_back(p);}
    std::sort(restricted.begin(),restricted.end());Need(all.size()==360&&restricted.size()==84,"Complete injections and restricted set");std::set<M> set(restricted.begin(),restricted.end());for(auto p:restricted)Need(set.contains(Swap(p)),"A/B0-1 swap closes restricted map set");
    uint64_t equivalent=0,domainCases=0,domainPrefixes=0;std::array<std::array<unsigned,84>,84> edges{};
    for(unsigned i=0;i<84;++i)for(unsigned j=0;j<84;++j)for(unsigned x=0;x<4;++x)for(unsigned y=0;y<4;++y){bool a=Scalar(restricted[i],x,restricted[j],y),b=Nonmark(restricted[i],x,restricted[j],y);Need(a==b,"Cpair cap versus off-mark AB condition");++equivalent;if(a)edges[i][j]|=1u<<(4*x+y);}
    for(auto p:restricted)for(unsigned row=0;row<4;++row)for(unsigned c=1;c<=2;++c){M colours{};unsigned fresh=4;for(unsigned r=0;r<4;++r)colours[r]=r==row?c:fresh++;bool direct=true;for(unsigned a=0;a<4;++a)for(unsigned b=0;b<6;++b)for(unsigned v=0;v<10;++v){unsigned covered=0;for(unsigned r=0;r<4;++r){covered+=r==a||ob[r]==b||oc[r]==v;covered+=r==a||p[r]==b||colours[r]==v;}if(covered>5)direct=false;++domainPrefixes;}Need(direct==OwnerDomain(p,row,c),"Named domain versus full ABC response");++domainCases;}
    std::set<Key> first,second,transformed;auto key=[&](unsigned i,unsigned j,unsigned k){Key out{};for(unsigned a=0;a<4;++a){out[a]=restricted[i][a];out[4+a]=restricted[j][a];out[8+a]=restricted[k][a];}return out;};
    for(unsigned middle:{0u,1u})for(unsigned i=0;i<84;++i)for(unsigned j=0;j<84;++j)if(edges[i][j]&(1u<<(4*middle+2)))for(unsigned k=0;k<84;++k)if((edges[i][k]&(1u<<(4*middle+3)))&&(edges[j][k]&(1u<<11))){auto out=key(i,j,k);if(middle==0){first.insert(out);Key sk{};for(unsigned g=0;g<3;++g){M p{};for(unsigned a=0;a<4;++a)p[a]=out[4*g+a];auto q=Swap(p);for(unsigned a=0;a<4;++a)sk[4*g+a]=q[a];}transformed.insert(sk);}else second.insert(out);}
    Need(first.size()==1728&&second.size()==1728&&second==transformed,"Full marked-key swap bijection");
    std::cout<<"NORMALIZATION_AUDIT_RESULT {\"status\":\"PASS\",\"owner_base_prefix_checks\":"<<baseChecks<<",\"restricted_Bmaps\":84,\"pair_criterion_equivalences\":"<<equivalent<<",\"named_domain_cases\":"<<domainCases<<",\"full_named_domain_prefix_checks\":"<<domainPrefixes<<",\"marked_keys_each_inner_A\":"<<first.size()<<",\"complete_swap_key_bijection\":true,\"mismatches\":0}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

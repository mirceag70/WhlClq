#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>
namespace ext {
using Q=std::array<std::array<unsigned,4>,2>;using Mask=std::array<uint64_t,4>;
struct Candidate{Q rows;Mask mask;};
inline Mask Footprint(const Q& q){Mask out{};for(unsigned a=0;a<4;++a)for(unsigned r=0;r<4;++r)for(unsigned s=0;s<4;++s)if(a!=r&&a!=s&&r!=s){const unsigned x=(a*6+q[0][r])*10+q[1][s];out[x/64]|=uint64_t(1)<<(x%64);}return out;}
inline bool Disjoint(const Mask& a,const Mask& b){return !((a[0]&b[0])|(a[1]&b[1])|(a[2]&b[2])|(a[3]&b[3]));}
inline std::vector<std::array<unsigned,4>> Injections(unsigned n){std::vector<std::array<unsigned,4>> out;for(unsigned a=0;a<n;++a)for(unsigned b=0;b<n;++b)if(b!=a)for(unsigned c=0;c<n;++c)if(c!=a&&c!=b)for(unsigned d=0;d<n;++d)if(d!=a&&d!=b&&d!=c)out.push_back({a,b,c,d});return out;}
inline const std::vector<Candidate>& All(){static const auto all=[](){std::vector<Candidate> out;out.reserve(1814400);for(auto b:Injections(6))for(auto c:Injections(10)){Q q{b,c};out.push_back({q,Footprint(q)});}return out;}();return all;}
struct Result{unsigned candidates=0;uint64_t edges=0;bool k4=false;std::array<Q,4> witness{};};
inline Result Check(const std::array<std::array<unsigned,4>,3>& b,const std::array<std::array<unsigned,4>,3>& c){Mask occupied{};for(unsigned i=0;i<3;++i){const auto m=Footprint(Q{b[i],c[i]});if(!Disjoint(occupied,m))throw std::runtime_error("Fixed model footprints overlap");for(unsigned k=0;k<4;++k)occupied[k]|=m[k];}
    std::vector<const Candidate*> candidates;for(const auto& q:All())if(Disjoint(q.mask,occupied))candidates.push_back(&q);Result out;out.candidates=unsigned(candidates.size());if(out.candidates>10000)throw std::runtime_error("Candidate memory gate");const unsigned n=out.candidates,words=(n+63)/64;std::vector<std::vector<uint64_t>> adj(n,std::vector<uint64_t>(words));
    for(unsigned i=0;i<n;++i)for(unsigned j=i+1;j<n;++j)if(Disjoint(candidates[i]->mask,candidates[j]->mask)){adj[i][j/64]|=uint64_t(1)<<(j%64);adj[j][i/64]|=uint64_t(1)<<(i%64);++out.edges;}
    for(unsigned i=0;i<n;++i)for(unsigned j=i+1;j<n;++j)if(adj[i][j/64]&(uint64_t(1)<<(j%64))){std::vector<uint64_t> common(words);for(unsigned k=0;k<words;++k)common[k]=adj[i][k]&adj[j][k];for(unsigned k=0;k<j/64;++k)common[k]=0;common[j/64]&=~uint64_t(0)<<(j%64);common[j/64]&=~(uint64_t(1)<<(j%64));
        for(unsigned k=j/64;k<words;++k)while(common[k]){const unsigned x=64*k+unsigned(std::countr_zero(common[k]));common[k]&=common[k]-1;for(unsigned w=k;w<words;++w){const uint64_t hits=adj[x][w]&common[w];if(hits){const unsigned y=64*w+unsigned(std::countr_zero(hits));out.k4=true;out.witness={candidates[i]->rows,candidates[j]->rows,candidates[x]->rows,candidates[y]->rows};return out;}}}}
    return out;
}
}

// Independent literal tail test and exact arithmetic stride-two signatures.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using Tail=std::array<unsigned,6>;using TailCode=std::array<uint64_t,2>;using FullCode=std::array<uint64_t,4>;
constexpr std::array<unsigned,6> sizes{4,6,10,12,16,18};constexpr unsigned Modulus=9699690;
void Need(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(int argc,char** argv){try{Need(argc==3,"Tail CSV, arithmetic0or1");bool arithmetic=std::stoul(argv[2])!=0;std::ifstream in(argv[1]);Need(bool(in),"Tail input");std::string line;std::getline(in,line);std::vector<Tail> probes;std::set<Tail> distinct;while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream stream(line);Tail r{};for(unsigned k=0;k<6;++k){Need(bool(stream>>r[k])&&r[k]>=1&&r[k]<=sizes[k],"Tail coordinate");--r[k];}Need(distinct.insert(r).second,"Distinct probes");probes.push_back(r);}Need(!probes.empty()&&probes.size()<=128,"Probe bound");std::vector<TailCode> codes;codes.reserve(829440);uint64_t empty=0,collisions=0;
    for(unsigned id=0;id<829440;++id){Tail x{};unsigned value=id;for(unsigned k=0;k<6;++k){x[k]=value%sizes[k];value/=sizes[k];}TailCode code{};for(unsigned r=0;r<probes.size();++r){bool adjacent=true;for(unsigned k=0;k<6;++k)if(probes[r][k]==x[k]){adjacent=false;break;}if(adjacent)code[r/64]|=uint64_t(1)<<(r%64);}empty+=!(code[0]|code[1]);codes.push_back(code);}std::sort(codes.begin(),codes.end());for(size_t i=1;i<codes.size();++i)collisions+=codes[i]==codes[i-1];Need(!empty&&!collisions,"Independent literal tail separation");codes.clear();codes.shrink_to_fit();
    uint64_t units=0,gcdCalls=0,arithmeticEmpty=0,arithmeticCollisions=0;std::vector<unsigned> positions;std::set<unsigned> positionSet;
    if(arithmetic){constexpr std::array<unsigned,8> primes{2,3,5,7,11,13,17,19};std::array<uint64_t,8> weights{};for(unsigned k=0;k<8;++k){unsigned factor=Modulus/primes[k],inverse=1;while(uint64_t(factor)*inverse%primes[k]!=1)++inverse;weights[k]=uint64_t(factor)*inverse;}
        std::ofstream out("positions.csv");out<<"tail_row,mod3,position\n";for(unsigned r=0;r<probes.size();++r)for(unsigned u=1;u<=2;++u){std::array<unsigned,8> residues{1,u,probes[r][0]+1,probes[r][1]+1,probes[r][2]+1,probes[r][3]+1,probes[r][4]+1,probes[r][5]+1};uint64_t value=0;for(unsigned k=0;k<8;++k)value+=weights[k]*residues[k];unsigned position=unsigned(value%Modulus);Need(position>0&&std::gcd(position,Modulus)==1&&positionSet.insert(position).second,"Distinct CRT unit position");for(unsigned k=0;k<8;++k)Need(position%primes[k]==residues[k],"Every CRT congruence");positions.push_back(position);out<<r<<','<<u<<','<<position<<'\n';}
        std::vector<FullCode> full;full.reserve(1658880);for(unsigned step=1;step<Modulus;++step)if(std::gcd(step,Modulus)==1){++units;unsigned u=step%3==1?2u:1u;FullCode signature{};for(unsigned r=0;r<probes.size();++r){unsigned index=2*r+u-1;Need(positions[index]%3!=step%3,"Other mod3 half is identically zero");bool response=std::gcd(positions[index]+2*step,Modulus)==1;++gcdCalls;if(response)signature[index/64]|=uint64_t(1)<<(index%64);}arithmeticEmpty+=!(signature[0]|signature[1]|signature[2]|signature[3]);full.push_back(signature);}Need(units==1658880,"Every W8 unit step");std::sort(full.begin(),full.end());for(size_t i=1;i<full.size();++i)arithmeticCollisions+=full[i]==full[i-1];Need(!arithmeticEmpty&&!arithmeticCollisions,"Exact arithmetic signatures all distinct and nonempty");
    }
    std::cout<<"VERIFY_TAIL_CRT_RESULT {\"status\":\"PASS\",\"tail_rows\":"<<probes.size()<<",\"tail_vertices\":829440,\"literal_tail_collisions\":"<<collisions<<",\"literal_tail_empty\":"<<empty<<",\"arithmetic_executed\":"<<(arithmetic?"true":"false")<<",\"unit_positions\":"<<positions.size()<<",\"unit_step_classes\":"<<units<<",\"exact_gcd_calls\":"<<gcdCalls<<",\"arithmetic_collisions\":"<<arithmeticCollisions<<",\"arithmetic_empty\":"<<arithmeticEmpty<<",\"scope\":\"Independent literal six-coordinate signatures; optional full CRT and gcd(i+2s,9699690) signatures for all1658880 units, identically-zero mod3 half omitted exactly\"}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

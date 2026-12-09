// Deliberately independent: no auxiliary generator/decoder/header code.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
int main(int argc,char** argv){try{auto require=[](bool b,const char* s){if(!b)throw std::runtime_error(s);};require(argc==2,"Auxiliary five-coordinate CSV");std::ifstream in(argv[1]);require(bool(in),"Independent auxiliary input");std::string line;std::getline(in,line);constexpr std::array<unsigned,5> dimensions{6,10,12,16,18};std::vector<std::array<unsigned,5>> rows;std::set<std::array<unsigned,5>> distinct;while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream s(line);std::array<unsigned,5> p{};for(unsigned k=0;k<5;++k){require(bool(s>>p[k])&&p[k]>0&&p[k]<=dimensions[k],"Independent finite coordinate");--p[k];}unsigned extra=0;require(!(s>>extra)&&distinct.insert(p).second,"Five fields/distinct observations");rows.push_back(p);}require(rows.size()==62,"Exactly62observations");std::vector<uint64_t> codes;uint64_t bits=0,empty=0;for(unsigned a=0;a<6;++a)for(unsigned b=0;b<10;++b)for(unsigned c=0;c<12;++c)for(unsigned d=0;d<16;++d)for(unsigned e=0;e<18;++e){uint64_t word=0;for(unsigned i=0;i<62;++i){auto p=rows[i];if(p[0]!=a&&p[1]!=b&&p[2]!=c&&p[3]!=d&&p[4]!=e)word|=uint64_t(1)<<i;++bits;}empty+=word==0;codes.push_back(word);}require(codes.size()==207360&&bits==12856320,"Entire independent auxiliary domain");std::sort(codes.begin(),codes.end());require(empty==0&&std::adjacent_find(codes.begin(),codes.end())==codes.end(),"Independent full auxiliary separator");std::cout<<"VERIFY_AUXILIARY_J62_RESULT {\"status\":\"PASS\",\"rows\":62,\"ALL_secrets\":207360,\"ALL_independent_scalar_bits\":"<<bits<<",\"collisions\":0,\"empty\":0,\"improved_W8_bound\":false,\"scope\":\"Independent standalone literal nested5-coordinate verification of AUXILIARYJ62 construction ONLY; noW8endpoint\"}\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

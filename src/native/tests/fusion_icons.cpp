// Portable tests for the same single-flight request machine and contour encoder used by the DLL.
#include "../src/FusionDemand.h"
#include "../src/FusionContours.h"
#include <cassert>
#include <iostream>
#include <unordered_set>
#include <vector>
using namespace AIE::Fusion;
struct Mock {
    bool available=true, complete=false;
    unsigned reads=0, pumps=0, keys=0; std::uint64_t rev=0; std::unordered_set<std::string> asked;
    bool Available() const {return available;}
    std::uint64_t Revision() const {return rev;}
    void Pump(){++pumps;}
    std::string Key(std::uint32_t id){++keys;return id==42 ? "" : std::to_string(id);}
    bool Read(const std::string& k,bool want,std::string& pix){
        ++reads;asked.insert(k); if (!complete) return false;
        if(want && k!="13") pix="}"+k;
        return true;
    }
};
int main(){
    {Mock m; m.available=false; Demand d; assert(d.Lookup(1,0,m)=="!" && !m.keys && !m.reads);}
    {Mock m; m.complete=true; Demand d; assert(d.Lookup(0,0,m).empty() && !m.keys);
     assert(d.Lookup(42,1,m).empty() && !m.reads); assert(d.Lookup(13,2,m).empty());
     assert(d.Lookup(0xFE012345,3,m)=="}"+std::to_string(0xFE012345));}
    {Mock m; Demand d; assert(d.Lookup(5000,0,m)=="?");
     for(unsigned i=1;i<=10000;i++)assert(d.Lookup(i,1+i/10,m)=="?");
     assert(m.asked.size()==1 && m.keys==1 && m.reads<=5);
     m.complete=true;++m.rev;assert(d.Lookup(9003,1200,m)=="}9003");
     assert(m.keys==2 && m.asked.size()==2);}
    {Mock m;Demand d;assert(d.Lookup(1,0,m)=="?");m.complete=true;
     assert(d.Lookup(1,40,m)=="?"); assert(d.Lookup(1,260,m)=="}1");}
    {Mock m;Demand d;assert(d.Lookup(1,0,m)=="?");m.complete=true;
     assert(d.Lookup(2,200000,m)=="}2");}
    {Mock m;Demand d;assert(d.Lookup(1,0,m)=="?");assert(d.Lookup(7,12001,m)=="!");
     const auto n=m.reads; assert(d.Lookup(8,19000,m)=="!" && m.reads==n);}
    {std::vector<Run> bad={{65,1,1,255}};assert(Contours(bad).empty()); bad={{1,1,64,255}};assert(Contours(bad).empty());
     bad={{0,0,1,256}};assert(Contours(bad).empty()); assert(Contours({}).empty());
     std::vector<Run> good={{0,0,64,255},{0,1,64,255}};auto r=Contours(good);assert(r.size()==11 && r[0]=='}' && r[2]=='~');
     good={{1,1,1,64},{2,1,1,255}};r=Contours(good);assert(!r.empty() && r.find('}',1)!=std::string::npos);}
    std::cout<<"PASS: provider absent; unknown/no art; high form IDs; 10,000 rapid visible changes, one request; no cross-row data; no-revision recovery; suspended viewport; timeout; contours.\n";
}

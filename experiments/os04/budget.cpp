#include <vector>
#include <cstdlib>
#include <iostream>
#include <chrono>
#include <random>
#include <sys/resource.h>
#include <algorithm>
#include <string>
struct Block{std::vector<float> data;unsigned tag;};
int main(int argc,char**argv){
 if(argc!=3)return 1;
 size_t gib=std::stoul(argv[1]);bool reuse=std::string(argv[2])=="reuse";
 if(gib!=4&&gib!=8&&gib!=12&&gib!=16)return 1;
 size_t cap=gib*4*1024*1024, cached=0, peak=0;
 std::vector<Block> live,pool;std::mt19937 rng(42);
 auto start=std::chrono::steady_clock::now();
 for(unsigned i=0;i<20000;i++){
 if(!live.empty()&&(live.size()>=64||rng()%2)){
 size_t k=rng()%live.size();auto b=std::move(live[k]);live[k]=std::move(live.back());live.pop_back();
 for(float v:b.data)if(v!=float(b.tag))return 2;
 size_t bytes=b.data.capacity()*sizeof(float);
 if(reuse&&bytes<=cap-cached){cached+=bytes;pool.push_back(std::move(b));peak=std::max(peak,cached);}
 }else{
 size_t n=1024*(1+rng()%64);Block b;
 if(reuse){auto it=std::find_if(pool.begin(),pool.end(),[&](const Block& x){return x.data.capacity()>=n;});
 if(it!=pool.end()){cached-=it->data.capacity()*sizeof(float);b=std::move(*it);*it=std::move(pool.back());pool.pop_back();}}
 b.tag=i%127;b.data.resize(n);std::fill(b.data.begin(),b.data.end(),float(b.tag));live.push_back(std::move(b));
 }
 if(cached>cap)return 3;
 }
 for(auto& b:live)for(float v:b.data)if(v!=float(b.tag))return 2;
 rusage r{};getrusage(RUSAGE_SELF,&r);
 std::cout<<"budget_gib="<<gib<<" reuse="<<reuse<<" cache_cap="<<cap<<" cache_peak="<<peak<<" rss_kib="<<r.ru_maxrss<<" elapsed_ms="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<" OK\n";
}

#include <cstdlib>
#include <dlfcn.h>
#include <string>
#include <vector>
#include <chrono>
#include <iostream>
#include <thread>
#include <sys/resource.h>
#include <algorithm>
int main(int argc,char** argv){
 const bool reuse=argc>1 && std::string(argv[1])=="reuse";
 Dl_info info{}; if(!dladdr(reinterpret_cast<void*>(&std::malloc),&info))return 4;
 std::cout<<"allocator="<<info.dli_fname<<" reuse="<<reuse<<"\n";
 std::vector<float*> pool[4];
 using C=std::chrono::steady_clock;
 std::vector<double> times;
 for(int trial=0;trial<8;trial++){
 auto start=C::now();std::vector<std::thread> workers;int errors[4]={};
 for(int t=0;t<4;t++)workers.emplace_back([&,t]{
 std::vector<float*> blocks;
 for(int i=0;i<256;i++){size_t n=1024u*(1+i%64);auto p=reuse && pool[t].size()>size_t(i)?pool[t][i]:static_cast<float*>(std::malloc(n*sizeof(float)));if(!p){errors[t]=1;break;}blocks.push_back(p);if(reuse && pool[t].size()<=size_t(i))pool[t].push_back(p);for(size_t j=0;j<n;j++)p[j]=float(j%16)*0.125f;}
 for(size_t i=0;i<blocks.size();i++){size_t n=1024u*(1+i%64);for(size_t j=0;j<n;j++)if(blocks[i][j]!=float(j%16)*0.125f)errors[t]=1;if(!reuse)std::free(blocks[i]);}
 });
 for(auto& w:workers)w.join();
 for(int e:errors)if(e)return 2;
 times.push_back(std::chrono::duration<double,std::milli>(C::now()-start).count());
 }
 for(auto& p:pool)for(auto b:p)std::free(b);
 std::sort(times.begin(),times.end());rusage r{};if(getrusage(RUSAGE_SELF,&r))return 3;
 std::cout<<"median_ms="<<(times[3]+times[4])/2<<" min_ms="<<times.front()<<" max_ms="<<times.back()<<" peak_rss_kib="<<r.ru_maxrss<<" minor_faults="<<r.ru_minflt<<" major_faults="<<r.ru_majflt<<"\n";
}

#include "topology_policy.cpp"
#include <chrono>
#include <thread>
#include <iostream>
#include <cmath>
#include <sched.h>
#include <cstdlib>
using Clock=std::chrono::steady_clock;
int main(){
 auto cpus=discover_cpus(); if(cpus.empty()) return 1;
 unsigned n=std::min<size_t>(4,cpus.size());
 auto physical=select_cpus(cpus,n);
 std::vector<int> fixed; for(unsigned i=0;i<n;i++) fixed.push_back(cpus[i].id);
 auto run=[&](const std::vector<int>& ids){
  auto start=Clock::now(); std::vector<std::thread> ts; std::vector<float> out(n); std::vector<int> errors(n);
  for(unsigned i=0;i<n;i++) ts.emplace_back([&,i]{
   if(!ids.empty()){cpu_set_t m; CPU_ZERO(&m); if(ids[i]>=CPU_SETSIZE){errors[i]=1;return;} CPU_SET(ids[i],&m); if(sched_setaffinity(0,sizeof(m),&m)){errors[i]=1;return;}}
   float s=0; for(int j=0;j<4000000;j+=4096){ float block=0; for(int k=j;k<std::min(j+4096,4000000);k++) block+=float(k%16)*0.125f; s+=block; } out[i]=s;
  });
  for(auto& t:ts)t.join();
  for(unsigned i=0;i<n;i++) if(errors[i]||out[i]!=3750000.0f) { std::cerr << "worker="<<i<<" affinity_error="<<errors[i]<<" actual="<<out[i]<<" expected=3750000\\n"; std::exit(2); }
  return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
 };
 std::vector<std::vector<int>> modes={{},fixed,physical};
 for(auto& m:modes) run(m);
 unsigned best=0; double score=1e100;
 for(unsigned i=0;i<3;i++){std::vector<double> v;for(int j=0;j<5;j++)v.push_back(run(modes[i]));std::sort(v.begin(),v.end());if(v[2]<score){score=v[2];best=i;}}
 modes.push_back(modes[best]); std::cout<<"adaptive_choice="<<best<<"\n";
 std::vector<double> results[4];
 for(int trial=0;trial<8;trial++)for(int k=0;k<4;k++){int i=(k+trial)%4;results[i].push_back(run(modes[i]));}
 for(int i=0;i<4;i++){auto& v=results[i];std::sort(v.begin(),v.end());std::cout<<"mode="<<i<<" median_ms="<<(v[3]+v[4])/2<<" min="<<v.front()<<" max="<<v.back()<<"\n";}
}

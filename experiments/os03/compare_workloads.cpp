#include "topology_policy.cpp"
#include <chrono>
#include <thread>
#include <iostream>
#include <cmath>
#include <sched.h>
#include <cstdlib>
#include <string>
using Clock=std::chrono::steady_clock;
int main(int argc,char** argv){
 const bool matrix=argc>1 && std::string(argv[1])=="matrix";
 const size_t count=matrix?1024*1024:8*1024*1024;
 std::vector<float> a(count,0.25f), b(count,0.5f);
 std::cout << "workload=" << (matrix?"matrix_vector":"stream") << "\n";
 auto cpus=discover_cpus(); if(cpus.empty()) return 1;
 unsigned n=std::min<size_t>(4,cpus.size());
 auto physical=select_cpus(cpus,n);
 std::vector<int> fixed; for(unsigned i=0;i<n;i++) fixed.push_back(cpus[i].id);
 auto run=[&](const std::vector<int>& ids){
  auto start=Clock::now(); std::vector<std::thread> ts; std::vector<float> out(n); std::vector<int> errors(n);
  for(unsigned i=0;i<n;i++) ts.emplace_back([&,i]{
   if(!ids.empty()){cpu_set_t m; CPU_ZERO(&m); if(ids[i]>=CPU_SETSIZE){errors[i]=1;return;} CPU_SET(ids[i],&m); if(sched_setaffinity(0,sizeof(m),&m)){errors[i]=1;return;}}
   float s=0;
   if(matrix){for(size_t row=i;row<1024;row+=n){float dot=0;for(size_t k=0;k<1024;k++)dot+=a[row*1024+k]*b[k];s+=dot;}}
   else {for(size_t k=i*count/n;k<(i+1)*count/n;k++)s+=a[k]+b[k];}
   out[i]=s;
  });
  for(auto& t:ts)t.join();
  for(unsigned i=0;i<n;i++){float expected=matrix?float((1024+n-1-i)/n)*128.0f:float((i+1)*count/n-i*count/n)*0.75f;
   if(errors[i]||out[i]!=expected){std::cerr<<"worker="<<i<<" actual="<<out[i]<<" expected="<<expected<<" affinity_error="<<errors[i]<<"\n";std::exit(2);}}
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

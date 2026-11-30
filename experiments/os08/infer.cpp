#include <dnnl.hpp>
#include <fstream>
#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <stdexcept>
#include <sys/resource.h>
#include <sched.h>
#include <omp.h>
using V=std::vector<float>;
int main(int argc,char**argv){try{
if(argc!=3)throw std::runtime_error("usage: infer weights.bin input.bin");
constexpr int I=784,H=128,O=10;
auto load=[](const char* path,size_t n){V v(n);std::ifstream f(path,std::ios::binary);if(!f.read(reinterpret_cast<char*>(v.data()),n*4)||f.peek()!=EOF)throw std::runtime_error("invalid FP32 file");for(float x:v)if(!std::isfinite(x))throw std::runtime_error("nonfinite");return v;};
auto w=load(argv[1],I*H+H+H*O+O),x=load(argv[2],I);V h(H),y(O),refh(H),ref(O);
cpu_set_t cp;CPU_ZERO(&cp);if(sched_getaffinity(0,sizeof(cp),&cp))return 2;omp_set_num_threads(std::max(1,std::min(4,CPU_COUNT(&cp))));
using namespace dnnl;engine e(engine::kind::cpu,0);stream s(e);primitive_attr attr;attr.set_fpmath_mode(fpmath_mode::strict);
auto layer=[&](V& in,float* weights,float* bias,V& out,bool relu){int k=in.size(),n=out.size();auto a=memory::desc({1,k},memory::data_type::f32,memory::format_tag::ab),b=memory::desc({k,n},memory::data_type::f32,memory::format_tag::ab),c=memory::desc({1,n},memory::data_type::f32,memory::format_tag::ab);auto op=matmul(matmul::primitive_desc(e,a,b,c,attr));op.execute(s,{{DNNL_ARG_SRC,memory(a,e,in.data())},{DNNL_ARG_WEIGHTS,memory(b,e,weights)},{DNNL_ARG_DST,memory(c,e,out.data())}});s.wait();for(int j=0;j<n;j++){out[j]+=bias[j];if(relu)out[j]=std::max(0.f,out[j]);}};
auto scalar=[](V& in,float* weights,float* bias,V& out,bool relu){for(size_t j=0;j<out.size();j++){double z=bias[j];for(size_t i=0;i<in.size();i++)z+=double(in[i])*weights[i*out.size()+j];out[j]=relu?std::max(0.f,float(z)):float(z);}};
scalar(x,w.data(),w.data()+I*H,refh,true);scalar(refh,w.data()+I*H+H,w.data()+I*H+H+H*O,ref,false);
std::vector<double> times;for(int r=-1;r<10;r++){auto t=std::chrono::steady_clock::now();layer(x,w.data(),w.data()+I*H,h,true);layer(h,w.data()+I*H+H,w.data()+I*H+H+H*O,y,false);double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();if(r>=0)times.push_back(ms);for(int j=0;j<O;j++)if(!std::isfinite(y[j])||std::abs(y[j]-ref[j])>1e-4*(1+std::abs(ref[j])))throw std::runtime_error("logit mismatch");}
std::sort(times.begin(),times.end());rusage u{};getrusage(RUSAGE_SELF,&u);std::cout<<"FP32 OK median_ms="<<times[5]<<" peak_rss_kib="<<u.ru_maxrss<<" class="<<std::max_element(y.begin(),y.end())-y.begin()<<"\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}

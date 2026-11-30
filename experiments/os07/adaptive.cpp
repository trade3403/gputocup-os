#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>
#include <dlfcn.h>
#include <cblas.h>
#include <dnnl.hpp>
#include <omp.h>
#include <sched.h>
#include <sys/sysinfo.h>
#include <stdexcept>
using V=std::vector<float>;
using Fn=decltype(&cblas_sgemm);
struct Lib { void* h; Fn gemm; void(*threads)(int); const char* name;
Lib(const char* path,const char* setter,const char* label):h(dlopen(path,RTLD_NOW|RTLD_LOCAL)),gemm(h?reinterpret_cast<Fn>(dlsym(h,"cblas_sgemm")):nullptr),threads(h?reinterpret_cast<void(*)(int)>(dlsym(h,setter)):nullptr),name(label){} };
int main(){
Lib ob("libopenblas.so.0","openblas_set_num_threads","openblas"), bl("libblis.so.4","bli_thread_set_num_threads","blis");
cpu_set_t cp; CPU_ZERO(&cp); if(sched_getaffinity(0,sizeof(cp),&cp)) return 1;
int cores=CPU_COUNT(&cp); if(cores<1)return 1;
using namespace dnnl; engine e(engine::kind::cpu,0); stream s(e);
for(int tier:{4,8,12,16}){size_t budget=size_t(tier)*1024*1024*1024/2;
for(int n:{1,128,512}){int m=n==1?512:n,k=512;
if((size_t(m)*k+size_t(k)*n+2*size_t(m)*n)*sizeof(float)>budget)return 2;
V a(m*k),b(k*n),c(m*n),ref(m*n);
for(size_t i=0;i<a.size();++i)a[i]=float(int(i%17)-8)/16;
for(size_t i=0;i<b.size();++i)b[i]=float(int(i%13)-6)/16;
for(int i=0;i<m;i++)for(int j=0;j<n;j++)for(int l=0;l<k;l++)ref[i*n+j]+=a[i*k+l]*b[l*n+j];
auto am=memory::desc({m,k},memory::data_type::f32,memory::format_tag::ab),bm=memory::desc({k,n},memory::data_type::f32,memory::format_tag::ab),cm=memory::desc({m,n},memory::data_type::f32,memory::format_tag::ab);
primitive_attr attr;attr.set_fpmath_mode(fpmath_mode::strict);
auto aa=memory(am,e,a.data()),bb=memory(bm,e,b.data()),cc=memory(cm,e,c.data());
double best=1e99;int bt=1;std::string winner; auto check=[&](){for(size_t i=0;i<c.size();i++)if(!std::isfinite(c[i])||std::abs(c[i]-ref[i])>1e-4)throw std::runtime_error("FP32 mismatch");};
auto measure=[&](const char* name,int t,auto run){std::vector<double> times;for(int r=-1;r<5;r++){auto start=std::chrono::steady_clock::now();run();double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();check();if(r>=0)times.push_back(ms);}std::sort(times.begin(),times.end());if(times[2]<best){best=times[2];winner=name;bt=t;}};
auto native=[&](){std::fill(c.begin(),c.end(),0);for(int i=0;i<m;i++)for(int l=0;l<k;l++)for(int j=0;j<n;j++)c[i*n+j]+=a[i*k+l]*b[l*n+j];};
measure("native",1,native);
auto blas=[&](Lib& lib){lib.gemm(CblasRowMajor,CblasNoTrans,CblasNoTrans,m,n,k,1,a.data(),k,b.data(),n,0,c.data(),n);};
for(int t:{1,2,4}){if(t>cores)continue;omp_set_num_threads(t);for(auto* lib:{&ob,&bl})if(lib->gemm&&lib->threads){lib->threads(t);measure(lib->name,t,[&](){blas(*lib);});}
auto op=matmul(matmul::primitive_desc(e,am,bm,cm,attr));measure("onednn",t,[&](){op.execute(s,{{DNNL_ARG_SRC,aa},{DNNL_ARG_WEIGHTS,bb},{DNNL_ARG_DST,cc}});s.wait();});}
omp_set_num_threads(bt);if(winner=="native")native();else if(winner=="onednn"){auto op=matmul(matmul::primitive_desc(e,am,bm,cm,attr));op.execute(s,{{DNNL_ARG_SRC,aa},{DNNL_ARG_WEIGHTS,bb},{DNNL_ARG_DST,cc}});s.wait();}else{auto& lib=winner=="openblas"?ob:bl;lib.threads(bt);blas(lib);}check();
std::cout<<"tier="<<tier<<" m="<<m<<" n="<<n<<" k="<<k<<" selected="<<winner<<" threads="<<bt<<" median_ms="<<best<<" GFLOPS="<<2.0*m*n*k/best/1e6<<" FP32 OK\n";
}}}

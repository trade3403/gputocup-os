#include <dnnl.hpp>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
int main(){
using namespace dnnl;
engine e(engine::kind::cpu,0);stream s(e);
for(int n:{1,128,512}){int m=n==1?512:n,k=512;std::vector<float>a(m*k),b(k*n),c(m*n),ref(m*n);
for(size_t i=0;i<a.size();i++)a[i]=float(int(i%17)-8)/16;
for(size_t i=0;i<b.size();i++)b[i]=float(int(i%13)-6)/16;
for(int i=0;i<m;i++)for(int j=0;j<n;j++)for(int l=0;l<k;l++)ref[i*n+j]+=a[i*k+l]*b[l*n+j];
auto am=memory::desc({m,k},memory::data_type::f32,memory::format_tag::ab);
auto bm=memory::desc({k,n},memory::data_type::f32,memory::format_tag::ab);
auto cm=memory::desc({m,n},memory::data_type::f32,memory::format_tag::ab);
primitive_attr attr;attr.set_fpmath_mode(fpmath_mode::strict);
auto pd=matmul::primitive_desc(e,am,bm,cm,attr);auto op=matmul(pd);
auto aa=memory(am,e,a.data()),bb=memory(bm,e,b.data()),cc=memory(cm,e,c.data());
std::vector<double> t;
for(int r=-1;r<5;r++){auto start=std::chrono::steady_clock::now();op.execute(s,{{DNNL_ARG_SRC,aa},{DNNL_ARG_WEIGHTS,bb},{DNNL_ARG_DST,cc}});s.wait();double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();if(r>=0)t.push_back(ms);for(size_t i=0;i<c.size();i++)if(!std::isfinite(c[i])||std::abs(c[i]-ref[i])>1e-4)return 2;}
std::sort(t.begin(),t.end());std::cout<<"onednn m="<<m<<" n="<<n<<" k="<<k<<" median_ms="<<t[2]<<" GFLOPS="<<2.0*m*n*k/t[2]/1e6<<" OK\n";
}}

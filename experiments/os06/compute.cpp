#include <cblas.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <dlfcn.h>
using V=std::vector<float>;
__attribute__((noinline,optimize("no-tree-vectorize"))) void scalar(const V&a,const V&b,V&c,int m,int n,int k){for(int i=0;i<m;i++)for(int j=0;j<n;j++){float s=0;for(int l=0;l<k;l++)s+=a[i*k+l]*b[l*n+j];c[i*n+j]=s;}}
void vec(const V&a,const V&b,V&c,int m,int n,int k){std::fill(c.begin(),c.end(),0);for(int i=0;i<m;i++)for(int l=0;l<k;l++)for(int j=0;j<n;j++)c[i*n+j]+=a[i*k+l]*b[l*n+j];}
int main(){Dl_info info{};if(dladdr(reinterpret_cast<void*>(cblas_sgemm),&info))std::cout<<"blas="<<info.dli_fname<<"\n";
for(int n:{1,128,512}){int m=n==1?512:n,k=512;V a(m*k),b(k*n),c(m*n),ref(m*n);for(size_t i=0;i<a.size();i++)a[i]=float(int(i%17)-8)/16;for(size_t i=0;i<b.size();i++)b[i]=float(int(i%13)-6)/16;scalar(a,b,ref,m,n,k);
for(int mode=0;mode<3;mode++){std::vector<double> t;for(int r=-1;r<5;r++){auto start=std::chrono::steady_clock::now();if(mode==0)scalar(a,b,c,m,n,k);else if(mode==1)vec(a,b,c,m,n,k);else if(n==1)cblas_sgemv(CblasRowMajor,CblasNoTrans,m,k,1,a.data(),k,b.data(),1,0,c.data(),1);else cblas_sgemm(CblasRowMajor,CblasNoTrans,CblasNoTrans,m,n,k,1,a.data(),k,b.data(),n,0,c.data(),n);double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();if(r>=0)t.push_back(ms);for(size_t i=0;i<c.size();i++)if(!std::isfinite(c[i])||std::abs(c[i]-ref[i])>1e-4){std::cerr<<"accuracy failure\n";return 2;}}std::sort(t.begin(),t.end());std::cout<<"m="<<m<<" n="<<n<<" k="<<k<<" mode="<<mode<<" median_ms="<<t[2]<<" GFLOPS="<<2.0*m*n*k/t[2]/1e6<<" OK\n";}}
}

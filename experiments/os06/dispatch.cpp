#include <immintrin.h>
#include <vector>
#include <cmath>
#include <iostream>
float scalar(const float*a,const float*b,size_t n){float s=0;for(size_t i=0;i<n;i++)s+=a[i]*b[i];return s;}
__attribute__((target("avx2"))) float avx2(const float*a,const float*b,size_t n){__m256 s=_mm256_setzero_ps();size_t i=0;for(;i+8<=n;i+=8)s=_mm256_add_ps(s,_mm256_mul_ps(_mm256_loadu_ps(a+i),_mm256_loadu_ps(b+i)));float v[8];_mm256_storeu_ps(v,s);float r=0;for(float x:v)r+=x;return r+scalar(a+i,b+i,n-i);}
int main(){__builtin_cpu_init();bool supported=__builtin_cpu_supports("avx2");for(size_t n:{1,7,8,9,511,512,513,4096}){std::vector<float>a(n),b(n);for(size_t i=0;i<n;i++){a[i]=float(int(i%17)-8)/16;b[i]=float(int(i%13)-6)/16;}float ref=scalar(a.data(),b.data(),n);float result=(supported?avx2:scalar)(a.data(),b.data(),n);if(!std::isfinite(result)||std::abs(ref-result)>1e-4)return 2;}std::cout<<"dispatch="<<(supported?"avx2":"scalar")<<" FP32 OK\n";}

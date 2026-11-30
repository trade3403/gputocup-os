#include <mpi.h>
#include <vector>
#include <algorithm>
#include <iostream>
#include <cstdlib>
int main(int argc,char**argv){
 MPI_Init(&argc,&argv);int rank,n;MPI_Comm_rank(MPI_COMM_WORLD,&rank);MPI_Comm_size(MPI_COMM_WORLD,&n);if(n!=2)MPI_Abort(MPI_COMM_WORLD,1);
 for(int bytes:{4096,65536,1048576}){
 std::vector<float> src(bytes/4),dst(bytes/4);for(size_t i=0;i<src.size();i++)src[i]=float(i%127)*0.125f;
 std::vector<double> times;
 for(int trial=-1;trial<5;trial++){
 MPI_Barrier(MPI_COMM_WORLD);double start=MPI_Wtime();
 for(int r=0;r<128;r++){char ack=1;if(rank==0){MPI_Send(src.data(),bytes/4,MPI_FLOAT,1,0,MPI_COMM_WORLD);MPI_Recv(&ack,1,MPI_CHAR,1,1,MPI_COMM_WORLD,MPI_STATUS_IGNORE);if(ack!=1)MPI_Abort(MPI_COMM_WORLD,2);}else{MPI_Recv(dst.data(),bytes/4,MPI_FLOAT,0,0,MPI_COMM_WORLD,MPI_STATUS_IGNORE);if(src!=dst)MPI_Abort(MPI_COMM_WORLD,3);MPI_Send(&ack,1,MPI_CHAR,0,1,MPI_COMM_WORLD);}}
 if(rank==0&&trial>=0)times.push_back(MPI_Wtime()-start);
 }
 if(rank==0){std::sort(times.begin(),times.end());double s=times[2];std::cout<<"bytes="<<bytes<<" median_ms="<<s*1000<<" MiB_s="<<bytes*128.0/1048576/s<<" roundtrip_us="<<s*1e6/128<<" OK\n";}
 }
 MPI_Finalize();
}

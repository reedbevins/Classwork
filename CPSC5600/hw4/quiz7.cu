// Question 2: the output is all 0s. This is because the hardware limit is 1024
// Question 3: The new code after the mult call checks for if the call fails and prints it


#include <iostream>
#include <fcntl.h>
#include <sys/file.h>

using namespace std;

__global__ void mult(int *a, int *b, int *c, int n){
    int index = threadIdx.x + blockIdx.x * blockDim.x;
    if(index < n)
        c[index] = a[index] * b[index];
}

__global__ void dif(int *c, int *d, int n){
    int index = threadIdx.x + blockIdx.x * blockDim.x;
    
    if(index < n)
        if(index == 0){
            d[0] = 0;
        } else {
            d[index] = c[index] - c[index - 1];
        }
}

int main(){
    int fd = open("/home/fac/lundeenk/gpu.lock", O_RDONLY);
    if (fd == -1 || flock(fd, LOCK_EX|LOCK_NB) == -1) {
        std::cout << "GPU is locked by another student--try again shortly" << std::endl;
        return EXIT_FAILURE;
    }
    int *a, *b, *c, *d;
    int *d_a, *d_b, *d_c, *d_d;

    const int THREADPERBLOCK = 2048;

    int n = 10000;
    int size = n * sizeof(int);

    cudaMalloc((void **) &d_a, size);
    cudaMalloc((void **) &d_b, size);
    cudaMalloc((void **) &d_c, size);
    cudaMalloc((void **) &d_d, size);

    a = (int*)malloc(size);
    b = (int*)malloc(size);
    c = (int*)malloc(size);
    d = (int*)malloc(size);

    for (int i = 0; i < n; i++)
    {
        a[i] = i + 1;
        b[i] = 2;
    }

    cudaMemcpy(d_a,a,size, cudaMemcpyHostToDevice);
    cudaMemcpy(d_b,b,size, cudaMemcpyHostToDevice);

    mult<<<(n + THREADPERBLOCK - 1) / THREADPERBLOCK, THREADPERBLOCK>>>(d_a, d_b, d_c, n);
    cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess) {
        printf("Kernel launch error: %s\n", cudaGetErrorString(err));
    }


    dif<<<(n + THREADPERBLOCK - 1) / THREADPERBLOCK, THREADPERBLOCK>>>(d_c,d_d, n);

    cudaMemcpy(d,d_d,size, cudaMemcpyDeviceToHost);

    for (int i = 0; i < 10; i++)
    {
        cout << d[i] << " ";
    }
    cout << endl;

    for(int i = n - 10; i < n; i++){
        cout << d[i] << " ";
    }
    
    free(a);
    free(b);
    free(c);
    free(d);
    cudaFree(d_a);
    cudaFree(d_b);
    cudaFree(d_c);
    cudaFree(d_d);

    
    close(fd);  // release the lock at the end of main
    return 0;
}
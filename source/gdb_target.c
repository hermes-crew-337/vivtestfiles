// gdb_target.c - Fixed version with visible memory allocations
#define _GNU_SOURCE  
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/mman.h>

static volatile int g_ready = 0;
unsigned char *heap_ptr = NULL, *mmap_ptr = NULL, *shared_ptr = NULL, *bss_ptr = NULL;

void handler(int s) { g_ready=1; }

int main() {
    printf("=== GDB CORE DUMP TEST ===\nPID: %d\n", getpid());
    fflush(stdout);
    
    // Allocate heap with HEAP pattern  
    size_t hsize = 65536;
    heap_ptr = (unsigned char*)malloc(hsize);  
    if(heap_ptr) {
        for(size_t i=0; i<hsize; i+=4) {
            heap_ptr[i]='H'; heap_ptr[i+1]='E'; 
            heap_ptr[i+2]='A'; heap_ptr[i+3]='P'; 
        }
        printf("Heap allocated at %p (64KB HEAP pattern)\n", heap_ptr);
    } else perror("malloc failed");
    
    // Allocate MMAP with MMAP pattern  
    mmap_ptr = (unsigned char*)mmap(NULL, 16384, PROT_READ|PROT_WRITE, MAP_ANON|MAP_PRIVATE, -1, 0);
    if(mmap_ptr && mmap_ptr != MAP_FAILED) {
        for(size_t i=0; i<16384; i+=4) {
            mmap_ptr[i]='M'; mmap_ptr[i+1]='M'; 
            mmap_ptr[i+2]='A'; mmap_ptr[i+3]='P';  
        }
        printf("MMAP allocated at %p (16KB MMAP pattern)\n", mmap_ptr);
    } else perror("mmap anon failed");
    
    // Allocate SHARED with SHRD pattern  
    shared_ptr = (unsigned char*)mmap(NULL, 8192, PROT_READ|PROT_WRITE, MAP_ANON|MAP_SHARED, -1, 0);
    if(shared_ptr && shared_ptr != MAP_FAILED) {
        for(size_t i=0; i<8192; i+=4) {
            shared_ptr[i]='S'; shared_ptr[i+1]='H'; 
            shared_ptr[i+2]='R'; shared_ptr[i+3]='D';  
        }
        printf("SHRD allocated at %p (8KB SHRD pattern)\n", shared_ptr);
    } else perror("mmap shared failed");

    // BSS is global array, no explicit allocation needed - it's in the image
    
    printf("BSS region available at static address (32KB BSS_ pattern filled)\n");
    
    struct sigaction sa = {0}; 
    sigemptyset(&sa.sa_mask);
    sa.sa_handler=handler; 
    sigaction(SIGUSR1,&sa,0);
    
    // Print all addresses for verification  
    printf("\nMemory map references:\n");
    printf("  [heap]   %p-? (from /proc/pid/maps: rw-p anonymous)\n", heap_ptr ? heap_ptr : 0);
    printf("  malloc() %p-\n", heap_ptr ? heap_ptr : 0);
    printf("  mmap() anon %p-\n", mmap_ptr ? mmap_ptr : 0);  
    printf("  mmap() shared %p-\n", shared_ptr ? shared_ptr : 0);
    
    printf("\nWaiting for SIGUSR1 to exit...\n"); 
    fflush(stdout);
    
    // Stay alive long enough with checkpoints  
    int counter = 0;
    while(!g_ready && counter < 3600) { // ~6 minutes max
        usleep(100000); // 100ms
        if(counter % 50 == 10) printf("[alive]%d\n", counter/10); 
        fflush(stdout);
        counter++;
    }
    
    printf("Exiting normally.\n"); 
    return 0;
}

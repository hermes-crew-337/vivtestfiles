// gdb_spawned_target.c
// Spawn target for standard GDB memory dumps via gcore or "generate-core-file"
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/mman.h>

static volatile int g_ready = 0;
volatile int g_checkpoint_counter = 0;

void *heap_ptr = NULL;
void *mmap_ptr = NULL;
void *shared_ptr = NULL;
static char bss_buffer[32 * 1024]; // 32KB in .bss

void fill_heap(void) {
    size_t size = 64 * 1024;
    char *mem = (char*)malloc(size);
    if (!mem) return;
    for(size_t i = 0; i < size; i += 4) {
        mem[i]   = 'H'; mem[i+1] = 'E';
        mem[i+2] = 'A'; mem[i+3] = 'P';
    }
    heap_ptr = mem;
}

void create_mmap_region(void) {
    size_t size = 16 * 1024;
    void *addr = mmap(NULL, size, PROT_READ | PROT_WRITE, 
                      MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (addr == MAP_FAILED) return;
    char *mem = (char*)addr;
    for(size_t i = 0; i < size; i += 4) {
        mem[i]   = 'M'; mem[i+1] = 'M'; 
        mem[i+2] = 'A'; mem[i+3] = 'P';
    }
    mmap_ptr = addr;
}

void create_shared_region(void) {
    size_t size = 8 * 1024;
    void *addr = mmap(NULL, size, PROT_READ | PROT_WRITE,
                      MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (addr == MAP_FAILED) return;
    char *mem = (char*)addr;  
    for(size_t i = 0; i < size; i += 4) {
        mem[i]   = 'S'; mem[i+1] = 'H'; 
        mem[i+2] = 'R'; mem[i+3] = 'D';
    }
    shared_ptr = addr;
}

void fill_bss(void) {
    for(size_t i = 0; i < sizeof(bss_buffer); i += 4) {
        bss_buffer[i]   = 'B'; bss_buffer[i+1] = 'S'; 
        bss_buffer[i+2] = 'S'; bss_buffer[i+3] = '_';
    }
}

void wait_for_attach_handler(int sig) { g_ready = 1; }

int main(int argc, char *argv[]) {
    pid_t parent_pid = getpid();
    
    printf("=== GDB Standard Memory Dump Test Target ===\n");
    printf("PID: %d\n", parent_pid);
    fflush(stdout);
    
    fill_heap(); create_mmap_region(); create_shared_region(); fill_bss();
    
    const char *payload = "standard_gdb_dump_test";
    if(argc > 1) payload = argv[1];
    
    printf("Memory regions created:\n");
    printf("  Heap: %p (64KB with HEAP pattern)\n", heap_ptr);
    printf("  MMAP anon: %p (16KB with MMAP pattern)\n", mmap_ptr);  
    printf("  Shared: %p (8KB with SHRD pattern)\n", shared_ptr);
    printf("  .bss: &bss_buffer @ %p (32KB with BSS__ pattern)\n", bss_buffer);
    
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = wait_for_attach_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGUSR1, &sa, NULL);
    
    printf("\nWaiting for GDB attach...\n");
    printf("Spawn gdb with: gdb -p %d\n", parent_pid);
    printf("In GDB use: generate-core-file <filename>\n");
    printf("Or gcore %d (procps required)\n", parent_pid);
    fflush(stdout);
    
    int max_wait = 1200; volatile int elapsed = 0;
    while(elapsed < max_wait && !g_ready) {
        usleep(100000);
        elapsed++;
        if(elapsed % 360 == 0) printf("[TIMEOUT]%ds\n", elapsed/10);
        fflush(stdout);
    }
    
    printf(g_ready ? "Shutdown signal received.\n" : "Timeout reached after %ds.\n", elapsed*10);
    return 0;
}

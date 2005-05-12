#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

#define FILE_NAME "/mnt/huge/test"
//#define FILE_NAME "/dev/zero"

#define LENGTH (size_t)(5000ul* 1024ul * 1024ul)
#define PROTECTION (PROT_READ | PROT_WRITE)
#define FLAGS   MAP_SHARED

  inline int bsr(unsigned long long mask){
    long long ret;
    __asm__("bsrq %1,%0" : "=r"(ret) : "r"(mask));
    return (int)ret;
  }

int power2Index(size_t size){
  return bsr((unsigned long long)(size+15)-1)+1;
}

struct block{
  struct block* next;
};
/* 2^0 -> 2^63 */
struct block* power2Table[64];

void *base=NULL;
void *cur=NULL;
void *limit=NULL;
void init(){
    int fd;
    fd=open(FILE_NAME,O_CREAT|O_RDWR,0755);
    if(fd<0){
      perror("Open failed");
      exit(errno);
    }

    cur=base = (void *)mmap(0, LENGTH, PROTECTION, FLAGS, fd, 0);
    limit=(void *)((char *)base+LENGTH);
    
    if (errno != 0)
      {
	perror("mmap failed");
	exit (errno);
      }
}

void *calloc(size_t nmemb, size_t size){
  void *__libc_calloc(size_t,size_t);
  void *ptr=__libc_calloc(nmemb,size);
  printf("calloc ptr=0x%llx,nmemb=%lld,size=%lld\n",(long long)ptr,(long long)nmemb,(long long)size);
  return ptr;
}

void *malloc(size_t size){
  int index=power2Index(size);
  assert(0<=index && index<=63);
  struct block *freeList=power2Table[index];
  if(freeList!=NULL){
    power2Table[index]=freeList->next;
    return freeList;
  }
  size_t allocSize=(1<<index)+sizeof(long);
  assert(allocSize>=size+sizeof(long));
  void *ptr=cur;
  cur+=allocSize;
  if(cur>=limit){
    if(base==NULL){
      init();
      ptr=cur;
      cur+=allocSize;
    }
    else
      perror("malloc failed");
  }
  *(long *)ptr=index;
#if 0
  printf("malloc ptr=0x%llx, size=%d,index=%d\n",(long long)ptr,size,index);
#endif
  return (void *)((char *)ptr+sizeof(long));
}
void free(void *ptr){
#if 0
  printf("free ptr=0x%llx\n",(long long)ptr); fflush(stdout);
#endif
  struct block *freeList=(struct block*)ptr;
  long index= *(long *)((char *)ptr-sizeof(long));
  assert(0<=index && index<=63);
  freeList->next=power2Table[index];
  power2Table[index]=freeList;
}
void *realloc(void *ptr, size_t size){
  void *__libc_realloc(void *,size_t);
  printf("realloc ptr=0x%llx,size=%d\n",(long long)ptr,size);
  return __libc_realloc(ptr,size);
}

#ifdef MAIN
int main(){
  init();
}
#endif

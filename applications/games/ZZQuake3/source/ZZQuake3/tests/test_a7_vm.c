/* Differential of the actual bundled expanded-QVM interpreters, not a JIT. */
#include "vm_local.h"
#include "wire.h"
#include "port.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
unsigned q3_vm_us,q3_width;
static unsigned flags,stamp,syscalls;
static byte *active_data;
unsigned port_option(unsigned k){return k==OPTIONS?flags:0;}
unsigned zzq_us_now(void){return ++stamp;}
void VM_Debug(int level){(void)level;}
long qftolsse(float f){return lrintf(f);}
void QDECL Com_Error(int code,const char *fmt,...){fprintf(stderr,"unexpected VM error %d: %s\n",code,fmt);abort();}
void VM_BlockCopy(unsigned d,unsigned s,size_t n){assert(d+n<=4096&&s+n<=4096);memmove(active_data+d,active_data+s,n);}
static intptr_t syscall_stub(intptr_t *p){++syscalls;stamp+=1000;return p[0]+p[1]+42;}
static int words[128], n;
static intptr_t ips[128];
static void op(int a){words[n++]=a;}
static void imm(int a,int b){op(a);op(b);}
static int run(int threaded,byte *data,int prof){
 vm_t vm;memset(&vm,0,sizeof vm);vm.dataBase=data;vm.dataMask=4095;vm.dataAlloc=4096;
 vm.programStack=4096;vm.stackBottom=2048;vm.codeBase=(byte*)words;vm.codeLength=n;
 vm.instructionPointers=ips;vm.instructionCount=128;vm.systemCall=syscall_stub;
 int args[MAX_VMMAIN_ARGS]={0};active_data=data;flags=prof?OPT_VMPROFILE:0;stamp=q3_vm_us=syscalls=0;
 int v=threaded?VM_CallThreaded(&vm,args):VM_CallInterpreted(&vm,args);
 assert(vm.programStack==4096 && !vm.currentlyInterpreting);if(prof&&syscalls)assert(q3_vm_us<1000);
 return v;
}
static void check(int expect){byte a[4096]={0},b[4096]={0};int x=run(0,a,1),y=run(1,b,1);assert(x==expect&&y==x&&!memcmp(a,b,sizeof a));}
int main(void){
 /* arithmetic and memory side effects */
 n=0;imm(OP_ENTER,32);imm(OP_CONST,128);imm(OP_CONST,1234);op(OP_STORE4);imm(OP_CONST,128);op(OP_LOAD4);imm(OP_CONST,2);op(OP_MULI);imm(OP_LEAVE,32);check(2468);
 /* taken and untaken conditional branches, translated code word address */
 for(int taken=0;taken<2;taken++){n=0;imm(OP_ENTER,0);imm(OP_CONST,7);imm(OP_CONST,taken?7:8);op(OP_EQ);int target=n++;imm(OP_CONST,11);imm(OP_LEAVE,0);words[target]=n;imm(OP_CONST,22);imm(OP_LEAVE,0);check(taken?22:11);}
 /* native syscall: time spent inside it must be excluded from QVM timer */
 n=0;imm(OP_ENTER,80);imm(OP_CONST,8);imm(OP_ARG,8);imm(OP_CONST,-4);op(OP_CALL);imm(OP_LEAVE,80);check(53);
 /* internal function call via instruction pointer index */
 n=0;imm(OP_ENTER,16);imm(OP_CONST,7);op(OP_CALL);imm(OP_CONST,9);op(OP_ADD);imm(OP_LEAVE,16);ips[7]=n;imm(OP_ENTER,16);imm(OP_CONST,33);imm(OP_LEAVE,16);check(42);
 /* float conversions and math */
 n=0;imm(OP_ENTER,0);imm(OP_CONST,12);op(OP_CVIF);imm(OP_CONST,3);op(OP_CVIF);op(OP_DIVF);op(OP_CVFI);imm(OP_LEAVE,0);check(4);
 /* block copy */
 n=0;imm(OP_ENTER,0);imm(OP_CONST,128);imm(OP_CONST,444);op(OP_STORE4);imm(OP_CONST,256);imm(OP_CONST,128);imm(OP_BLOCK_COPY,4);imm(OP_CONST,256);op(OP_LOAD4);imm(OP_LEAVE,0);check(444);
 /* bounded randomized arithmetic and dispatch */
 unsigned rng=1234;for(unsigned i=0;i<10000;i++){rng=rng*1664525u+1013904223u;int a=(rng>>16)&255; rng=rng*1664525u+1013904223u;int b=1+((rng>>16)&255);n=0;imm(OP_ENTER,0);imm(OP_CONST,a);imm(OP_CONST,b);op(OP_MULI);imm(OP_CONST,b);op(OP_DIVI);imm(OP_CONST,31);op(OP_BXOR);imm(OP_LEAVE,0);check(a^31);}
 puts("A7 VM: 10007 differential cases, memory/branches/calls/syscall/float/block copy, exclusive syscall timing passed");return 0;
}

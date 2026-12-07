/* Exercise the actual ARM emitter and preflight on the host. No ARM execution here. */
#define ZZQ3_JIT_EMITTER_TEST
#include "vm_armv7l.c"
#include <assert.h>
#include <stdarg.h>
vm_t *currentVM;
int vm_debugLevel;
void QDECL Com_Printf(const char *fmt,...) {(void)fmt;}
void QDECL Com_Error(int code,const char *fmt,...) {va_list ap;va_start(ap,fmt);vfprintf(stderr,fmt,ap);va_end(ap);fprintf(stderr," error=%d\n",code);abort();}
void VM_BlockCopy(unsigned d,unsigned s,size_t n){(void)d;(void)s;(void)n;abort();}
void zzq3_heap_pressure(void){abort();}   /* B2a: only reached when the JIT allocation fails */
int __aeabi_idiv(int a,int b){return a/b;}
unsigned __aeabi_uidiv(unsigned a,unsigned b){return a/b;}
void __aeabi_idivmod(void){}
void __aeabi_uidivmod(void){}
void Q_strncpyz(char *d,const char *s,int n){snprintf(d,n,"%s",s);}
static intptr_t ip[80000];
static struct {vmHeader_t h;byte code[100000];} image;
static unsigned pos,n;
static void op(unsigned o){image.code[pos++]=o;n++;}
static void imm(unsigned o,unsigned v){op(o);for(unsigned j=0;j<4;j++)image.code[pos++]=v>>(8*j);}
static void init(void){memset(&image,0,sizeof image);pos=n=0;}
static void header(void){image.h.instructionCount=n;image.h.codeLength=pos;image.h.codeOffset=offsetof(typeof(image),code);image.h.dataOffset=image.h.codeOffset+pos;}
static void smoke(void){
 init();imm(OP_ENTER,32);imm(OP_CONST,7);imm(OP_CONST,5);op(OP_ADD);imm(OP_CONST,12);imm(OP_EQ,8);imm(OP_CONST,0);imm(OP_LEAVE,32);imm(OP_CONST,15);op(OP_CALL);op(OP_ARG);image.code[pos++]=8;imm(OP_CONST,-1);op(OP_CALL);imm(OP_LEAVE,32);imm(OP_CONST,0);imm(OP_ENTER,0);imm(OP_CONST,10);imm(OP_LEAVE,0);header();
}
static void compile(vm_t *vm){memset(vm,0,sizeof *vm);memcpy(vm->name,"test",5);vm->instructionCount=n;vm->instructionPointers=ip;vm->codeLength=pos;VM_Compile(vm,&image.h);assert(vm->compiled&&vm->codeBase&&vm->codeLength>0);}
int main(int argc,char **argv){
 assert(argc==2);vm_t vm;
 smoke();assert(jit_preflight(&image.h));
 image.h.codeLength--;assert(!jit_preflight(&image.h));image.h.codeLength++;
 image.code[0]=255;assert(!jit_preflight(&image.h));image.code[0]=OP_ENTER;
 /* literal conditional branch invalid */
 unsigned j=5+5+5+1+5+1;byte old=image.code[j];image.code[j]=255;assert(!jit_preflight(&image.h));image.code[j]=old;
 assert(jit_preflight(&image.h));compile(&vm);
 FILE *fp=fopen(argv[1],"wb");assert(fp);fwrite(vm.codeBase,1,vm.codeLength,fp);fclose(fp);
 printf("META %u %u %u %u %u %u %u\n",(unsigned)offsetof(vm_t,codeBase),(unsigned)offsetof(vm_t,dataBase),(unsigned)offsetof(vm_t,dataMask),(unsigned)(uintptr_t)ip,(unsigned)(uintptr_t)asmcall,(unsigned)(uintptr_t)ErrJump,n);
 printf("IP");for(unsigned k=0;k<n;k++)printf(" %u",(unsigned)ip[k]);puts("");
 vm.destroy(&vm);
 /* The static skip blocks must keep the same size across modules whose
    instruction counts straddle 65535. Inspect branch target within OP_CALL. */
 for(unsigned k=0;k<2;k++){
   init();imm(OP_ENTER,0);imm(OP_CONST,-1);op(OP_CALL);imm(OP_LEAVE,0);if(k){for(unsigned i=0;i<66000;i++)op(OP_POP);}header();compile(&vm);
   unsigned *w=(unsigned*)vm.codeBase;unsigned b=(unsigned)ip[2]/4+2; // cmp then BLT
   assert((w[b]&0xff000000u)==0xba000000u);
   unsigned target=b+2+(w[b]&0xffffffu);assert(target<(unsigned)ip[3]/4);
   assert(w[target]==MOV(R1,rPSTACK));
   vm.destroy(&vm);
 }
 puts("A9 emitter/preflight: valid, malformed and multi-module branch tests passed");return 0;
}

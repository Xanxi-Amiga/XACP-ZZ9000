#ifndef ZZQ3_PORT_H
#define ZZQ3_PORT_H
void Sys_Error(const char *, ...) __attribute__((noreturn));
unsigned zzq_us_now(void);
unsigned port_option(unsigned k);
void port_publish(unsigned k,unsigned v);
void port_perf(unsigned frames,unsigned gpu,unsigned copy,unsigned rpc,unsigned total,unsigned draw,unsigned tris,unsigned verts,unsigned drops,unsigned copied,unsigned deform,unsigned vm,unsigned xformed);
extern unsigned q3_deform_us, q3_vm_us;
void port_frame(unsigned addr, unsigned stride);
void port_frame_maybe(unsigned addr, unsigned stride);
int zz_rix_open(int,int,char*,int);
void gpu_begin(void);
void port_stage_begin(void);
void port_stage_end(void);
void gpu_poll(void);
void gpu_present(void);
int gpu_shutdown_safe(void);
void gpu_close(void);
void port_record_error(unsigned kind, const char *msg);
unsigned zzq3_soundtime(void);
unsigned zzq3_audio_lead(void);
unsigned zzq3_heap_room(void);
int port_music(unsigned op,const void *data,unsigned arg);
void port_rpc_stats(unsigned *ms,unsigned *calls);
void port_pak_stats(unsigned *requests,unsigned *bytes,unsigned *sized,unsigned *dir_bytes);
void zzq3_pak_hint(void *stream,unsigned pos,unsigned bytes);
int zzq3_music_start(const char *intro,const char *loop);
void zzq3_music_stop(void);
void zzq3_music_volume(float volume);
void zzq3_heap_pressure(void);
int port_bench_result(const char *result);
#endif

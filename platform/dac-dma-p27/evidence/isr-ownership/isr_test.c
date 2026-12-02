#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdatomic.h>
#include <sys/queue.h>
#define IRAM_ATTR
#define pdFALSE 0
#define pdTRUE 1
#define DAC_DMA_EOF_INTR 1u
#define DAC_DMA_TEOF_INTR 2u
typedef int BaseType_t;
typedef struct lldesc_s { unsigned length; unsigned char *buf; STAILQ_ENTRY(lldesc_s) qe; } lldesc_t;
typedef struct {void *buf; size_t buf_size,write_bytes;} dac_event_data_t;
struct handle;
typedef struct handle *dac_continuous_handle_t;
typedef bool (*callback)(dac_continuous_handle_t,const dac_event_data_t*,void*);
struct queue {unsigned count; lldesc_t *last;};
struct handle {
    atomic_bool is_cyclic,is_enabled,is_running,is_async;
    struct {size_t buf_size;} cfg;
    STAILQ_HEAD(chain,lldesc_s) head;
    struct queue *desc_pool;
    struct {callback on_convert_done,on_stop;} cbs;
    void *user_data;
};
static unsigned status,acks,gets,enters,exits,depth,full_checks,pops,pushes,done,stops,writes,yields;
static lldesc_t *finished;
static bool closed;
static uint32_t dac_dma_periph_intr_is_triggered(void){++acks;return status;}
static uintptr_t dac_dma_periph_intr_get_eof_desc(void){++gets;return (uintptr_t)finished;}
#define DESC_ENTER_CRITICAL_ISR() do {++enters;assert(depth++==0);} while(0)
#define DESC_EXIT_CRITICAL_ISR() do {++exits;assert(depth--==1);} while(0)
#define portYIELD_FROM_ISR() (++yields)
static int xQueueIsQueueFullFromISR(struct queue *q){++full_checks;return q->count==4;}
/* SDK target pointer is 32-bit; model receive count only, not host pointer copy. */
static int xQueueReceiveFromISR(struct queue *q,uint32_t *dummy,BaseType_t *wake){assert(q->count==4);--q->count;++pops;*dummy=0;*wake=pdFALSE;return pdTRUE;}
static int xQueueSendFromISR(struct queue *q,lldesc_t **d,BaseType_t *wake){assert(q->count<4);++q->count;++pushes;q->last=*d;*wake=pdTRUE;return pdTRUE;}
#include "remove.inc"
#include "body.inc"
static bool on_done(dac_continuous_handle_t h,const dac_event_data_t *e,void *ctx){
    assert(ctx==h&&depth==0&&e&&e->buf==finished->buf&&e->write_bytes==256&&e->buf_size==256);
    ++done;if(!closed)++writes;return false;
}
static bool on_stop(dac_continuous_handle_t h,const dac_event_data_t *e,void *ctx){assert(ctx==h&&!e&&!atomic_load(&h->is_running));++stops;return false;}
int main(void){
    unsigned cases=0,closed_mutations=0,disabled_mutations=0;
    for(unsigned bits=0;bits<4;++bits)for(unsigned cyclic=0;cyclic<2;++cyclic)
    for(unsigned enabled=0;enabled<2;++enabled)for(unsigned running=0;running<2;++running)
    for(unsigned gate=0;gate<2;++gate)for(unsigned registered=0;registered<2;++registered)
    for(unsigned full=0;full<2;++full)for(unsigned chain=0;chain<3;++chain){
        unsigned char bytes[2][256]={{0}};
        lldesc_t a={.length=256,.buf=bytes[0]},b={.length=256,.buf=bytes[1]};
        struct queue q={.count=full?4u:2u};struct handle h={.cfg={256},.desc_pool=&q};
        atomic_init(&h.is_cyclic,cyclic);atomic_init(&h.is_enabled,enabled);atomic_init(&h.is_running,running);atomic_init(&h.is_async,true);
        STAILQ_INIT(&h.head);if(chain==1)STAILQ_INSERT_TAIL(&h.head,&a,qe);if(chain!=0)STAILQ_INSERT_TAIL(&h.head,&b,qe);
        if(registered){h.cbs.on_convert_done=on_done;h.cbs.on_stop=on_stop;h.user_data=&h;}
        status=bits;finished=&a;closed=gate;
        acks=gets=enters=exits=depth=full_checks=pops=pushes=done=stops=writes=yields=0;
        s_dac_default_intr_handler(&h);
        unsigned eof=(bits&1)!=0,teof=(bits&2)!=0,mut=eof&&!cyclic;
        assert(acks==1&&gets==eof&&enters==mut&&exits==mut&&depth==0);
        assert(full_checks==mut&&pops==(mut&&full)&&pushes==mut&&yields==mut);
        assert(q.count==(full?4u:2u)+(mut&&!full));if(mut)assert(q.last==&a);
        assert(STAILQ_FIRST(&h.head)==(chain==0?NULL:chain==1&&!mut?&a:&b));
        assert(done==(eof&&registered)&&writes==(eof&&registered&&!gate)&&stops==(teof&&registered));
        assert(atomic_load(&h.is_running)==(running&&!teof)&&atomic_load(&h.is_enabled)==enabled);
        if(mut&&gate&&registered){assert(writes==0);++closed_mutations;}
        if(mut&&!enabled&&!running&&gate&&registered){assert(writes==0);++disabled_mutations;}
        ++cases;
    }
    assert(cases==768&&closed_mutations==48&&disabled_mutations==12);
    printf("PASS %u exact-body modeled cases; %u closed-callback queue mutations, %u also disabled/not-running\n",cases,closed_mutations,disabled_mutations);
}

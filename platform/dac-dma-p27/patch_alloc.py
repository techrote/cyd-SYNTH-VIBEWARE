#!/usr/bin/env python3
"""Build-local CH1 allocation rollback on the exact P27 SDK; never retry on board."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile

import patch_start

PATH = 'components/esp_driver_dac/dac_continuous.c'
START = 'esp_err_t dac_continuous_new_channels('
END = '\nesp_err_t dac_continuous_del_channels('
OLD = '    ESP_RETURN_ON_FALSE(handle, ESP_ERR_NO_MEM, TAG, "no memory for the dac continuous mode structure");'
NEW = '    ESP_GOTO_ON_FALSE(handle, ESP_ERR_NO_MEM, err4, TAG, "no memory for the dac continuous mode structure");'


def blob(raw):
    return hashlib.sha1(b'blob ' + str(len(raw)).encode() + b'\0' + raw).hexdigest()


def transform(source):
    if source.count(START) != 1 or source.count(END) != 1:
        raise ValueError('unexpected allocation function boundaries')
    a = source.index(START)
    b = source.index(END, a)
    old = source[a:b]
    if old.count(OLD) != 1 or old.count('\nerr4:\n') != 1:
        raise ValueError('unexpected allocation or rollback path')
    new = old.replace(OLD, NEW)
    return source[:a] + new + source[b:], old, new


PREFIX = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_ERR_INVALID_ARG 1
#define ESP_ERR_INVALID_STATE 2
#define ESP_ERR_NO_MEM 3
#define DAC_NULL_POINTER_CHECK(p) do { if (!(p)) return ESP_ERR_INVALID_ARG; } while(0)
#define ESP_RETURN_ON_FALSE(c,e,...) do { if (!(c)) return (e); } while(0)
#define ESP_GOTO_ON_FALSE(c,e,l,...) do { if (!(c)) { ret=(e); goto l; } } while(0)
#define ESP_GOTO_ON_ERROR(expr,l,...) do { ret=(expr); if(ret!=ESP_OK) goto l; } while(0)
#define DAC_CHANNEL_MASK_ALL 3
#define DAC_MEM_ALLOC_CAPS 0
#define DAC_CHANNEL_MODE_ALTER 1
#define DAC_DIGI_CLK_SRC_APLL 1
#define DAC_INTR_ALLOC_FLAGS 0
#define DAC_RTC_ENTER_CRITICAL() ((void)0)
#define DAC_RTC_EXIT_CRITICAL() ((void)0)
#define atomic_init(p,v) (*(p)=(v))
#define CONFIG_PM_ENABLE 0
#define CONFIG_DAC_ENABLE_DEBUG_LOG 0
typedef void lldesc_t;
typedef struct {unsigned chan_mask, desc_num, freq_hz, chan_mode, clk_src;} dac_continuous_config_t;
struct dac_continuous_s {void *desc_pool,*mutex,*intr_handle; unsigned chan_cnt; dac_continuous_config_t cfg; bool is_enabled,is_cyclic,is_running,is_async;};
typedef struct dac_continuous_s *dac_continuous_handle_t;
static struct dac_continuous_s storage;
static unsigned reserved, registrations, deregistrations, fail_stage;
static bool s_dma_in_use;
static esp_err_t dac_priv_register_channel(unsigned ch,const char *name){(void)name; if(reserved&(1u<<ch))return ESP_ERR_INVALID_STATE; reserved|=1u<<ch; ++registrations; return ESP_OK;}
static void dac_priv_deregister_channel(unsigned ch){assert(reserved&(1u<<ch));reserved&=~(1u<<ch);++deregistrations;}
static void *heap_caps_calloc(size_t n,size_t s,int caps){(void)caps;assert(n==1&&s==sizeof(storage));memset(&storage,0,sizeof(storage));return fail_stage==1?NULL:&storage;}
static void *xQueueCreateWithCaps(unsigned n,size_t s,int caps){(void)n;(void)s;(void)caps;return fail_stage==2?NULL:&storage;}
static void *xSemaphoreCreateMutexWithCaps(int caps){(void)caps;return fail_stage==3?NULL:&storage;}
static void vQueueDeleteWithCaps(void *p){assert(p==&storage);}
static void vSemaphoreDeleteWithCaps(void *p){assert(p==&storage);}
static void mock_free(void *p){assert(p==&storage);}
#define free(p) mock_free(p)
static esp_err_t s_dac_alloc_dma_desc(dac_continuous_handle_t h){assert(h==&storage);return ESP_OK;}
static void s_dac_free_dma_desc(dac_continuous_handle_t h){assert(h==&storage);}
static esp_err_t dac_dma_periph_init(unsigned f,bool a,bool b){(void)f;(void)a;(void)b;return ESP_OK;}
static void dac_dma_periph_deinit(void){}
static int dac_dma_periph_get_intr_signal(void){return 1;}
static void s_dac_default_intr_handler(void *p){(void)p;}
static esp_err_t esp_intr_alloc(int s,int flags,void(*fn)(void*),void *arg,void **out){(void)s;(void)flags;(void)fn;assert(arg==&storage);*out=&storage;return ESP_OK;}
static void dac_ll_digi_enable_dma(bool enable){assert(enable);}
'''
SUFFIX = r'''
int main(void){
    const dac_continuous_config_t c={.chan_mask=2,.desc_num=4,.freq_hz=24000};
    for(unsigned stage=1;stage<=3;++stage){
        dac_continuous_handle_t h=NULL;
        reserved=registrations=deregistrations=0; s_dma_in_use=false; fail_stage=stage;
        assert(dac_continuous_new_channels(&c,&h)==ESP_ERR_NO_MEM);
        assert(!h && !s_dma_in_use && registrations==1);
        if(reserved || deregistrations!=1){fprintf(stderr,"FAIL leaked CH1 reservation at allocation stage %u\n",stage);return 42;}
    }
    /* A separate fresh modeled owner, not an authorized board retry. */
    dac_continuous_handle_t h=NULL; fail_stage=0;
    assert(dac_continuous_new_channels(&c,&h)==ESP_OK && h==&storage && reserved==2 && s_dma_in_use);
    puts("PASS CH1 allocation/queue/mutex failure rollback; fresh modeled allocation");
}
'''


def witness(fn, compiler, expected):
    with tempfile.TemporaryDirectory() as tmp:
        p = pathlib.Path(tmp)
        (p/'test.c').write_text(PREFIX + fn + SUFFIX)
        subprocess.run([compiler, '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', str(p/'test.c'), '-o', str(p/'test')], check=True)
        result = subprocess.run([str(p/'test')], timeout=5, capture_output=True, text=True)
        if result.returncode != expected:
            raise RuntimeError(f'{compiler}: expected exit {expected}, got {result.returncode}: {result.stdout} {result.stderr}')
        print(compiler, 'negative control' if expected else 'corrected witness', (result.stdout+result.stderr).strip())


def main():
    driver, sdk = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    original = subprocess.check_output(['git','-C',str(sdk),'show','HEAD:'+PATH])
    if blob(original) != patch_start.PIN:
        raise SystemExit('unexpected original SDK blob')
    expected, _, _ = patch_start.transform(original.decode())
    if driver.read_bytes() != expected.encode():
        raise SystemExit('unexpected R9 overlay input')
    changed, old, new = transform(expected)
    witness(old, 'gcc', 42)
    witness(new, 'gcc', 0)
    driver.write_bytes(changed.encode())
    print('R9 input SDK blob:', blob(expected.encode()))
    print('R11 overlay SDK blob:', blob(changed.encode()))


if __name__ == '__main__':
    main()

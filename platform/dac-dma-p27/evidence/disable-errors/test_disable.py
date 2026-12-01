#!/usr/bin/env python3
"""Extract exact upstream disable function locally; no SDK text is bundled."""
import pathlib
import subprocess
import sys
import tempfile
from disable_errors import blob, START, END, transform_body, transform

UPSTREAM = 'b3f8f9c25e01c374879dd5b3479e8d64b5327dc8'
PREFIX = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_ERR_INVALID_STATE 2
#define DAC_NULL_POINTER_CHECK(h) do { if (!(h)) return 1; } while (0)
#define ESP_RETURN_ON_FALSE(c,e,...) do { if (!(c)) return (e); } while (0)
#define atomic_load(p) (*(p))
#define atomic_store(p,v) (*(p)=(v))
#if PM
#define CONFIG_PM_ENABLE 1
#endif
struct handle { bool is_enabled,is_running; struct {uint32_t chan_mask;} cfg; int intr_handle,pm_lock; };
typedef struct handle *dac_continuous_handle_t;
static unsigned count, logv[16], fails;
static void mark(unsigned v){assert(count<16);logv[count++]=v;}
static void dac_dma_periph_disable(void){mark(1);}
static int esp_intr_disable(int h){(void)h;mark(2);return fails&1?11:0;}
#define DAC_RTC_ENTER_CRITICAL() mark(3)
static void dac_ll_digi_enable_dma(bool v){assert(!v);mark(4);}
#define DAC_RTC_EXIT_CRITICAL() mark(5)
static int dac_priv_disable_channel(unsigned i){assert(i<2);mark(6+i);return fails&(2u<<i)?12+(int)i:0;}
#if PM
static int esp_pm_lock_release(int h){(void)h;mark(8);return fails&8?14:0;}
#endif
'''
SUFFIX = r'''
int main(void){
    unsigned cases=0;
    for(unsigned mask=1;mask<=3;++mask) for(fails=0;fails<16;++fails){
        struct handle h={.is_enabled=true,.is_running=true,.cfg={mask}};
        count=0;
        int expected=(fails&1)?11:((mask&1)&&(fails&2))?12:((mask&2)&&(fails&4))?13:(PM&&(fails&8))?14:0;
        int got=dac_continuous_disable(&h);
        if(got!=expected){fprintf(stderr,"lost shutdown error mask=%u failures=%u expected=%d got=%d\n",mask,fails,expected,got);return 42;}
        unsigned n=0; for(unsigned i=1;i<=5;++i) assert(logv[n++]==i);
        if(mask&1) assert(logv[n++]==6);
        if(mask&2) assert(logv[n++]==7);
        if(PM) assert(logv[n++]==8);
        assert(count==n && !h.is_enabled && !h.is_running);
        assert(dac_continuous_disable(&h)==ESP_ERR_INVALID_STATE && count==n);
        ++cases;
    }
    count=0; assert(dac_continuous_disable(0)==1 && count==0);
    printf("PASS %u shutdown combinations; complete ordered attempts; no repeat\n",cases);
    return 0;
}
'''


def exercise(old, compiler):
    new = transform_body(old)
    for pm in (0, 1):
        for body, expected in ((old, 42), (new, 0)):
            with tempfile.TemporaryDirectory() as d:
                p = pathlib.Path(d)
                (p/'test.c').write_text(PREFIX + body + SUFFIX)
                subprocess.run([compiler, '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                                '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie',
                                f'-DPM={pm}', str(p/'test.c'), '-o', str(p/'test')], check=True)
                res = subprocess.run([str(p/'test')], capture_output=True, text=True, timeout=5)
                assert res.returncode == expected, (res.returncode, res.stdout, res.stderr)
                print(compiler, 'PM', pm, 'old' if expected else 'new', (res.stdout+res.stderr).strip())
    for bad in (new, old.replace('    return ESP_OK;', ''), old.replace('    esp_intr_disable(handle->intr_handle);', '')):
        try:
            transform_body(bad)
        except ValueError:
            pass
        else:
            raise AssertionError('malformed function accepted')


def main():
    raw = pathlib.Path(sys.argv[1]).read_bytes()
    if blob(raw) != UPSTREAM:
        raise ValueError('expected exact upstream SDK blob')
    s = raw.decode()
    a = s.index(START)
    b = s.index(END,a)
    for compiler in ('gcc','clang'):
        exercise(s[a:b], compiler)
    try:
        transform(raw)
    except ValueError:
        pass
    else:
        raise AssertionError('unpatched SDK accepted')


if __name__ == '__main__':
    main()

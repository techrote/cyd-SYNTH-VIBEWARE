#!/usr/bin/env python3
"""Pinned P27 one-shot SDK start overlay. Never apply to an upstream checkout permanently."""
import pathlib
import subprocess
import sys
import tempfile

PIN = 'b3f8f9c25e01c374879dd5b3479e8d64b5327dc8'
START = 'esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t handle)\n'
END = '\nesp_err_t dac_continuous_stop_async_writing('
OLD = '''    atomic_store(&handle->is_async, true);

    if (atomic_load(&handle->is_cyclic)) {
        /* Break the DMA descriptor chain to stop the DMA first */
        for (int i = 0; i < handle->cfg.desc_num; i++) {
            STAILQ_NEXT(handle->desc[i], qe) = NULL;
        }
    }
    /* Wait for the previous DMA stop */
    while (atomic_load(&handle->is_running)) {}
'''
NEW = '''    /* CYD P27: exclusively owned one-shot handle, never switch from cyclic
     * or restart a previous asynchronous transaction. Reject without mutation. */
    if (atomic_load(&handle->is_cyclic) || atomic_load(&handle->is_running) ||
            atomic_load(&handle->is_async)) {
        return ESP_ERR_INVALID_STATE;
    }
    atomic_store(&handle->is_async, true);
'''


def transform(source):
    if source.count(START) != 1 or source.count(END) != 1:
        raise ValueError('ambiguous SDK function boundaries')
    a = source.index(START)
    b = source.index(END, a)
    fn = source[a:b]
    if fn.count(OLD) != 1:
        raise ValueError('SDK startup body mismatch')
    changed = fn.replace(OLD, NEW)
    return source[:a] + changed + source[b:], fn, changed


# Compile the actual extracted, transformed function with an SDK-shaped
# stand-in. This checks mutation and rejection, not hardware/SDK timing.
PREFIX = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_ERR_INVALID_STATE 1
#define DAC_NULL_POINTER_CHECK(h) do { if (!(h)) return 2; } while(0)
#define ESP_RETURN_ON_FALSE(c, e, ...) do { if (!(c)) return (e); } while(0)
#define atomic_load(p) (*(p))
#define atomic_store(p,v) (*(p)=(v))
struct desc { struct desc *next; };
#define STAILQ_NEXT(d,q) ((d)->next)
struct handle { bool is_enabled, is_async, is_cyclic, is_running;
    struct { bool on_convert_done; } cbs;
    struct { int desc_num, buf_size; } cfg;
    struct desc *desc[4]; uint8_t *bufs[4]; };
typedef struct handle *dac_continuous_handle_t;
static unsigned starts;
static void dac_dma_periph_dma_trans_start(uint32_t addr){ (void)addr; ++starts; }
'''
SUFFIX = r'''
int main(void) {
    for (unsigned flags=0;flags<8;++flags) {
        struct handle h={0}; struct desc d[4]={0}; uint8_t b[4][256];
        memset(b,0xa5,sizeof(b)); h.is_enabled=true; h.cbs.on_convert_done=true;
        h.cfg.desc_num=4; h.cfg.buf_size=256; h.is_running=!!(flags&1);
        h.is_cyclic=!!(flags&2); h.is_async=!!(flags&4);
        for (unsigned i=0;i<4;++i){ h.desc[i]=&d[i]; h.bufs[i]=b[i]; }
        starts=0; esp_err_t result=dac_continuous_start_async_writing(&h);
        if (flags) {
            assert(result==ESP_ERR_INVALID_STATE && starts==0);
            assert(h.is_running==!!(flags&1) && h.is_cyclic==!!(flags&2) && h.is_async==!!(flags&4));
            for(unsigned i=0;i<4;++i){assert(!d[i].next); for(unsigned j=0;j<256;++j)assert(b[i][j]==0xa5);}
        } else {
            assert(result==ESP_OK && starts==1 && h.is_running && h.is_async);
            for(unsigned i=0;i<4;++i){assert(d[i].next==&d[(i+1)%4]); for(unsigned j=0;j<256;++j)assert(b[i][j]==0);}
            assert(dac_continuous_start_async_writing(&h)==ESP_ERR_INVALID_STATE && starts==1);
        }
    }
    puts("PASS one-shot start: 7 preexisting-state refusals, fresh start, repeat refusal; zero startup preserved");
}
'''


def witness(fn, compiler='gcc'):
    with tempfile.TemporaryDirectory() as tmp:
        p = pathlib.Path(tmp)
        (p/'test.c').write_text(PREFIX + fn + SUFFIX)
        subprocess.run([compiler, '-std=c11', '-Wall', '-Wextra', '-Werror', '-Wno-pointer-to-int-cast', '-O2', str(p/'test.c'), '-o', str(p/'test')], check=True)
        subprocess.run([str(p/'test')], check=True, timeout=5)


def main():
    p = pathlib.Path(sys.argv[1])
    raw = p.read_bytes()
    sha = subprocess.check_output(['git','hash-object',str(p)], text=True).strip()
    if sha != PIN:
        raise SystemExit('unexpected original SDK blob '+sha)
    result, old, new = transform(raw.decode('utf-8'))
    witness(new)
    # Negative control: the original stalls on an already-running handle.
    # The executable fresh case also attempts a second start; isolate via timeout.
    try:
        witness(old)
    except subprocess.TimeoutExpired:
        print('PASS negative control: original start busy-wait timed out')
    else:
        raise SystemExit('original busy-wait negative control unexpectedly returned')
    p.write_bytes(result.encode('utf-8'))
    print('original SDK blob:', sha)
    print('overlay SDK blob:', subprocess.check_output(['git','hash-object',str(p)],text=True).strip())


if __name__ == '__main__':
    main()

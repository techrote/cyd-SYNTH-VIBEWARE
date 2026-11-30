#!/usr/bin/env python3
"""P27 build-local neutral ring overlay after the R9 and R11 overlays.
No analog silence or hardware admission is implied. No upstream writes.
"""
import pathlib
import subprocess
import sys
import tempfile

import patch_start
import patch_alloc

GUARD = '''    /* P27 only: aligned classic ESP32 DAC, four exact descriptors. */
#if !CONFIG_IDF_TARGET_ESP32 || !CONFIG_DAC_DMA_AUTO_16BIT_ALIGN
    return ESP_ERR_INVALID_STATE;
#endif
    if (handle->cfg.desc_num != 4 || handle->cfg.buf_size != 256 ||
            handle->cfg.offset != 0 || handle->cfg.chan_mask != DAC_CHANNEL_MASK_CH1) {
        return ESP_ERR_INVALID_STATE;
    }
'''
ARM = '    atomic_store(&handle->is_async, true);'
ZERO = '        memset(handle->bufs[i], 0, handle->cfg.buf_size);'
FILL = ZERO + '''
        for (int j = 1; j < handle->cfg.buf_size; j += 2) {
            handle->bufs[i][j] = 128;
        }'''


def transform(source):
    if source.count(patch_start.START) != 1 or source.count(patch_start.END) != 1:
        raise ValueError('unexpected startup boundaries')
    a = source.index(patch_start.START)
    b = source.index(patch_start.END, a)
    old = source[a:b]
    if old.count(patch_start.NEW) != 1 or old.count(ARM) != 1 or old.count(ZERO) != 1 or GUARD in old:
        raise ValueError('unexpected one-shot startup body')
    new = old.replace(ARM, GUARD + ARM).replace(ZERO, FILL)
    return source[:a] + new + source[b:], old, new


def checked_overlay(original, current):
    if patch_alloc.blob(original) != patch_start.PIN:
        raise ValueError('unexpected upstream SDK blob')
    r9, _, _ = patch_start.transform(original.decode())
    r11, _, _ = patch_alloc.transform(r9)
    if current != r11.encode():
        raise ValueError('unexpected R11 overlay input')
    return transform(r11)


# Retain R9's original witness separately in the workflow. This additional
# fixture checks the changed function at the simulated DMA-start boundary.
PREFIX = patch_start.PREFIX.replace('int desc_num, buf_size;', 'int desc_num, buf_size, offset, chan_mask;').replace(
    'static unsigned starts;', '#define DAC_CHANNEL_MASK_CH1 2\nstatic struct handle *active;\nstatic unsigned starts;').replace(
    '(void)addr; ++starts;', '(void)addr; ++starts; for(int i=0;i<4;++i) for(int j=0;j<256;++j) assert(active->bufs[i][j]==(j%2?128:0));')
SUFFIX = r'''
int main(void) {
    for (unsigned s=0;s<15;++s) {
        struct handle h={0}; struct desc d[4]={0}; uint8_t b[4][256];
        memset(b,0xa5,sizeof b); h.is_enabled=true; h.cbs.on_convert_done=true;
        h.cfg.desc_num=4; h.cfg.buf_size=256; h.cfg.chan_mask=2;
        for(unsigned i=0;i<4;++i){h.desc[i]=&d[i];h.bufs[i]=b[i];}
        if(s<8){h.is_running=!!(s&1);h.is_cyclic=!!(s&2);h.is_async=!!(s&4);}
        if(s==8)h.is_enabled=false;
        if(s==9)h.cbs.on_convert_done=false;
        if(s==10)h.cfg.desc_num=3;
        if(s==11)h.cfg.buf_size=254;
        if(s==12)h.cfg.buf_size=255;
        if(s==13)h.cfg.offset=1;
        if(s==14)h.cfg.chan_mask=1;
        struct handle before=h; active=&h; starts=0;
        int result=dac_continuous_start_async_writing(&h);
        if(s==0 && CONFIG_IDF_TARGET_ESP32 && CONFIG_DAC_DMA_AUTO_16BIT_ALIGN){
            assert(result==ESP_OK && starts==1 && h.is_running && h.is_async);
            for(unsigned i=0;i<4;++i)assert(d[i].next==&d[(i+1)%4]);
            assert(dac_continuous_start_async_writing(&h)==ESP_ERR_INVALID_STATE && starts==1);
        }else{
            assert(result==ESP_ERR_INVALID_STATE && starts==0);
            assert(h.is_running==before.is_running && h.is_async==before.is_async && h.is_cyclic==before.is_cyclic);
            for(unsigned i=0;i<4;++i){assert(!d[i].next);for(unsigned j=0;j<256;++j)assert(b[i][j]==0xa5);}
        }
    }
    puts("PASS 15 startup cases; neutral at DMA start, invalid profile non-mutating");
}
'''


def witness(fn, compiler, target, align, negative=False):
    with tempfile.TemporaryDirectory() as tmp:
        p = pathlib.Path(tmp)
        (p/'test.c').write_text(PREFIX + fn + SUFFIX)
        subprocess.run([compiler, '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                        '-Wno-pointer-to-int-cast', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', '-no-pie',
                        f'-DCONFIG_IDF_TARGET_ESP32={target}', f'-DCONFIG_DAC_DMA_AUTO_16BIT_ALIGN={align}',
                        str(p/'test.c'), '-o', str(p/'test')], check=True)
        result = subprocess.run([str(p/'test')], capture_output=True, text=True, timeout=5)
        if negative:
            if result.returncode == 0 or 'active->bufs[i][j]' not in result.stderr:
                raise RuntimeError('zero-fill negative control did not fail at DMA start: '+result.stderr)
            print(compiler, 'zero-fill negative control rejected', result.returncode)
        else:
            if result.returncode != 0:
                raise RuntimeError(result.stderr)
            print(compiler, target, align, result.stdout.strip())


def main():
    driver, sdk = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    original = subprocess.check_output(['git', '-C', str(sdk), 'show', 'HEAD:'+patch_alloc.PATH])
    changed, old, new = checked_overlay(original, driver.read_bytes())
    witness(old, 'gcc', 1, 1, negative=True)
    for target, align in [(1, 1), (0, 1), (1, 0)]:
        witness(new, 'gcc', target, align)
    driver.write_bytes(changed.encode())
    print('neutral overlay SDK blob:', patch_alloc.blob(changed.encode()))


if __name__ == '__main__':
    main()

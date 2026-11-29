"""Stage the exact M5R3 display scheduler with P17 DAC, compile-only."""
from pathlib import Path
import shutil
import subprocess
import sys

PIN = '88322674c1bef2692162d9f48402c6171a0c2c94'
TREE = '4df2dc22a23fb73aef747f1e2489cd81444d60b0'


def replace(s, old, new):
    if s.count(old) != 1:
        raise ValueError('unexpected source anchor: ' + old)
    return s.replace(old, new, 1)


def panel(s):
    return replace(s, 'template<class Strip, class Label>\n    bool step(std::uint32_t now,const BoardSession& session',
                   'template<class Session, class Strip, class Label>\n    bool step(std::uint32_t now,const Session& session')


def target(s):
    s = replace(s, '#include "../panel.hpp"', '#include "../audio_owner.hpp"\n#include "../esp32_timer_dac.hpp"\n#include <cstring>')
    s = replace(s, 'BoardSession session;', '''DRAM_ATTR cyd_platform::ClockSink sink;
cyd_platform::Esp32TimerDac driver(sink);
cyd_platform::TimerLifecycle<cyd_platform::Esp32TimerDac,cyd_platform::ClockSink> lifecycle(driver,sink);
AudioOwner<cyd_platform::ClockSink> session(sink);''')
    s = replace(s, 'std::array<std::int16_t,128> pcm{};\nvolatile std::uint32_t digitalWitness=0;\n', '')
    s = replace(s, 'std::uint32_t touchAt=0,due=0;\nunsigned fraction=0;', 'std::uint32_t touchAt=0;')
    start, end = s.index('void digitalBlock('), s.index('void present(')
    s = s[:start] + 'void audioService(std::uint32_t now){session.fill(now);}\n' + s[end:]
    s = replace(s, 'lcd.setTextColor(0xffff);lcd.setCursor(x,y);lcd.print(value);', '''if(std::strcmp(value,"BOOT to arm digital test")==0)value=lifecycle.live()?"BOOT to arm - engineering":"BOOT to start DAC";
        else if(std::strcmp(value,"Tap 8 points - no DAC")==0)value="Tap 8 points";
        else if(std::strcmp(value,"Digital test only - no DAC")==0)value="Timer DAC - engineering";
        lcd.setTextColor(0xffff);lcd.setCursor(x,y);lcd.print(value);''')
    s = replace(s, 'session.disarm();ready=false;return;', 'session.disarm();lifecycle.stop();ready=false;return;')
    # P22: keep setup digital-only. First released/debounced BOOT starts the
    # engineering clock at midpoint; a separate press after IRQ acknowledgement
    # arms musical output. A failed one-shot start halts the staged evaluator.
    s = replace(s, 'if(session.armed())session.disarm();else session.arm();',
                '''if(!lifecycle.live()){
            if(!lifecycle.start())ready=false;
        }else if(session.armed())session.disarm();
        else if(sink.acknowledged())session.arm();''')
    s = replace(s, 'if(boot||buttonHistory!=0)return;',
                'if(boot||buttonHistory!=0||!lifecycle.live())return;')
    s = replace(s, 'due=micros();ready=true;', 'ready=true;')
    s = replace(s, 'void audioService(std::uint32_t now){session.fill(now);}',
                'void audioService(std::uint32_t now){if(lifecycle.live())session.fill(now);}')
    s = replace(s, 'digitalBlock(micros());present(now);delay(1);', 'if(!ready){delay(100);return;}\n    audioService(millis());present(now);audioService(millis());delay(1);')
    # P23: require the initial interrupt acknowledgement within a finite
    # engineering startup window. This is a polled software deadline, not a
    # bound on SDK calls, loop stalls, or physical analog isolation.
    s = replace(s, 'void poll(std::uint32_t now){',
                'bool clockPending=false;\nstd::uint32_t clockStartedAt=0;\n'
                'constexpr std::uint32_t clockAckLimitMs=250;\nvoid poll(std::uint32_t now){')
    s = replace(s, 'if(!lifecycle.start())ready=false;',
                'if(!lifecycle.start())ready=false;\n'
                '            else {clockStartedAt=millis();clockPending=true;}')
    s = replace(s, 'else if(sink.acknowledged())session.arm();',
                'else if(!clockPending&&sink.acknowledged())session.arm();')
    s = replace(s, 'if(boot||buttonHistory!=0||!lifecycle.live())return;',
                'if(boot||buttonHistory!=0||!lifecycle.live()||clockPending)return;')
    s = replace(s, 'if(lifecycle.live())session.fill(now);',
                'if(lifecycle.live()&&!clockPending)session.fill(now);')
    s = replace(s, 'void setup(){', 'void setup(){\n    clockPending=false;clockStartedAt=0;')
    s = replace(s, 'const auto now=millis();', '''const auto now=millis();
    if(clockPending){
        if(std::uint32_t(now-clockStartedAt)>=clockAckLimitMs){
            session.disarm();lifecycle.stop();ready=false;return;
        }
        if(sink.acknowledged())clockPending=false;
    }''')
    # P24: an invalidate after startup (arm, mute or control flush) also
    # needs an IRQ acknowledgement. Start a non-renewable window on the
    # first poll that observes a pending epoch. No ISR changes.
    s = replace(s, '    if(clockPending){',
                '    if(lifecycle.live()&&!clockPending&&!sink.acknowledged()){\n'
                '        clockStartedAt=now;clockPending=true;\n'
                '    }\n    if(clockPending){')
    # P25: observe actual sample-clock progress even without a pending epoch.
    # An elapsed owner-observation window is rejected conservatively, even
    # if a later tick is seen. Epoch acknowledgement retains its own deadline.
    s = replace(s, 'constexpr std::uint32_t clockAckLimitMs=250;',
                'constexpr std::uint32_t clockAckLimitMs=250;\nbool clockObserved=false;\n'
                'std::uint32_t clockProgress=0,clockProgressAt=0;')
    s = replace(s, 'clockPending=false;clockStartedAt=0;',
                'clockPending=false;clockStartedAt=0;clockObserved=false;clockProgress=clockProgressAt=0;')
    s = replace(s, '    if(clockPending){',
                '    if(clockPending){\n        clockObserved=false;')
    s = replace(s, '    if(std::uint32_t(now-touchAt)>=12)', '''    if(lifecycle.live()&&!clockPending){
        const auto progress=sink.progress();
        if(clockObserved&&std::uint32_t(now-clockProgressAt)>=clockAckLimitMs){
            session.disarm();lifecycle.stop();ready=false;return;
        }
        if(!clockObserved||progress!=clockProgress){
            clockObserved=true;clockProgress=progress;clockProgressAt=now;
        }
    }
    if(std::uint32_t(now-touchAt)>=12)''')
    # P26: retain starvation across epoch flush, then latch staged ownership
    # off at the first returning service boundary. No automatic restart.
    s = replace(s, 'void poll(std::uint32_t now){', '''bool stopOnStarvation(){
    if(!ready||!lifecycle.live()||!sink.starved())return false;
    session.disarm();lifecycle.stop();ready=false;return true;
}
void poll(std::uint32_t now){''')
    s = replace(s, 'void audioService(std::uint32_t now){if(lifecycle.live()&&!clockPending)session.fill(now);}', '''void audioService(std::uint32_t now){
    if(stopOnStarvation())return;
    if(lifecycle.live()&&!clockPending)session.fill(now);
    stopOnStarvation();
}''')
    s = replace(s, '    const auto now=millis();', '    if(stopOnStarvation())return;\n    const auto now=millis();')
    s = replace(s, '    audioService(millis());present(now);audioService(millis());delay(1);', '''    audioService(millis());if(!ready)return;
    present(now);if(!ready)return;
    audioService(millis());delay(1);''')
    return '// P18 compile-only engineering comparison; no physical authorization.\n' + s


def main():
    root = Path(sys.argv[1]).resolve()
    if subprocess.check_output(['git','-C',str(root),'rev-parse','HEAD','HEAD^{tree}'], text=True).split() != [PIN,TREE]:
        raise SystemExit('wrong consumer commit/tree')
    p = root / 'instruments/fm1-ports/grimoire'
    here = Path(__file__).resolve().parent
    for name in ('clock_sink.hpp','timer_lifecycle.hpp','esp32_timer_dac.hpp'):
        if (p/name).exists():
            raise SystemExit('unexpected consumer file: '+name)
    for name in ('clock_sink.hpp','timer_lifecycle.hpp','esp32_timer_dac.hpp'):
        shutil.copyfile(here/name,p/name)
    for name, fn in [('panel.hpp',panel),('target/main.cpp',target)]:
        path=p/name
        path.write_text(fn(path.read_text()),encoding='utf-8',newline='\n')


if __name__ == '__main__':
    main()

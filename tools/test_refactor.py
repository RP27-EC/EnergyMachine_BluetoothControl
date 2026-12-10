"""Compare application behavior with the immutable pre-refactor Git baseline.

HAL/LED/PID/RTOS boundaries are replaced by deterministic recording doubles.
This is a single-threaded characterization test, not a hardware timing test.
"""
from pathlib import Path
import argparse
import hashlib
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASELINE = "b02034c"


def board_directory(board, old=False):
    if board == "F4" and not old:
        return "2026_Energy_Mechine_Code_C"
    return f"2026_Energy_Mechine_Code_{board}"


def read(path, old=False):
    data = subprocess.check_output(["git", "show", f"{BASELINE}:{path}"], cwd=ROOT) if old else (ROOT / path).read_bytes()
    try:
        return data.decode("utf-8-sig")
    except UnicodeDecodeError:
        return data.decode("gb18030")


def clean(text):
    text = re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)
    return re.sub(r'^\s*#\s*include[^\n]*', '', text, flags=re.M)


def function(text, name):
    text=clean(text)
    match=re.search(r'void\s+'+name+r'\s*\([^;]*?\)\s*\{',text)
    start=match.start(); end=match.end(); depth=1
    while depth:
        depth += (text[end]=='{')-(text[end]=='}'); end+=1
    return text[start:end]+'\n'


def initialization_source(old=False):
    root = "2026_Energy_Mechine_Code_F1/Application/"
    if old:
        return clean(read(root + "Flag_State/Flag_State.c", old=True))
    protocol = read(root + "can/can_protocal.c")
    return function(protocol, "Board_Order_info_Init") + function(protocol, "Big_Fu_info_Init")


def application(board, old=False, number=4):
    root = f"{board_directory(board, old)}/Application/"
    out = '#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <math.h>\n#include <setjmp.h>\n'
    out += '''
typedef int TIM_HandleTypeDef;
typedef int CAN_HandleTypeDef;
typedef int HAL_StatusTypeDef;
typedef struct { int unused; } CAN_TxHeaderTypeDef;
static uint64_t trace = 1469598103934665603ULL;
static void record(unsigned v) { trace = (trace ^ v) * 1099511628211ULL; }
'''
    if not old and (ROOT / "Common/energy_protocol.h").exists():
        out += clean(read("Common/energy_protocol.h"))
    headers = (["Config.h", "can/CAN_receive.h", "can/CAN_send.h", "RGB_Control/RGB_Control.h"] if board == 'F1'
               else ["rp_config.h", "CAN/CAN_receive.h"])
    for h in headers:
        s = clean(read(root+h, old))
        if board == 'F1' and h == 'Config.h':
            s = re.sub(r'(#define BOARD_NUMBER)\s+\d+', rf'\g<1> {number}', s)
        if board == 'F4':
            s = re.sub(r'extern[^;]+;', '', s)
        out += '\n'+s+'\n'
    if not old:
        internal_headers = (['RGB_Control/hit_detection.h', 'RGB_Control/target_sensor.h', 'RGB_Control/rgb_modes.h']
                            if board == 'F1' else ['Modules/control_state.h'])
        for h in internal_headers:
            out += clean(read(root+h))+'\n'
    # Record calls with their actual signatures, including zero-argument calls.
    led_header = (root+'WS2812/WS2812.h' if board == 'F1' else f"{board_directory(board, old)}/MDK-ARM/WS2812.h")
    seen = set()
    for index, (name, params) in enumerate(re.findall(r'void\s+(\w+)\s*\(([^;{}]*)\)\s*;', clean(read(led_header, old)))):
        if name in seen:
            continue
        seen.add(name)
        if '*' in params:
            continue
        args = [] if params.strip() in ('', 'void') else [re.findall(r'\w+', p)[-1] for p in params.split(',')]
        out += f'void {name}({params}) {{ record({index+1});'+''.join(f'record((unsigned){a});' for a in args)+'}\n'
    out += 'void HAL_Delay(unsigned t) { record(t); }\n'
    if board == 'F1':
        out += initialization_source(old)+'\n'
        out += '\n#include <assert.h>\n'
        out += '''
#define BLUE 1
#define RED 0
typedef int UART_HandleTypeDef;
uint8_t can1_rx_data[8], ring_mode, can_online;
Board_Order_info_t Board_Order_info[5];
Big_Fu_info_t Big_Fu_info[5];
'''
        uart_header = clean(read(root+'uart_protocal/uart_protocal.h', old))
        # Translate the baseline ARMCC packed syntax so GCC tests the same wire layout.
        out += uart_header.replace('typedef __packed struct', 'typedef struct __attribute__((packed))')+'\n'
        sources = ['uart_protocal/uart_protocal.c', 'RGB_Control/RGB_Control.c']
        if not old:
            sources += [str(p.relative_to(ROOT/root)).replace('\\','/') for p in sorted((ROOT/root/'RGB_Control').glob('*.c')) if p.name != 'RGB_Control.c']
        for src in sources:
            out += clean(read(root+src, old))+'\n'
        snapshot = 'Rx_Packet.RxData' if old else 'ring_readings'
        expected_by_ring = [11, 12, 13, 14, 15, 6, 7, 8, 9, 10]
        checks = ''.join(f' assert({snapshot}.ring{ring}=={value});\n'
                         for ring, value in enumerate(expected_by_ring, start=1))
        out += '''
static void check_uart_mapping(void) {
 uint8_t frame[18]={0xa5,0x5a,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17};
 USART1_rxDataHandler(frame);
'''+checks+'''
 frame[0]=0;
 frame[11]=0;
 USART1_rxDataHandler(frame);
'''+checks+'''
}
'''
        out += '''
int main(int argc, char **argv) {
 unsigned seed = (unsigned)atoi(argv[1]);
 uint8_t frame[18]={0xa5,0x5a};
 check_uart_mapping();
 Board_Order_info_Init(Board_Order_info); Big_Fu_info_Init(Big_Fu_info);
 for (unsigned step=0; step<12000; step++) {
  seed = seed*1664525u+1013904223u;
  Board_Order_info_t *o=&Board_Order_info[BOARD_NUMBER];
  o->mode=(step/400)%5; o->Board_Work=(step/150)%2;
  o->Set_Color=(step/300)%2; o->Small_or_Big=(step/800)%2;
  o->Big_group_number=(step/500)%7; o->Total_ring_number=(step/900)%3 ? 0 : 35;
  o->enable_ready=(step%1100)==0; can_online=step>10; ring_mode=(step/700)%3;
  for(unsigned j=0;j<10;j++) frame[6+j]=(step%100<55) ? 0 : (uint8_t)(seed>>(j%4)*8);
  USART1_rxDataHandler(frame);
  Target_Data_Handle();
  if(step%35==0) Total_Control();
  uint8_t *b=(uint8_t *)&Big_Fu_info[BOARD_NUMBER];
  for(unsigned j=0;j<7;j++) record(b[j]);
 }
 printf("%llu\\n",(unsigned long long)trace); return 0;
}
'''
    else:
        out += '''
#include <assert.h>
Board_Order_info_t Board_Order_info[5]; Big_Fu_info_t Big_Fu_info[5];
typedef struct { int ch0,ch1,ch2,ch3,s1,s2; } TestRcInfo;
TestRcInfo rc_info;
struct { TestRcInfo *info; int work_state; } rc={&rc_info,1};
#define RC_OFFLINE (rc.work_state==0)
#define RC_ONLINE (rc.work_state==1)
#define CH0_VALUE rc_info.ch0
#define CH1_VALUE rc_info.ch1
#define CH2_VALUE rc_info.ch2
#define CH3_VALUE rc_info.ch3
#define SW1_UP (rc_info.s1==1)
#define SW1_MID (rc_info.s1==3)
#define SW1_DOWN (rc_info.s1==2)
#define SW2_UP (rc_info.s2==1)
#define SW2_MID (rc_info.s2==3)
struct { float pos_out,pout,iout; } pid_spd[2];
struct { int speed_rpm; } motor_measure[2];
int numbers[5]={0,1,2,3,4};
static unsigned tick, rng=123, iteration, scenario;
static jmp_buf finished;
static int test_rand(void) { rng=rng*1664525u+1013904223u; return (rng>>1)&32767; }
#define rand test_rand
void Random_Number_Generate(void) { int t=numbers[0]; memmove(numbers,numbers+1,4*sizeof(int)); numbers[4]=t; record(900); }
void rc_sensor_heart_beat(void *p) { (void)p; }
unsigned HAL_GetTick(void) { return tick; }
void PID_struct_init(void *p,unsigned a,unsigned b,float c,float d,float e) { (void)p; }
void pid_calc(void *p,float measured,float target) { pid_spd[0].pos_out=target-measured; record((unsigned)(int)(target*1000)); }
void MotorSpeedControl_Init(void) {}
void MotorSpeedControl_Reset(void) {}
int16_t MotorSpeedControl_CalcCurrent(float target, int16_t measured)
{
    record((unsigned)(int)(target * 1000));
    return (int16_t)(target - measured);
}
void CAN_cmd_motor(int16_t a, int16_t b, int16_t c, int16_t d)
{
    const int16_t currents[] = {a, b, c, d};
    const unsigned motor_slot = CAN_3508_ID - 0x201;
    assert(motor_slot < 4);
    for (unsigned slot = 0; slot < 4; ++slot)
    {
        assert(slot == motor_slot || currents[slot] == 0);
    }
    record((unsigned)currents[motor_slot]);
}
void osDelay(unsigned delay);
'''
        if not old:
            out += 'struct { float target_rpm; int16_t measured_rpm; } motor_speed[2];\n'
        sources = ['Task/Device_control.c']
        # Prototypes from newly extracted modules must precede the task entry.
        if not old:
            modules = ROOT / root / 'Modules'
            sources += [p.relative_to(ROOT / root).as_posix() for p in sorted(modules.glob('*.c'))]
            for p in sorted(modules.glob('*.h')):
                if not p.name.endswith('_state.h'):
                    out += clean(read(p.relative_to(ROOT).as_posix()))+'\n'
        for src in sources:
            out += clean(read(root+src, old))+'\n'
        out += '''
void osDelay(unsigned delay) {
 for(unsigned i=0;i<5;i++) { uint8_t *b=(uint8_t *)&Board_Order_info[i]; for(unsigned j=0;j<8;j++) record(b[j]); }
 if(++iteration>=12000) longjmp(finished,1);
 tick+=delay; cnt_ms+=delay; usTms+=delay;
 unsigned phase=(iteration/400)%12;
 rc.work_state=phase==11 ? 0 : 1;
 rc_info.s1=phase%3==0 ? 1 : phase%3==1 ? 3 : 2;
 rc_info.s2=phase%3==0 ? 1 : phase%3==1 ? 3 : 2;
 rc_info.ch0=phase==0 ? -660 : 0; rc_info.ch1=phase==0 ? 660 : 0;
 rc_info.ch2=(phase==3||phase==6) ? 660 : (phase==5||phase==7) ? -660 : 0;
 rc_info.ch3=phase==3 ? 660 : (phase>=4&&phase<=7) ? -660 : 0;
 for(unsigned i=0;i<5;i++) {
  Big_Fu_info[i].Hit_LED_state=((iteration+i*7+scenario)%137)<10;
  Big_Fu_info[i].Ring_number=1+(iteration+i+scenario)%10;
  Big_Fu_info[i].hit_wrong=(iteration+i*100)%1700==0;
 }
}
int main(int argc,char **argv) {
 scenario=(unsigned)atoi(argv[1]); rng+=scenario;
 rc_info.s1=3; rc_info.s2=3;
 if(!setjmp(finished)) Device_control(NULL);
 printf("%llu\\n",(unsigned long long)trace); return 0;
}
'''
    return out


def run(board, old, directory):
    results=[]
    for number in (range(5) if board=='F1' else [0]):
        stem=directory/f'{board}-{old}-{number}'
        stem.with_suffix('.c').write_text(application(board,old,number),encoding='utf-8')
        subprocess.run([shutil.which('gcc'),'-std=c99','-funsigned-char',
                        '-Werror=implicit-function-declaration', '-Werror=implicit-int',
                        str(stem.with_suffix('.c')),'-lm','-o',str(stem.with_suffix('.exe'))],check=True)
        results.extend(subprocess.check_output([str(stem.with_suffix('.exe')),str(seed)],timeout=20).strip() for seed in [1,17,233])
    return results


if __name__=='__main__':
    parser=argparse.ArgumentParser(); parser.add_argument('--board', choices=['F1','F4','all'], default='all'); args=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='energy-tests-') as tmp:
        if args.board in ('F1', 'all'):
            expected = run('F1', True, Path(tmp))
            actual = run('F1', False, Path(tmp))
            assert actual == expected, f'F1: baseline={expected}, current={actual}'
            print(f'F1: {len(actual)} x 12000 steps match baseline {BASELINE}')
    if args.board in ('F4', 'all'):
        from test_ble_control import check_control
        check_control()


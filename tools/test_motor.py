"""Exercise the real motor feedback parser, PID and CAN packer before/after cleanup.

All 65536 encoded speed values are replayed through both implementations.
Only the HAL send boundary is replaced by a recording double.
"""
from pathlib import Path
import shutil
import subprocess
import tempfile
from test_refactor import read, clean


def source(old):
    root='2026_Energy_Mechine_Code_F4/Application/Device/'
    s='''
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
typedef struct { uint32_t StdId,IDE,RTR,DLC; } CAN_TxHeaderTypeDef;
typedef int CAN_HandleTypeDef;
int hcan2;
#define MOTOR_CAN hcan2
#define CAN_ID_STD 0
#define CAN_RTR_DATA 0
#define CAN_MOTOR_ALL_ID 0x200
#define CAN_3508_ID 0x203
#define OFFLINE_TIME_MAX 25
uint8_t can2_rx_data[8];
struct { unsigned offline_cnt_max,offline_cnt; } motor_info;
static uint64_t trace=1469598103934665603ULL;
static void record(unsigned v) { trace=(trace^v)*1099511628211ULL; }
int HAL_CAN_AddTxMessage(int *bus,CAN_TxHeaderTypeDef *h,uint8_t *data,uint32_t *mailbox) {
 assert(bus==&hcan2 && h->StdId==0x200 && h->DLC==8);
 for(unsigned i=0;i<8;i++) { record(data[i]); }
 *mailbox=0; return 0;
}
'''
    s+=clean(read(root+'Motor.h',old))+'\n'+clean(read(root+'Motor.c',old))
    s+='''
int main(void) {
 PID_struct_init(&pid_spd[0],12000,5000,18.0f,0.2f,0.015f);
 for(unsigned raw=0;raw<65536;raw++) {
  can2_rx_data[0]=(raw>>3)&31; can2_rx_data[1]=raw;
  can2_rx_data[2]=raw>>8; can2_rx_data[3]=raw;
  can2_rx_data[4]=raw>>7; can2_rx_data[5]=raw^55; can2_rx_data[6]=raw^99;
  MOTOR_CAN2_RX(0x203,can2_rx_data);
  assert(motor_measure[0].speed_rpm==(int16_t)(uint16_t)raw);
  assert(motor_info.offline_cnt==0 && motor_info.offline_cnt_max==25);
  record((uint16_t)motor_measure[0].speed_rpm);
  pid_calc(&pid_spd[0],motor_measure[0].speed_rpm,(raw&1)?950.0f:-950.0f);
  CAN_cmd_motor(0,0,(int16_t)pid_spd[0].pos_out,0);
 }
 motor_info.offline_cnt=17;
 MOTOR_CAN2_RX(0x777,can2_rx_data);
 assert(motor_info.offline_cnt==17);
 printf("%08lx%08lx\\n",(unsigned long)(trace>>32),(unsigned long)(trace&0xffffffffu));
 return 0;
}
'''
    return s


if __name__=='__main__':
    with tempfile.TemporaryDirectory(prefix='energy-motor-') as tmp:
        results=[]
        for old in [True,False]:
            p=Path(tmp)/f'motor-{old}.c'; p.write_text(source(old),encoding='utf-8')
            exe=p.with_suffix('.exe')
            subprocess.run([shutil.which('gcc'),'-std=c99','-Wall','-Wextra',
                            '-Werror','-Wno-unused-function','-Wno-unused-parameter',str(p),'-o',str(exe)],check=True)
            results.append(subprocess.check_output([str(exe)],timeout=20))
        assert results[0]==results[1],results
        print('Motor: all 65536 speed encodings, real PID and CAN outputs match baseline')

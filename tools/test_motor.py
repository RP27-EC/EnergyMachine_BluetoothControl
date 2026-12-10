"""Compare the real motor feedback parser, speed controller and CAN output.

All 65536 encoded speeds are replayed at four signed targets. The old
implementation runs with the same per-round integral reset as the old task.
"""
from pathlib import Path
import shutil
import subprocess
import tempfile
from test_refactor import board_directory, read, clean


def source(old):
    root=f"{board_directory('F4', old)}/Application/Device/"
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
uint8_t can2_rx_data[8];
uint32_t tick;
uint32_t HAL_GetTick(void) { return tick; }
int HAL_CAN_AddTxMessage(int *bus,CAN_TxHeaderTypeDef *h,uint8_t *data,uint32_t *mailbox) {
 assert(bus==&hcan2 && h->StdId==0x200 && h->DLC==8 &&
        h->IDE==CAN_ID_STD && h->RTR==CAN_RTR_DATA);
 assert(data[0]==0 && data[1]==0 && data[2]==0 && data[3]==0 && data[6]==0 && data[7]==0);
 printf("%02x%02x\\n",(unsigned)data[4],(unsigned)data[5]);
 *mailbox=0; return 0;
}
'''
    if old:
        s += '#define OFFLINE_TIME_MAX 25\n'
        s += 'struct { unsigned offline_cnt_max,offline_cnt; } motor_info;\n'
    s+=clean(read(root+'Motor.h',old))+'\n'+clean(read(root+'Motor.c',old))
    if old:
        s+='''
void MotorSpeedControl_Init(void)
{
    PID_struct_init(&pid_spd[0], 12000, 5000, 18.0f, 0.2f, 0.015f);
}

void MotorSpeedControl_Reset(void)
{
    pid_spd[0].pout = 0;
    pid_spd[0].iout = 0;
    pid_spd[0].pos_out = 0;
}

int16_t MotorSpeedControl_CalcCurrent(float target_rpm, int16_t measured_rpm)
{
    pid_calc(&pid_spd[0], measured_rpm, target_rpm);
    pid_spd[0].pout = 0;
    pid_spd[0].iout = 0;
    return (int16_t)pid_spd[0].pos_out;
}
'''
    else:
        s+='''
static void check_pid_terms(void)
{
    pid_t pid = {0};
    pid.kp = 2.0f;
    pid.ki = 0.5f;
    pid.kd = 3.0f;
    pid.integral_limit = 5000u;
    pid.output_limit = 12000u;

    pid_calc(&pid, 2.0f, 6.0f);
    assert(pid.pout == 8.0f && pid.iout == 2.0f && pid.dout == 12.0f &&
           pid.pos_out == 22.0f);
    pid_calc(&pid, 1.0f, 6.0f);
    assert(pid.pout == 10.0f && pid.iout == 4.5f && pid.dout == 3.0f &&
           pid.pos_out == 17.5f);
}
'''
    s+='''
int main(void) {
 const float targets[] = {950.0f, -950.0f, 900.125f, -900.125f};
 MotorSpeedControl_Init();
'''
    if not old:
        s += ''' assert(!MotorFeedback_IsFresh());
 /* Use the reference gains for the serialization replay. Production gains can be tuned. */
 speed_pid.kp = 18.0f;
 speed_pid.ki = 0.2f;
'''
    s += '''
 for (unsigned cycle = 0; cycle < 3; ++cycle) {
    MotorSpeedControl_Reset();
    assert(MotorSpeedControl_CalcCurrent(950.0f, 900) == 910);
 }
 MotorSpeedControl_Reset();
 CAN_cmd_motor(0, 0, 0, 0);
 assert(MotorSpeedControl_CalcCurrent(-950.0f, -900) == -910);
'''
    if not old:
        s+=' check_pid_terms();\n motor_speed[0].target_rpm = 321.25f;\n'
    s+='''
 for(unsigned raw=0;raw<65536;raw++) {
  can2_rx_data[0]=(raw>>3)&31; can2_rx_data[1]=raw;
  can2_rx_data[2]=raw>>8; can2_rx_data[3]=raw;
  can2_rx_data[4]=raw>>7; can2_rx_data[5]=raw^55; can2_rx_data[6]=raw^99;
  MOTOR_CAN2_RX(0x203,can2_rx_data);
'''
    feedback = 'motor_measure[0].speed_rpm' if old else 'motor_speed[0].measured_rpm'
    s+=f'  const int16_t measured_rpm = {feedback};\n'
    s += '  assert(measured_rpm==(int16_t)(uint16_t)raw);\n'
    if old:
        s += '  assert(motor_info.offline_cnt==0 && motor_info.offline_cnt_max==25);\n'
    s+='''
  for (unsigned i = 0; i < sizeof(targets) / sizeof(targets[0]); ++i) {
   MotorSpeedControl_Reset();
   int16_t current = MotorSpeedControl_CalcCurrent(targets[i], measured_rpm);
   CAN_cmd_motor(0, 0, current, 0);
  }
 }
'''
    if not old:
        s+=' assert(motor_speed[0].target_rpm == 321.25f);\n'
    if old:
        s += ' motor_info.offline_cnt=17;\n'
    else:
        s += ' motor_speed[0].measured_rpm=17;\n'
    s += ' MOTOR_CAN2_RX(0x777,can2_rx_data);\n'
    if old:
        s += ' assert(motor_info.offline_cnt==17);\n'
    else:
        s += '''
 assert(motor_speed[0].measured_rpm == 17);
 assert(MotorFeedback_IsFresh());
 tick = 501;
 assert(!MotorFeedback_IsFresh());
 MOTOR_CAN2_RX(0x203, can2_rx_data);
 assert(MotorFeedback_IsFresh());
'''

    s += ' return 0;\n}\n'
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
        assert results[0]==results[1], 'Motor CAN frames differ from the baseline'
        print('Motor: 262144 replayed frames match the baseline, nonzero D and accumulated I verified')

"""Execute the actual old/new CAN business functions with a recording transport."""
from pathlib import Path
import subprocess
import tempfile
import shutil
import re
from test_refactor import ROOT, read, clean


def function(text, name):
    text=clean(text)
    match=re.search(r'void\s+'+name+r'\s*\([^;]*?\)\s*\{',text)
    start=match.start(); end=match.end(); depth=1
    while depth:
        depth += (text[end]=='{')-(text[end]=='}'); end+=1
    return text[start:end]+'\n'


def source(board, old):
    root=f'2026_Energy_Mechine_Code_{board}/Application/'
    can='can/' if board=='F1' else 'CAN/'
    protocol='can/' if board=='F1' else 'Protocal/'
    header=clean(read(root+can+'CAN_receive.h',old))
    # Current F1 uses shared leaf IDs only; old sources and F4 retain motor IDs.
    ids=(re.search(r'typedef enum\s*\{.*?\}\s*can_msg_id_e;',header,re.S).group()
         if old or board=='F4' else '')
    s='#include <stdint.h>\n#include <stdio.h>\n#include <string.h>\n#include <assert.h>\n'
    s+=clean(read('Common/energy_protocol.h'))+'\n'+ids+'\n'
    s+='''
#define OFFLINE_TIME_MAX 25
static uint64_t trace=1469598103934665603ULL;
static void record(unsigned v) { trace=(trace^v)*1099511628211ULL; }
uint8_t can1_rx_data[8],can_online,ring_mode,board_number;
typedef struct { unsigned B1_offline_cnt,B2_offline_cnt,B3_offline_cnt,B4_offline_cnt,B5_offline_cnt,offline_cnt_max; } Link;
Link Board_info,Board_Can_info;
'''
    if board=='F1':
        s+='Board_Order_info_t Board_Order_info[5];\n'
    else:
        s+='Board_Order_info_t Board_Order_info[5]; Big_Fu_info_t Big_Fu_info[5];\n'
    if not old:
        s+='''
typedef enum { HAL_OK, HAL_ERROR } HAL_StatusTypeDef;
typedef struct { unsigned instance; } CAN_HandleTypeDef;
typedef struct { uint32_t StdId, ExtId, IDE, RTR, DLC, TransmitGlobalTime; } CAN_TxHeaderTypeDef;
typedef struct { CAN_TxHeaderTypeDef header; uint8_t data[8]; } CAN_TxFrameTypeDef;
#define CAN_ID_STD 0u
#define CAN_RTR_DATA 0u
CAN_HandleTypeDef hcan={1}, hcan1={1}, hcan2={2};
'''
        primary_can = 'hcan' if board=='F1' else 'hcan1'
        s+=f'static CAN_HandleTypeDef *expected_can=&{primary_can};\n'
        s+='''
static unsigned tx_count;
HAL_StatusTypeDef HAL_CAN_AddTxMessage(CAN_HandleTypeDef *can, CAN_TxHeaderTypeDef *header,
                                      uint8_t *data, uint32_t *mailbox) {
 assert(can==expected_can);
 assert(header->IDE==CAN_ID_STD && header->RTR==CAN_RTR_DATA && !header->TransmitGlobalTime);
 assert(header->DLC<=8);
 ++tx_count;
 record(header->StdId);record(can->instance);record(header->DLC);
 for(unsigned i=0;i<header->DLC;i++) record(data[i]);
 for(unsigned i=header->DLC;i<8;i++) assert(data[i]==0);
 *mailbox=1;
 return HAL_OK;
}
'''
        s+=clean(read(root+can+'CAN_send.c'))+'\n'
    else:
        s+='''
uint8_t Board_Tx(uint32_t id,uint8_t *data,char channel,uint32_t len) {
 record(id);record(channel);record(len);
 for(unsigned i=0;i<len;i++) record(data[i]); return 0;
}
'''
    s+='''
void Board_RX(uint32_t id,uint8_t *data);
void BOARD_CAN1_RX(uint32_t id,uint8_t *data);
void MOTOR_CAN2_RX(uint32_t id,uint8_t *data) {}
'''
    s+=clean(read(root+protocol+'can_protocal.c',old))+'\n'
    rx=read(root+can+'CAN_receive.c',old)
    if old:
        s+=function(rx,'get_Centrol_measure' if board=='F1' else 'get_DAFU_measure')
    s+=function(rx,'Board_RX' if board=='F1' else 'BOARD_CAN1_RX')
    s+='''
int main(void) {
 for(unsigned k=0;k<30010;k++) {
  for(unsigned j=0;j<5;j++) {
   uint8_t *p=(uint8_t *)&Board_Order_info[j]; for(unsigned b=0;b<8;b++) p[b]=(uint8_t)(k+j*11+b);
'''
    if board=='F1':
        s+='uint8_t *q=(uint8_t *)&Big_Fu_info[j]; for(unsigned b=0;b<7;b++) q[b]=(uint8_t)(k+j*13+b);\n'
    s+='}\n'
    if board=='F1':
        s+='board_number=k%7; Board_Info_Tx();\n'
    else:
        s+='Board_Info_Tx(); Ring_mode_Tx((k/11)%3);\n'
    s+='''
 for(unsigned b=0;b<8;b++) can1_rx_data[b]=(uint8_t)(k+b*17);
 for(unsigned j=0;j<5;j++) {
'''
    s+=('CAN1_rxDataHandler(0x301+j,can1_rx_data); uint8_t *p=(uint8_t *)&Board_Order_info[j]; for(unsigned b=0;b<8;b++) record(p[b]);' if board=='F1' else 'CAN1_rxDataHandler(0x101+j,can1_rx_data); uint8_t *p=(uint8_t *)&Big_Fu_info[j]; for(unsigned b=0;b<7;b++) record(p[b]);')+'\n}\n}\n'
    if board=='F1':
        s+='for(unsigned mode=0;mode<3;mode++) { can1_rx_data[0]=mode; CAN1_rxDataHandler(0x306,can1_rx_data); assert(ring_mode==mode); record(ring_mode); }\n'
    if not old:
        s+='uint8_t alternate[8]={9,8,7,6,5,4,3,2};\n'
        s+=('CAN1_rxDataHandler(0x301,alternate); assert(Board_Order_info[0].Set_Color==6);' if board=='F1' else 'CAN1_rxDataHandler(0x101,alternate); assert(Big_Fu_info[0].Ring_number==5);')+'\n'
    s+='printf("%llu\\n",(unsigned long long)trace);\n'
    if not old:
        s+=f'''
 uint8_t short_payload[]={{0x42}};
 unsigned previous_tx_count=tx_count;
 assert(Board_Tx(&{primary_can},0x306,short_payload,9)==HAL_ERROR);
 assert(tx_count==previous_tx_count);
 expected_can=&hcan2;
 assert(Board_Tx(&hcan2,0x306,short_payload,sizeof(short_payload))==HAL_OK);
 assert(tx_count==previous_tx_count+1);
'''
    return s+'return 0; }\n'


if __name__=='__main__':
    with tempfile.TemporaryDirectory(prefix='energy-can-') as tmp:
        for board in ['F1','F4']:
            results=[]
            for old in [True,False]:
                p=Path(tmp)/f'{board}-{old}.c'; p.write_text(source(board,old),encoding='utf-8')
                exe=p.with_suffix('.exe')
                subprocess.run([shutil.which('gcc'),'-std=c99','-w',str(p),'-o',str(exe)],check=True)
                results.append(subprocess.check_output([str(exe)],timeout=20))
            assert results[0]==results[1], (board,results)
            print(f'{board}: 30010 CAN cycles match baseline, alternate receive buffer works')

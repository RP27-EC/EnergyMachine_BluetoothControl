"""Check repeated initialization, including fields intentionally left untouched."""
from pathlib import Path
import subprocess
import tempfile
import shutil
from test_refactor import read, clean

with tempfile.TemporaryDirectory(prefix='energy-init-') as tmp:
    for board in ['F1','F4']:
        results=[]
        for old in [True,False]:
            source='#include <stdint.h>\n#include <stdio.h>\n#include <string.h>\n'+clean(read('Common/energy_protocol.h'))+'\n'
            source+=clean(read(f'2026_Energy_Mechine_Code_{board}/Application/Flag_State/Flag_State.c',old))
            source+='''
int main(void) {
 Board_Order_info_t orders[5]; Big_Fu_info_t feedback[5];
 for(unsigned pass=0;pass<3;pass++) {
  memset(orders,0xA5+pass,sizeof(orders)); memset(feedback,0xB5+pass,sizeof(feedback));
  Board_Order_info_Init(orders); Big_Fu_info_Init(feedback);
  fwrite(orders,1,sizeof(orders),stdout); fwrite(feedback,1,sizeof(feedback),stdout);
 }
 return 0;
}
'''
            p=Path(tmp)/f'{board}-{old}.c';p.write_text(source,encoding='utf-8');exe=p.with_suffix('.exe')
            subprocess.run([shutil.which('gcc'),'-std=c99',str(p),'-o',str(exe)],check=True)
            results.append(subprocess.check_output([str(exe)]))
        assert results[0]==results[1], board
        print(f'{board}: initialization matches baseline, including untouched bytes')

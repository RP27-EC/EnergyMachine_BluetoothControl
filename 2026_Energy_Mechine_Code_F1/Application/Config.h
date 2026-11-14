#include "main.h"

#define YES 1
#define NO 0
//bool语义

#define SMALL 0
#define BIG 1
//大小符模式

#define BOARD_NUMBER 4
//扇叶五块主控的编号（0-4）数组下标 对应每一片扇叶的铝方上写着对应的号码（1-5）

//#define SENSOR_TEST_MODE 0      //传感器测试模式，0为关闭，1为进入，进入之后可以进行无限循环的击打检测，正常是关闭状态
//#define LIGHT_TEST_MODE   0     //灯光测试模式，0为关闭，1为进入，进入之后可以通过对结构体变量进行更改，对灯光进行开关，正常是关闭状态

#define PRESSURE 200 //传感器击打检测压力阈值

//普通组  扇叶框架+矩形区 正常可视亮度
#define RED_NUM 70   //WS2812灯珠 红色部分亮度，根据视觉要求进行亮度调整（0-255）
#define GREEN_NUM 70 //WS2812灯珠 绿色部分亮度，根据视觉要求进行亮度调整（0-255）
#define BLUE_NUM 70  //WS2812灯珠 蓝色部分亮度，根据视觉要求进行亮度调整（0-255）
#define BLUE_GREEN 0 //蓝色模式下普通区域额外绿色亮度

//   环前面有传感器挡着，光投过去变暗，所以拉满补偿
#define CIRCLE_RED_NUM 254  //圆环的红色部分亮度，因为前方有传感器遮挡，光投过去会变暗，所以增加亮度
#define CIRCLE_BLUE_NUM 254 //圆环的蓝色部分亮度，因为前方有传感器遮挡，光投过去会变暗，所以增加亮度
#define CIRCLE_BLUE_GREEN 0 //蓝色模式下圆环区域额外绿色亮度

//运行模式
#define MODE_DISABLE 0     //全灭
#define MODE_RGB_TEST 1    //灯珠自检，依次点亮各区域/各环
#define MODE_TARGET_TEST 2 //靶环测试（可无限循环击打检测）
#define MODE_NORMAL 3      //正式比赛逻辑

#define SELF_TEST_DELAY 200 //test模式下各环点亮延时，单位ms 调大变慢，方便肉眼排查哪颗灯坏。

#define DATA_DISPLAY 1 //是否显示环数  用灯珠拼数字显示总环数。

#define RING_TRUE 1 //1是小符模式下击打亮对应的灯，0是亮1环对应规则

#define NOT_WORKING_NUM 2500 //坏环检测，已成孤儿宏？

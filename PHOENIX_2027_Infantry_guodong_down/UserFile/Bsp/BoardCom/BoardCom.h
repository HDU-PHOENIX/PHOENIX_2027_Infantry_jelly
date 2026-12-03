//
// Created by 朱泽超 on 2026/12/1.
//

#ifndef PHOENIX_2027_INFANTRY_GUODONG_BOARDCOM_H
#define PHOENIX_2027_INFANTRY_GUODONG_BOARDCOM_H
#include "bsp_can.h"

# define DOWN_BOARD

//存活状态枚举
typedef enum
{
    ROBOT_DEAD  = 0U,
    ROBOT_ALIVE = 1U,
}RobotState_e;

//底盘模式枚举（板间通讯用）
//成员名加 COM_ 前缀，避免与基础库 alg_chassis_calc.h 中的
//CHASSIS_NORMAL / CHASSIS_FOLLOW_GIMBAL / CHASSIS_GYROSCOPE 在同一文件里重名
typedef enum
{
    COM_CHASSIS_DISABLE = 0U,
    COM_CHASSIS_NORMAL  = 1U,           //< 底盘独立行走模式
    COM_CHASSIS_FOLLOW_GIMBAL = 2U,    //< 底盘跟随云台行走模式
    COM_CHASSIS_GYROSCOPE = 3U,        //< 小陀螺模式
}ChassisMode_e;

//上板信息结构体
typedef struct
{
    RobotState_e RobotState;
    ChassisMode_e ChassisMode;
    float vx;
    float vy;
}Up_ComMessage_s;

//下板信息结构体
typedef struct
{
    RobotState_e RobotState;
    ChassisMode_e ChassisMode;
}Down_ComMessage_s;

typedef struct
{
    CanInstance_s *can_instance;
    Up_ComMessage_s *up_com_instance;
    Down_ComMessage_s *down_com_instance;

    /* 通讯统计（调试用，不影响通讯逻辑） */
    uint32_t tx_cnt;        // 发送帧计数
    uint32_t rx_cnt;        // 接收帧计数
}ComInstance_s;

ComInstance_s *Com_Register(CanInitConfig_s *config);

void Com_Encode(ComInstance_s *com_instance);

#endif //PHOENIX_2027_INFANTRY_GUODONG_BOARDCOM_H

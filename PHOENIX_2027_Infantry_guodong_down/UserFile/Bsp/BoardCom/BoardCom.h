//
// Created by 朱泽超 on 2026/12/1.
//

#ifndef PHOENIX_2027_INFANTRY_GUODONG_BOARDCOM_H
#define PHOENIX_2027_INFANTRY_GUODONG_BOARDCOM_H
#include "bsp_can.h"

/*
 * 本文件是上板 / 下板共用的板间通讯定义，两侧内容保持一致，
 * 唯一允许的差异是下面这一行板级宏：上板 UP_BOARD，下板 DOWN_BOARD。
 * 改这个文件时请同步另一侧，保证两份只有这一行不同。
 */
# define DOWN_BOARD

//存活状态枚举
typedef enum
{
    ROBOT_DEAD  = 0U,
    ROBOT_ALIVE = 1U,
}RobotState_e;

/*
 * 底盘模式枚举：属于板间通讯协议的一部分（就是 CAN 帧 byte0 的 bit5..3 那两位），
 * 所以放在本文件里由上下板共用，不要在别的头文件里再定义一遍。
 * 成员名加 COM_ 前缀，避免与基础库 alg_chassis_calc.h 中的
 * CHASSIS_NORMAL / CHASSIS_FOLLOW_GIMBAL / CHASSIS_GYROSCOPE 重名。
 * 注意：枚举值直接决定线上编码，改值等于改协议，两侧必须一起改。
 */
typedef enum
{
    COM_CHASSIS_DISABLE = 0U,
    COM_CHASSIS_NORMAL  = 1U,           //< 底盘独立行走模式
    COM_CHASSIS_FOLLOW_GIMBAL = 2U,    //< 底盘跟随云台行走模式
    COM_CHASSIS_GYROSCOPE = 3U,        //< 小陀螺模式
}chassis_mode_e;

//上板信息结构体
typedef struct
{
    RobotState_e RobotState;
    chassis_mode_e ChassisMode;
    float vx;
    float vy;
}Up_ComMessage_s;

//下板信息结构体
typedef struct
{
    RobotState_e RobotState;
    chassis_mode_e ChassisMode;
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

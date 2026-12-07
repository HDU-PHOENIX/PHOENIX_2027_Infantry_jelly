//
// Created by 朱泽超 on 2026/11/16.
//

#ifndef PHOENIX_2027_INFANTRY_GUODONG_UP_SHOOT_FUN_H
#define PHOENIX_2027_INFANTRY_GUODONG_UP_SHOOT_FUN_H


#include <stdbool.h>

#include "dev_et08a.h"
#include "dev_motor_dji.h"

#include "RemoteCon.h"
#include "Gimbal_fun.h"     // gimbal_message_s（shoot_mode_fun 的参数）

//摩擦轮速度（rpm）
#define WHEEL_VELOCITY 3600
//拨弹盘频率
#define DIAL_FREQUENCY 8.0f

//发射机构电机信息
typedef struct
{
    bool  shoot_motor_state;   //0失能，1使能

    float *now_velocity;        //电机当前编码器值
    float target_velocity;     //电机目标编码器值

    float *now_position;        //电机当前编码器值
    float last_position;       //电机上时刻编码器值
    float target_position;     //电机目标编码器值
}shoot_motor_message_s;

//
typedef struct
{
    shoot_mode_e shoot_mode;

    shoot_motor_message_s left_motor;
    shoot_motor_message_s right_motor;
    shoot_motor_message_s dial;
}shoot_message_s;

bool shoot_control_fun(shoot_message_s *shoot_message, rm_massage_s *rm_massage);

/**
 * @brief 发射机构状态解算（遥控器 -> 发射模式）
 * @note  实现在 RemoteCon.c，因为参数需要 gimbal_message_s，声明放在这里
 */
shoot_mode_e shoot_mode_fun(gimbal_message_s *gimbal_message,
                            rm_massage_s *rm_massage);

shoot_message_s *shoot_register_fun(DjiMotorInstance_s *left_motor,
                                    DjiMotorInstance_s *right_motor,
                                    DjiMotorInstance_s *dial);
#endif //PHOENIX_2027_INFANTRY_GUODONG_UP_SHOOT_FUN_H

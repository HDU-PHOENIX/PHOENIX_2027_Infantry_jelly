//
// Created by 朱泽超 on 2026/12/5.
//
/*
 * 本文件是「遥控器 -> 各模块模式」的映射层，只存放最基础的类型和模式解算接口。
 * 二级
 */

#ifndef PHOENIX_2027_INFANTRY_GUODONG_UP_REMOTECON_H
#define PHOENIX_2027_INFANTRY_GUODONG_UP_REMOTECON_H

#include "dev_dr16.h"
#include "dev_et08a.h"
#include "BoardCom.h"

#ifndef M_PI
#define M_PI 3.1415926f
#endif
//遥控器灵敏度
#define ET08A_GIMBAL_SENSITIVITY (0.015f/560.0f)
#define ET08A_CHASSIS_SENSITIVITY (6.0f/560.0f)
//pitch限位
#define REMOTE_PITCH_LIMIT_UP 0.628f
#define REMOTE_PITCH_LIMIT_DOWN -0.628f

//
typedef struct
{
    float rm_yaw_target;
    float rm_pitch_target;
}rm_gimbal_target_s;

//
typedef struct
{
    float rm_vx_target;
    float rm_vy_target;
}rm_chassis_target_s;

//遥控器接收信息
typedef struct
{
    //开关
    int8_t *sa;
    int8_t *sb;
    int8_t *sc;
    int8_t *sd;
    //摇杆
    int16_t *lx;
    int16_t *ly;
    int16_t *rx;
    int16_t *ry;
    //拨轮
    int16_t *ld;
    int16_t *rd;

    rm_gimbal_target_s rm_gimbal_target;
    rm_chassis_target_s rm_chassis_target;
}rm_massage_s;

//云台状态枚举
typedef enum
{
    GIMBAL_DISABLE = 0U,  //失能
    GIMBAL_NORMAL = 1U,   //正常模式
    GIMBAL_FOLD = 2U      //折叠模式
}gimbal_mode_e;

//发射状态枚举
typedef enum
{
    SHOOT_DISABLE = 0U,  //失能
    SHOOT_SINGLE = 1U,   //单发
    SHOOT_CONTINUOUS = 2U,//连发
    SHOOT_AUTOAIM = 3U   //自瞄
}shoot_mode_e;

/**
 *
 */
rm_massage_s *rm_gimbal_target_fun(rm_massage_s *rm_massage);

/**
 * @brief 云台状态控制函数
 * @return 云台状态枚举
 */
gimbal_mode_e gimbal_mode_fun(rm_massage_s *rm_massage);

/**
 *
 */
rm_massage_s *rm_chassis_target_fun(rm_massage_s *rm_massage);

/**
 * @brief 板间通讯底盘控制函数
 */
chassis_mode_e chassis_mode_fun(rm_massage_s *rm_massage);

#endif //PHOENIX_2027_INFANTRY_GUODONG_UP_REMOTECON_H

//
// Created by 朱泽超 on 2026/12/5.
//

#ifndef PHOENIX_2027_INFANTRY_GUODONG_UP_REMOTECON_H
#define PHOENIX_2027_INFANTRY_GUODONG_UP_REMOTECON_H

#include "dev_dr16.h"
#include "dev_et08a.h"
#include "BoardCom.h"       // chassis_mode_e（板间通讯协议里定义，上下板共用，这里不要再重复定义）

/*
 * 本文件是「遥控器 -> 各模块模式」的映射层，只存放最基础的类型和模式解算接口。
 * 注意：这里不要再 include Gimbal_fun.h / Shoot_fun.h —— 那两个头文件都要用本文件的
 *       rm_massage_s 和各模式枚举，反过来包含会形成循环，谁先被包含谁就报 unknown type name。
 *       依赖方向固定为：Gimbal_fun.h / Shoot_fun.h  ->  RemoteCon.h  ->  BoardCom.h
 */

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

/* chassis_mode_e（COM_CHASSIS_*）由 BoardCom.h 统一定义，这里直接使用 */

/**
 * @brief 云台状态控制函数
 * @return 云台状态枚举
 */
gimbal_mode_e gimbal_mode_fun(rm_massage_s *rm_massage);

/**
 * @brief 板间通讯底盘控制函数
 */
chassis_mode_e chassis_mode_fun(rm_massage_s *rm_massage);

/*
 * shoot_mode_fun() 的参数里有 gimbal_message_s，类型定义在 Gimbal_fun.h，
 * 而本文件不能再包含 Gimbal_fun.h，所以它的声明放在 Shoot_fun.h 里。
 */

#endif //PHOENIX_2027_INFANTRY_GUODONG_UP_REMOTECON_H

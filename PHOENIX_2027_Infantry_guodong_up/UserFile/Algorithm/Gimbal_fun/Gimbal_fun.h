//
// Created by 朱泽超 on 2026/11/8.
//

#ifndef PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBAL_FUN_H
#define PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBAL_FUN_H

#include "app_ins_task.h"
#include "dev_dr16.h"
#include "dev_et08a.h"
#include "dev_motor_dji.h"
#include "dev_motor_dm.h"
#include "dev_motor_rs.h"

#include "RemoteCon.h"

#include <stdbool.h>
# define Et08a

#ifndef M_PI
#define M_PI 3.1415926f
#endif
//小pitch限位
#define SMALL_PITCH_LIMIT_UP 3.1f           //小pitch上限
#define SMALL_PITCH_LIMIT_DOWN 2.00f         //小pitch下限
#define SMALL_PITCH_NORMAL_POSITION 2.73f    //小pitch水平位置
#define SMALL_PITCH_FOLD_POSITION 1.81f      //小pitch折叠位置
#define SMALL_PITCH_GRAVITY_OFFSET 0.5f       //小pitch重力补偿（云台水平位置重力）（N）
//大pitch位置
#define BIG_PITCH_NORMAL_POSITION (-2.4f)  //大pitch水平位置
#define BIG_PITCH_FOLD_POSITION (-1.75f)    //大pitch折叠位置
//初始化抬升斜坡
#define GIMBAL_RAMP_STEP      0.05f     //每周期最大抬升角(rad)，越小抬升越慢
#define GIMBAL_RAMP_TOL_ROLL  0.01f     //roll 收敛判据(rad)，初始化完成的另一个条件
#define GIMBAL_RAMP_TOL_BIG   0.01f     //大pitch 到位判据(rad)
//yaw轴折叠时限位
#define YAW_FOLD_LIMIT_UP 0.0f          //yaw灯条死区上限
#define YAW_FOLD_LIMIT_DOWN 0.0f        //yaw灯条死区下限，up>down

//云台电机控制信息
typedef struct
{
    bool  gimbal_motor_state;  //0失能，1使能

    float *now_position;        //电机当前编码器值
    float last_position;       //电机上时刻编码器值
    float target_position;     //电机目标编码器值
}gimbal_motor_message_s;

//遥控器所得目标函数
typedef struct
{
    float rm_yaw_target;
    float rm_pitch_target;
}gimbal_rm_target_s;

//云台控制信息汇总
typedef struct
{
    bool gimbal_init_state;              //云台初始化状态标志，0为未初始化，1为已初始化
    bool gimbal_fold_state;              //云台折叠状态标志，1为折叠状态中，0为已从折叠状态恢复可正常控制
    gimbal_mode_e gimbal_mode;           //云台模式

    gimbal_motor_message_s yaw;          //yaw轴控制信息
    gimbal_motor_message_s big_pitch;    //大pitch轴控制信息
    gimbal_motor_message_s small_pitch;  //小pitch轴控制信息
}gimbal_message_s;

/**
 * @brief 云台电机控制函数
 */
void gimbal_motor_control_fun(DmMotorInstance_s *yaw_instance,
                              DmMotorInstance_s *big_pitch_instance,
                              RsMotorInstance_s *small_pitch_instance,
                              gimbal_message_s *gimbal_message,
                              quaternions_struct_t Quater);

/**
 * @云台函数（包含初始化缓慢抬升至正常态）
 * @param 云台数据；遥控器数据
 * @return 云台接收数据是否正常
 */
bool gimbal_fun(gimbal_message_s *gimbal_message, rm_massage_s *rm_massage, quaternions_struct_t Quater);

/**
 * @brief 云台电机迁移函数
 * @note 为了给文件提供统一化数据接口。若后续修改电机在此处修改结构体类型
 */
gimbal_message_s *gimbal_register_fun(DmMotorInstance_s *yaw, DmMotorInstance_s *big_pitch, RsMotorInstance_s *small_pitch);

/**
 * @brief 遥控器归一化注册函数
 *
 */
rm_massage_s *rm_register_fun(Et08aInstance_s *et08a_instance);

#endif //PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBAL_FUN_H

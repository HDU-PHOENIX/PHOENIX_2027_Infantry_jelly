//
// Created by 朱泽超 on 2026/12/5.
// 目标层
//

#include "RemoteCon.h"
#include "Shoot_fun.h"      // shoot_mode_fun 的原型 + gimbal_message_s

/**
 * @brief 遥控器归一化注册函数
 * @param 遥控器实例
 */
rm_massage_s *rm_register_fun(Et08aInstance_s *et08a_instance)
{
    static rm_massage_s rm_massage;
    //开关
    rm_massage.sa = &et08a_instance->sa;
    rm_massage.sb = &et08a_instance->sb;
    rm_massage.sc = &et08a_instance->sc;
    rm_massage.sd = &et08a_instance->sd;
    //拨杆
    rm_massage.lx = &et08a_instance->lx;
    rm_massage.ly = &et08a_instance->ly;
    rm_massage.rx = &et08a_instance->rx;
    rm_massage.ry = &et08a_instance->ry;
    //拨轮
    rm_massage.ld = &et08a_instance->ld;
    rm_massage.rd = &et08a_instance->rd;

    rm_massage.rm_chassis_target.rm_vx_target = 0.0f;
    rm_massage.rm_chassis_target.rm_vy_target = 0.0f;
    rm_massage.rm_gimbal_target.rm_pitch_target = 0.0f;
    rm_massage.rm_gimbal_target.rm_yaw_target = 0.0f;

    return &rm_massage;
}

/**
 * @brief 云台目标
 */
rm_massage_s *rm_gimbal_target_fun(rm_massage_s *rm_massage)
{
    rm_massage->rm_gimbal_target.rm_yaw_target += (abs(*rm_massage->rx) - 100) < 0 ? 0.0f :
                                                 (*rm_massage->rx > 0 ? (float)(*rm_massage->rx - 100) : (float)(*rm_massage->rx + 100))
                                                 * ET08A_GIMBAL_SENSITIVITY;
    rm_massage->rm_gimbal_target.rm_yaw_target = fmodf(rm_massage->rm_gimbal_target.rm_yaw_target + (float)M_PI, (float)(2 * M_PI)) - (float)M_PI;

    rm_massage->rm_gimbal_target.rm_pitch_target += (abs(*rm_massage->ry) - 100) < 0 ? 0.0f :
                                                   (*rm_massage->ry > 0 ? (float)(*rm_massage->ry - 100) : (float)(*rm_massage->ry + 100))
                                                   * ET08A_GIMBAL_SENSITIVITY;
    if (rm_massage->rm_gimbal_target.rm_pitch_target > REMOTE_PITCH_LIMIT_UP)
        rm_massage->rm_gimbal_target.rm_pitch_target = REMOTE_PITCH_LIMIT_UP;
    if (rm_massage->rm_gimbal_target.rm_pitch_target < REMOTE_PITCH_LIMIT_DOWN)
        rm_massage->rm_gimbal_target.rm_pitch_target = REMOTE_PITCH_LIMIT_DOWN;
    return rm_massage;
}

/**
 * @brief 云台状态控制函数
 * @return 云台状态枚举
 */
gimbal_mode_e gimbal_mode_fun(rm_massage_s *rm_massage)
{
    if (rm_massage == NULL)
    {
        return GIMBAL_DISABLE;
    }

    switch (*rm_massage->sb)
    {
    case 3:                                 //拨杆中
        return GIMBAL_NORMAL;
    case 2:                                 //拨杆下
        return GIMBAL_FOLD;
    case 1:                                 //拨杆上
        if (*rm_massage->sc == 1)
        {
            return GIMBAL_DISABLE;
        }
        if (*rm_massage->sc == 3 || *rm_massage->sc == 2)
        {
            return GIMBAL_NORMAL;
        }
    default:                                //遥控器掉线/数据异常
        return GIMBAL_DISABLE;
    }
}

/**
 * @brief 发射机构状态控制函数
 * @param gimbal_message
 * @param rm_massage
 * @return
 */
shoot_mode_e shoot_mode_fun(gimbal_message_s *gimbal_message,
                            rm_massage_s *rm_massage)
{
    if (rm_massage == NULL || gimbal_message == NULL ||
        gimbal_message->gimbal_mode == GIMBAL_FOLD)
    {
        return SHOOT_DISABLE;
    }


    if (*rm_massage->sc == 3)
    {
        if (*rm_massage->sb == 1)
        {
            return SHOOT_AUTOAIM;
        }
    }

    if (*rm_massage->sc == 2)
    {
        switch (*rm_massage->sd)
        {
        case 1:
            return SHOOT_SINGLE;
        case 2:
            return SHOOT_CONTINUOUS;
        default:
            return SHOOT_DISABLE;
        }
    }

    return SHOOT_DISABLE;
}

/**
 * @brief 底盘目标
 */
rm_massage_s *rm_chassis_target_fun(rm_massage_s *rm_massage)
{
    rm_massage->rm_chassis_target.rm_vx_target = (abs(*rm_massage->lx) - 100) < 0 ? 0.0f :
                                                 (*rm_massage->lx > 0 ? (float)(*rm_massage->lx - 100) : (float)(*rm_massage->lx + 100))
                                                 * ET08A_CHASSIS_SENSITIVITY;
    rm_massage->rm_chassis_target.rm_vy_target = (abs(*rm_massage->ly) - 100) < 0 ? 0.0f :
                                                 (*rm_massage->ly > 0 ? (float)(*rm_massage->ly - 100) : (float)(*rm_massage->ly + 100))
                                                 * ET08A_CHASSIS_SENSITIVITY;
    return rm_massage;
}

/**
 * @brief 板间通讯底盘控制函数
 */
chassis_mode_e chassis_mode_fun(rm_massage_s *rm_massage)
{
    if (rm_massage == NULL)
    {
        return COM_CHASSIS_DISABLE;
    }

    switch (*rm_massage->sc)
    {
    case 1:
        if (*rm_massage->sb == 1)
        {
            return COM_CHASSIS_DISABLE;
        }
        if (*rm_massage->sb == 2 || *rm_massage->sb == 3)
        {
            return COM_CHASSIS_NORMAL;
        }
        return COM_CHASSIS_DISABLE;   // sb 异常(0，遥控掉线)：显式失能，别落到 case 3 去
    case 3:
        return COM_CHASSIS_FOLLOW_GIMBAL;
    case 2:
        if (*rm_massage->sb == 1 || *rm_massage->sb == 2)
        {
            return COM_CHASSIS_FOLLOW_GIMBAL;
        }
        if (*rm_massage->sb == 3)
        {
            return COM_CHASSIS_GYROSCOPE;
        }
    default:
        return COM_CHASSIS_DISABLE;
    }

    return COM_CHASSIS_DISABLE;
}
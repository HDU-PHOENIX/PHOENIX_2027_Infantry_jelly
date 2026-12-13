//
// Created by 朱泽超 on 2026/11/4.Edited by 苏煜凯 on2026/11/29
//

#include "ChassisTask.h"
#include "BoardCom.h"
#include "cmsis_os.h"
#include "dev_motor_dm.h"
#include "dev_referee.h"
#include <math.h>

static float chassisSlope(float step, float now, float target)
{
    const float delta = target - now;
    return now + fminf(fmaxf(delta, -step), step);
}

//***** config区 *****//
//裁判系统config
RefereeInitConfig_s referee_config = {
    .topic_name = "referee",
    .uart_handle = &huart6,
    .mode = UART_IT_MODE,
};
// 下板只监听 yaw 反馈，电机控制由上板负责。
static DmMotorInitConfig_s Config = {
    .type = J8006,
    .control_mode = DM_POSITION,
    .topic_name = "yaw",
    .can_config = {
        .can_number = 2,
        .tx_id = 0x03,
        .rx_id = 0x13,
    },
    .parameters = {
        .pos_max = 12.5f,
        .vel_max = 30.0f,
        .tor_max = 20.0f,
        .kp_max = 500.0f,
        .kd_max = 5.0f,
    },
};

//底盘config
ChassisInitConfig_s chassis_config = {
    .type = Omni_Wheel,
    .motor_config[0] = {
        .topic_name = "left_front_wheel",
        .type = M3508,
        .control_mode = DJI_VELOCITY,
        .id = 1,
        .can_config = {
            .can_number = 1,
            .rx_id = 0x201,
            .tx_id = 0x200
        },
        .reduction_ratio = 19.2032f,
        .velocity_pid_config = {
            .kp = 120.0f,
            .ki = 0.015f,
            .kd = 0.0f,
            .angle_max = 0.0f,
            .i_max = 3000.0f,
            .out_max = 16000.0f,
        },
    },
    .motor_config[1] = {
        .topic_name = "right_front_wheel",
        .type = M3508,
        .control_mode = DJI_VELOCITY,
        .id = 2,
        .can_config = {
            .can_number = 1,
            .rx_id = 0x202,
            .tx_id = 0x200
        },
        .reduction_ratio = 19.2032f,
        .velocity_pid_config = {
            .kp = 120.0f,
            .ki = 0.015f,
            .kd = 0.0f,
            .angle_max = 0.0f,
            .i_max = 3000.0f,
            .out_max = 16000.0f,
        },
    },
    .motor_config[2] = {
        .topic_name = "right_back_wheel",
        .type = M3508,
        .control_mode = DJI_VELOCITY,
        .id = 3,
        .can_config = {
            .can_number = 1,
            .rx_id = 0x203,
            .tx_id = 0x200
        },
        .reduction_ratio = 19.2032f,
        .velocity_pid_config = {
            .kp = 120.0f,
            .ki = 0.015f,
            .kd = 0.0f,
            .angle_max = 0.0f,
            .i_max = 3000.0f,
            .out_max = 16000.0f,
        },
    },
    .motor_config[3] = {
        .topic_name = "left_back_wheel",
        .type = M3508,
        .control_mode = DJI_VELOCITY,
        .id = 4,
        .can_config = {
            .can_number = 1,
            .rx_id = 0x204,
            .tx_id = 0x200
        },
        .reduction_ratio = 19.2032f,
        .velocity_pid_config = {
            .kp = 140.0f,
            .ki = 0.045f,
            .kd = 0.0f,
            .angle_max = 0.0f,
            .i_max = 3000.0f,
            .out_max = 16000.0f,
        },
    },
    .gimbal_follow_pid_config = {
        .kp = 4.0f,
        .ki = 0.0f,
        .kd = 0.0f,
        .angle_max = 6.283186f,
        .i_max = 0.0f,
        .out_max = 6.283186f,
    },
    .omni_steering_message ={
        .wheel_radius = 0.0765f,
        .chassis_radius = 0.27830149f,
    },
    .gimbal_yaw_zero = 0.032998f,
    .Gyroscope_Speed = 6.28f,
};
//板间通讯config
CanInitConfig_s down_com_config = {
    .topic_name = "DOWN_COM",
    .can_number = 2,
    .rx_id = 0x99,
    .tx_id = 0x98
};
//***** 实例注册区 *****//
static DmMotorInstance_s *yaw_motor;
RefereeInstance_s *Referee;
ChassisInstance_s* chassis_instance;
ComInstance_s *down_instance;

/*
 * 上板掉线判定：上板每个控制周期都发一帧（RobotState + ChassisMode + vx/vy），
 * 超过 COM_OFFLINE_TIMEOUT_MS 收不到新帧、或收到 RobotState != ROBOT_ALIVE，
 * 一律按失能处理。否则上板重启/断线后底盘会一直按最后一帧的速度跑。
 * 纯软件看门狗，不改任何线上协议。
 */
#define COM_OFFLINE_TIMEOUT_MS  (100U)

static uint32_t com_last_rx_cnt  = 0;   // 上一次比对时的接收帧计数
static uint32_t com_last_rx_tick = 0;   // 上一次收到上板帧的时间戳(HAL_GetTick)

//底盘freertos函数
void ChassisTask(void const * argument)
{
    //***** 注册函数区 *****//
    chassis_instance = Chassis_Register(&chassis_config);
    Referee = Referee_Register(&referee_config);
    down_instance = Com_Register(&down_com_config);
    yaw_motor = Motor_DM_Register(&Config);
    for (;;)
    {
        if(Referee != NULL && Referee->uart_instance != NULL)
        {
            chassis_instance->Chassis_power_limit = Referee->origin_data.ext_robot_status.chassis_power_limit;
        }

        if (yaw_motor != NULL && yaw_motor->can_instance != NULL &&yaw_motor->can_instance->rx_len == 8U)
        {
            chassis_instance->gimbal_yaw_angle = yaw_motor->message.out_position;
        }

        /* 板间通讯：解算本周期底盘模式，上板掉线一律失能（含 Com_Register 失败的兜底） */
        chassis_mode_e chassis_mode = COM_CHASSIS_DISABLE;
        if (down_instance != NULL && down_instance->up_com_instance != NULL)
        {
            if (down_instance->rx_cnt != com_last_rx_cnt)          // 本周期收到了新帧
            {
                com_last_rx_cnt  = down_instance->rx_cnt;
                com_last_rx_tick = HAL_GetTick();
            }
            if ((HAL_GetTick() - com_last_rx_tick) <= COM_OFFLINE_TIMEOUT_MS &&
                down_instance->up_com_instance->RobotState == ROBOT_ALIVE)
            {
                chassis_mode = down_instance->up_com_instance->ChassisMode;
            }
        }

        switch (chassis_mode)
        {
        case COM_CHASSIS_DISABLE: //失能
            chassis_instance->Chassis_speed.Vx = 0.0f;
            chassis_instance->Chassis_speed.Vy = 0.0f;
            chassis_instance->Chassis_speed.Vw = 0.0f;
            Motor_Dji_SetCurrent(chassis_instance->chassis_motor[0], 0);
            Motor_Dji_SetCurrent(chassis_instance->chassis_motor[1], 0);
            Motor_Dji_SetCurrent(chassis_instance->chassis_motor[2], 0);
            Motor_Dji_SetCurrent(chassis_instance->chassis_motor[3], 0);
            Chassis_Transmit(chassis_instance);
            break;
        case COM_CHASSIS_NORMAL: //独立运动
            Chassis_Change_Mode(chassis_instance, CHASSIS_NORMAL);
            chassis_instance->Chassis_speed.Vx =
                chassisSlope(0.004f, chassis_instance->Chassis_speed.Vx, down_instance->up_com_instance->vx);
            chassis_instance->Chassis_speed.Vy =
                chassisSlope(0.004f, chassis_instance->Chassis_speed.Vy, down_instance->up_com_instance->vy);
            chassis_instance->Chassis_speed.Vw = 0.0f;
            Chassis_Control(chassis_instance);
            break;
        case COM_CHASSIS_FOLLOW_GIMBAL: //跟随云台
            Chassis_Change_Mode(chassis_instance, CHASSIS_FOLLOW_GIMBAL);
            chassis_instance->Chassis_speed.Vx = down_instance->up_com_instance->vx;
            chassis_instance->Chassis_speed.Vy = down_instance->up_com_instance->vy;
            chassis_instance->Chassis_speed.Vw = 0.0f;
            Chassis_Control(chassis_instance);
            break;
        case COM_CHASSIS_GYROSCOPE: //小陀螺
            Chassis_Change_Mode(chassis_instance, CHASSIS_GYROSCOPE);
            chassis_instance->Chassis_speed.Vx = down_instance->up_com_instance->vx;
            chassis_instance->Chassis_speed.Vy = down_instance->up_com_instance->vy;
            chassis_instance->Chassis_speed.Vw = chassis_instance->Gyroscope_Speed;
            Chassis_Control(chassis_instance);
            break;
        }

        /* 回传本板状态：上板 Com_Decode 解析的就是这一帧（byte0 的状态位），与本板是否失能无关 */
        if (down_instance != NULL && down_instance->down_com_instance != NULL)
        {
            down_instance->down_com_instance->RobotState  = ROBOT_ALIVE;
            down_instance->down_com_instance->ChassisMode = chassis_mode;
            Com_Encode(down_instance);
        }
        osDelay(2);
    }
}

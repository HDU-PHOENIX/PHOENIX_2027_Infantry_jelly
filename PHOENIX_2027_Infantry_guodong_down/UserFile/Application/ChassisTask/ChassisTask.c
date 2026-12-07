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
//yaw电机config
static DmMotorInitConfig_s Config={
    .type = J8006,
	.control_mode = DM_POSITION,
		  .topic_name = "yaw_motor",
		  .can_config = {
		.can_number = 2,
		.tx_id = 0x01,
		.rx_id = 0x11,
	},
	.parameters = {
		.pos_max=0.0f,
		.tor_max=0.0f,
		.vel_max=0.0f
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
        .kp = 0.0f,
        .ki = 0.0f,
        .kd = 0.0f,
        .angle_max = 0.0f,
        .i_max = 0.0f,
        .out_max = 0.0f,
    },
    .omni_steering_message ={
        .wheel_radius = 0.0765f,
        .chassis_radius = 0.27830149f,
    },
    .gimbal_yaw_zero = 0.0f,
    .Gyroscope_Speed = 0.0f,
};
//板间通讯config
CanInitConfig_s down_com_config = {
    .topic_name = "DOWN_COM",
    .can_number = 2,
    .rx_id = 0x99,
    .tx_id = 0x98
};
//***** 实例注册区 *****//
DmMotorInstance_s *yaw_motor;
RefereeInstance_s *Referee;
ChassisInstance_s* chassis_instance;
ComInstance_s *down_instance;

//底盘freertos函数
void ChassisTask(void const * argument)
{
    //***** 注册函数区 *****//
    chassis_instance = Chassis_Register(&chassis_config);
    yaw_motor = Motor_DM_Register (&Config);
    Referee = Referee_Register(&referee_config);
    down_instance = Com_Register(&down_com_config);
    for (;;)
    {
        if(Referee != NULL && Referee->uart_instance != NULL)
        {
            chassis_instance->Chassis_power_limit = Referee->origin_data.ext_robot_status.chassis_power_limit;
        }
        chassis_instance->gimbal_yaw_angle = yaw_motor->message.out_position;

        switch (down_instance->up_com_instance->ChassisMode)
        {
        case COM_CHASSIS_DISABLE: //失能
            chassis_instance->Chassis_speed.Vx = 0.0f;
            chassis_instance->Chassis_speed.Vy = 0.0f;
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
            Chassis_Control(chassis_instance);
            break;
        case COM_CHASSIS_FOLLOW_GIMBAL: //跟随云台
            Chassis_Change_Mode(chassis_instance, CHASSIS_FOLLOW_GIMBAL);
            chassis_instance->Chassis_speed.Vx = down_instance->up_com_instance->vx;
            chassis_instance->Chassis_speed.Vy = down_instance->up_com_instance->vy;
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
        osDelay(1);
    }
}

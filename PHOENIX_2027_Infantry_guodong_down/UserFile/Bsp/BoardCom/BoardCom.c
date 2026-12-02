//
// Created by 朱泽超 on 2026/12/1.
//

#include "BoardCom.h"
#include "robot_config.h"
#include <stdlib.h>
#include <string.h>

static int float_to_uint(const float x_float, const float x_min, const float x_max, const int bits){
    const float span = x_max - x_min;
    const float offset = x_min;
    return (int)((x_float - offset) * ((float)((1 << bits) - 1)) / span);
}
static float uint_to_float(const int x_int, const float x_min, const float x_max, const int bits){
    const float span = x_max - x_min;
    const float offset = x_min;
    return ((float)x_int)*span/((float)((1<<bits)-1)) + offset;
}

/***** 通讯解算 *****/
//上板
#ifdef UP_BOARD
static void Com_Decode(CanInstance_s *can_instance)
{
    if (can_instance == NULL)
        return;

    const uint8_t *rx_buff = can_instance->rx_buff;
    ComInstance_s *Com_instance = (ComInstance_s *)can_instance->parent_ptr;

    Com_instance->down_com_instance->RobotState  = (RobotState_e)  (rx_buff[0] >> 6);
    Com_instance->down_com_instance->ChassisMode = (ChassisMode_e)((rx_buff[0] >> 3) & 0x03);
}
#endif
//下板
#ifdef DOWN_BOARD
static void Com_Decode(CanInstance_s *can_instance)
{
    if (can_instance == NULL)
        return;

    const uint8_t *rx_buff = can_instance->rx_buff;
    ComInstance_s *Com_instance = (ComInstance_s *)can_instance->parent_ptr;

    Com_instance->up_com_instance->RobotState  = (RobotState_e)  (rx_buff[0] >> 6);
    Com_instance->up_com_instance->ChassisMode = (ChassisMode_e)((rx_buff[0] >> 3) & 0x03);

}
#endif

/***** 通讯加密 *****/
//上板
#ifdef UP_BOARD
void Com_Encode(ComInstance_s *com_instance)
{
    if (com_instance == NULL)
        return;

    const uint8_t robotstate_tmp  = (uint8_t)com_instance->down_com_instance->RobotState;
    const uint8_t chassismode_tmp = (uint8_t)com_instance->down_com_instance->ChassisMode;
    const int16_t vx_tmp = float_to_uint(com_instance->up_com_instance->vx, 0.0f, 0.0f, 12);
    const int16_t vy_tmp = float_to_uint(com_instance->up_com_instance->vy, 0.0f, 0.0f, 12);

    com_instance->can_instance->tx_buff[0] = (robotstate_tmp & 0x03)  << 6 |
                                             (chassismode_tmp)        << 3 ;
    com_instance->can_instance->tx_buff[1] =  vx_tmp >> 4;
    com_instance->can_instance->tx_buff[2] = (vx_tmp & 0x0F) << 4 | (vy_tmp >> 8);
    com_instance->can_instance->tx_buff[3] =  vy_tmp & 0xFF;
    com_instance->can_instance->tx_buff[4] = 0x00;
    com_instance->can_instance->tx_buff[5] = 0x00;
    com_instance->can_instance->tx_buff[6] = 0x00;
    com_instance->can_instance->tx_buff[7] = 0x00;

    Can_Transmit(com_instance->can_instance);
}
#endif
//下板
#ifdef DOWN_BOARD
void Com_Encode(ComInstance_s *com_instance)
{
    if (com_instance == NULL)
        return;

    const uint8_t robotstate_tmp  = (uint8_t)com_instance->down_com_instance->RobotState;
    const uint8_t chassismode_tmp = (uint8_t)com_instance->down_com_instance->ChassisMode;
    const int16_t vx_tmp = float_to_uint(com_instance->up_com_instance->vx, 0.0f, 0.0f, 12);
    const int16_t vy_tmp = float_to_uint(com_instance->up_com_instance->vy, 0.0f, 0.0f, 12);

    com_instance->can_instance->tx_buff[0] = (robotstate_tmp & 0x03)  << 6 |
                                             (chassismode_tmp)        << 3 ;
    com_instance->can_instance->tx_buff[1] =  vx_tmp >> 4;
    com_instance->can_instance->tx_buff[2] = 0x00;
    com_instance->can_instance->tx_buff[3] = 0x00;
    com_instance->can_instance->tx_buff[4] = 0x00;
    com_instance->can_instance->tx_buff[5] = 0x00;
    com_instance->can_instance->tx_buff[6] = 0x00;
    com_instance->can_instance->tx_buff[7] = 0x00;

    Can_Transmit(com_instance->can_instance);
}
#endif

ComInstance_s *Com_Register(CanInitConfig_s *config)
{
    ComInstance_s *Com_instance = (ComInstance_s *)user_malloc(sizeof(ComInstance_s));
    if (Com_instance == NULL)
    {
        return NULL;
    }
    memset(Com_instance, 0, sizeof(ComInstance_s));

    config->parent_ptr = Com_instance;
    config->can_module_callback = Com_Decode;
    Com_instance->can_instance = Can_Register(config);

    return Com_instance;
}


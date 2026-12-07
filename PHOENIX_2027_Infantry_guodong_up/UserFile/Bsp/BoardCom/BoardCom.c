//
// Created by 朱泽超 on 2026/12/1.
//

#include "BoardCom.h"
#include "robot_config.h"
#include <stdlib.h>
#include <string.h>

/*
 * 板间通讯帧格式（标准帧，8 字节）：
 *   byte0   : bit7..6 = RobotState(2bit)  bit5..3 = ChassisMode(2bit)
 *   byte1   : vx[11:4]                      ┐
 *   byte2   : (vx[3:0] << 4) | vy[11:8]     ├ 只有「上板 -> 下板」带速度，
 *   byte3   : vy[7:0]                       ┘ 12bit 无符号，线性映射 COM_VEL_MIN ~ COM_VEL_MAX
 *   byte4~7 : 保留，填 0
 * 「下板 -> 上板」只回 byte0（状态），byte1~7 填 0。
 *
 * 量化说明（零速必须精确还原成 0.0）：
 *   码值 = (v - COM_VEL_MIN) * 2^COM_VEL_BITS / (COM_VEL_MAX - COM_VEL_MIN)
 *   分母用 2^BITS(4096)，不用 2^BITS-1(4095)：
 *     用 4095 时零速算出 2047.5，四舍五入成 2048，解回来是 +0.00146 m/s 的常驻微小速度；
 *     用 4096 时零速正好落在码值 2048 上，解回来精确为 0.0。
 *   编码端四舍五入后 clamp 到 [0, 4095]，解码端同样除以 4096，两边必须一致。
 *
 *   当前量程 ±6 m/s / 12bit：1 LSB = 12/4096 ≈ 0.00293 m/s，误差不超过半个 LSB(±0.0015 m/s)，
 *   也就是天然带了 ±1.5 mm/s 的死区，零速不会跑出一个极小速度。
 */

#define COM_VEL_MIN    (-6.0f)      // 速度编码下限(m/s)
#define COM_VEL_MAX    ( 6.0f)      // 速度编码上限(m/s)
#define COM_VEL_BITS   (12)         // 速度编码位宽

#ifdef UP_BOARD
/**
 * @brief 浮点速度 -> 无符号定长整数，超范围饱和，四舍五入，负数不会污染编码位
 */
static int float_to_uint(const float x_float, const float x_min, const float x_max, const int bits)
{
    const float span = x_max - x_min;
    const float offset = x_min;
    const int   int_max = (1 << bits) - 1;          // 码值上限
    const float scale   = (float)(1 << bits);       // 分母用 2^bits，保证零速落在正中
    int x_int = (int)(((x_float - offset) * scale / span) + 0.5f);   // +0.5 四舍五入

    if (x_int < 0)       x_int = 0;
    if (x_int > int_max) x_int = int_max;
    return x_int;
}
#endif

#ifdef DOWN_BOARD
static float uint_to_float(const int x_int, const float x_min, const float x_max, const int bits)
{
    const float span = x_max - x_min;
    const float offset = x_min;
    return ((float)x_int) * span / ((float)(1 << bits)) + offset;   // 与编码端一致，除以 2^bits
}
#endif

/***** 通讯解算（接收） *****/
//上板：收到的是下板的状态
#ifdef UP_BOARD
static void Com_Decode(CanInstance_s *can_instance)
{
    if (can_instance == NULL)
        return;

    ComInstance_s *Com_instance = (ComInstance_s *)can_instance->parent_ptr;
    if (Com_instance == NULL || Com_instance->down_com_instance == NULL)
        return;

    Com_instance->rx_cnt++;    // 收到帧计数（调试用）

    const uint8_t *rx_buff = can_instance->rx_buff;

    Com_instance->down_com_instance->RobotState  = (RobotState_e)  (rx_buff[0] >> 6);
    Com_instance->down_com_instance->ChassisMode = (chassis_mode_e)((rx_buff[0] >> 3) & 0x03);
}
#endif
//下板：收到的是上板的指令（状态 + 模式 + 速度）
#ifdef DOWN_BOARD
static void Com_Decode(CanInstance_s *can_instance)
{
    if (can_instance == NULL)
        return;

    ComInstance_s *Com_instance = (ComInstance_s *)can_instance->parent_ptr;
    if (Com_instance == NULL || Com_instance->up_com_instance == NULL)
        return;

    Com_instance->rx_cnt++;    // 收到帧计数（调试用）

    const uint8_t *rx_buff = can_instance->rx_buff;

    Com_instance->up_com_instance->RobotState  = (RobotState_e)  (rx_buff[0] >> 6);
    Com_instance->up_com_instance->ChassisMode = (chassis_mode_e)((rx_buff[0] >> 3) & 0x03);
    Com_instance->up_com_instance->vx = uint_to_float((int)((rx_buff[1] << 4) | (rx_buff[2] >> 4)),
                                                      COM_VEL_MIN, COM_VEL_MAX, COM_VEL_BITS);
    Com_instance->up_com_instance->vy = uint_to_float((int)(((rx_buff[2] & 0x0F) << 8) | rx_buff[3]),
                                                      COM_VEL_MIN, COM_VEL_MAX, COM_VEL_BITS);
}
#endif

/***** 通讯加密（发送） *****/
//上板：发的是上板自己的状态和底盘指令
#ifdef UP_BOARD
void Com_Encode(ComInstance_s *com_instance)
{
    if (com_instance == NULL || com_instance->can_instance == NULL)
        return;
    if (com_instance->up_com_instance == NULL)
        return;

    const uint8_t  robotstate_tmp  = (uint8_t)com_instance->up_com_instance->RobotState;
    const uint8_t  chassismode_tmp = (uint8_t)com_instance->up_com_instance->ChassisMode;
    const uint16_t vx_tmp = (uint16_t)float_to_uint(com_instance->up_com_instance->vx,
                                                    COM_VEL_MIN, COM_VEL_MAX, COM_VEL_BITS);
    const uint16_t vy_tmp = (uint16_t)float_to_uint(com_instance->up_com_instance->vy,
                                                    COM_VEL_MIN, COM_VEL_MAX, COM_VEL_BITS);

    com_instance->can_instance->tx_buff[0] = (uint8_t)(((robotstate_tmp  & 0x03) << 6) |
                                                       ((chassismode_tmp & 0x03) << 3));
    com_instance->can_instance->tx_buff[1] = (uint8_t)(vx_tmp >> 4);
    com_instance->can_instance->tx_buff[2] = (uint8_t)(((vx_tmp & 0x0F) << 4) | (vy_tmp >> 8));
    com_instance->can_instance->tx_buff[3] = (uint8_t)(vy_tmp & 0xFF);
    com_instance->can_instance->tx_buff[4] = 0x00;
    com_instance->can_instance->tx_buff[5] = 0x00;
    com_instance->can_instance->tx_buff[6] = 0x00;
    com_instance->can_instance->tx_buff[7] = 0x00;

    com_instance->tx_cnt++;
    Can_Transmit(com_instance->can_instance);
}
#endif
//下板：只回自己的状态，速度不归下板发
#ifdef DOWN_BOARD
void Com_Encode(ComInstance_s *com_instance)
{
    if (com_instance == NULL || com_instance->can_instance == NULL)
        return;
    if (com_instance->down_com_instance == NULL)
        return;

    const uint8_t robotstate_tmp  = (uint8_t)com_instance->down_com_instance->RobotState;
    const uint8_t chassismode_tmp = (uint8_t)com_instance->down_com_instance->ChassisMode;

    com_instance->can_instance->tx_buff[0] = (uint8_t)(((robotstate_tmp  & 0x03) << 6) |
                                                       ((chassismode_tmp & 0x03) << 3));
    com_instance->can_instance->tx_buff[1] = 0x00;
    com_instance->can_instance->tx_buff[2] = 0x00;
    com_instance->can_instance->tx_buff[3] = 0x00;
    com_instance->can_instance->tx_buff[4] = 0x00;
    com_instance->can_instance->tx_buff[5] = 0x00;
    com_instance->can_instance->tx_buff[6] = 0x00;
    com_instance->can_instance->tx_buff[7] = 0x00;

    com_instance->tx_cnt++;
    Can_Transmit(com_instance->can_instance);
}
#endif

ComInstance_s *Com_Register(CanInitConfig_s *config)
{
    if (config == NULL)
        return NULL;

    ComInstance_s *Com_instance = (ComInstance_s *)user_malloc(sizeof(ComInstance_s));
    if (Com_instance == NULL)
        return NULL;
    memset(Com_instance, 0, sizeof(ComInstance_s));

    /*
     * 两个消息结构体必须先分配好再注册 CAN：
     * CAN 一旦启动，接收中断里的 Com_Decode 就会往它们里面写数据，
     * 指针还是 NULL 时写进去会直接进 HardFault（这就是之前 up_instance 没有数据的根因）。
     */
    Com_instance->up_com_instance   = (Up_ComMessage_s *)user_malloc(sizeof(Up_ComMessage_s));
    Com_instance->down_com_instance = (Down_ComMessage_s *)user_malloc(sizeof(Down_ComMessage_s));
    if (Com_instance->up_com_instance == NULL || Com_instance->down_com_instance == NULL)
    {
        if (Com_instance->up_com_instance   != NULL) user_free(Com_instance->up_com_instance);
        if (Com_instance->down_com_instance != NULL) user_free(Com_instance->down_com_instance);
        user_free(Com_instance);
        return NULL;
    }
    memset(Com_instance->up_com_instance,   0, sizeof(Up_ComMessage_s));
    memset(Com_instance->down_com_instance, 0, sizeof(Down_ComMessage_s));

    config->parent_ptr = Com_instance;
    config->can_module_callback = Com_Decode;
    Com_instance->can_instance = Can_Register(config);

    if (Com_instance->can_instance == NULL)
    {
        user_free(Com_instance->up_com_instance);
        user_free(Com_instance->down_com_instance);
        user_free(Com_instance);
        return NULL;
    }

    return Com_instance;
}

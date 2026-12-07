//
// Created by 朱泽超 on 2026/11/8.
//

#ifndef PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBALTASK_H
#define PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBALTASK_H

//底盘速度灵敏度：满杆(±660) 去掉 30 死区后约 ±630，对应 ±6 m/s（与 BoardCom 里 COM_VEL 的 ±6 m/s 量程对齐）
//注意：GIMBAL_SENSITIVITY(0.01f/660.0f) 是"每毫秒角度增量"，底盘这里是直接换算成 m/s，不能混用；
//      用 0.01f 会让满杆只有 0.01 m/s（等于没数据）
#define CHASSIS_SENSITIVITY (6.0f/630.0f)

#endif //PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBALTASK_H

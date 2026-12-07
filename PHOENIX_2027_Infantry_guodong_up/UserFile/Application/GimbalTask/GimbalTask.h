//
// Created by 朱泽超 on 2026/11/8.
//

#ifndef PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBALTASK_H
#define PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBALTASK_H

//底盘速度灵敏度：满杆(±660) 对应 ±4 m/s
//注意：这里和 GIMBAL_SENSITIVITY(0.01f/660.0f) 不同，云台那个是"每毫秒角度增量"，
//      底盘这里是直接换算成 m/s，用 0.01f 会让满杆只有 0.01 m/s（等于没数据）
#define CHASSIS_SENSITIVITY (6.0f/630.0f)

#endif //PHOENIX_2027_INFANTRY_GUODONG_UP_GIMBALTASK_H

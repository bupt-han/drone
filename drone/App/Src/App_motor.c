#include "App_motor.h"

int16_t last_gyro_x_out = 0;
int16_t last_gyro_y_out = 0;
int16_t last_gyro_z_out = 0;

// int16_t last_accel_x_out = 0;
void App_Motor_GetAG_ByFilter(A_G_Struct_t *ag_struct)
{
    Int_MPU6050_ReadDataByCalibration(&ag_struct->accel, &ag_struct->gyro);

    // 套用滤波器

    ag_struct->gyro.x = Common_LPF(ag_struct->gyro.x, last_gyro_x_out, 0.15);
    ag_struct->gyro.y = Common_LPF(ag_struct->gyro.y, last_gyro_y_out, 0.15);
    ag_struct->gyro.z = Common_LPF(ag_struct->gyro.z, last_gyro_z_out, 0.15);
    // 更新上一次的输出
    last_gyro_x_out = ag_struct->gyro.x;
    last_gyro_y_out = ag_struct->gyro.y;
    last_gyro_z_out = ag_struct->gyro.z;

    // 针对加速度（加速度噪音更多） 我们使用卡尔曼滤波器进行滤波
    // printf("%d,", ag_struct->accel.x); // 打印加速度 x 的原始数据

    // int16_t temp_accel_x_filter = Common_LPF(ag_struct->accel.x, last_accel_x_out, 0.15);
    // last_accel_x_out = temp_accel_x_filter;
    // printf("%d,", temp_accel_x_filter); // 一阶低通滤波 加速度 x 的效果

    ag_struct->accel.x = Common_Filter_KalmanFilter(&kfs[0], ag_struct->accel.x);
    ag_struct->accel.y = Common_Filter_KalmanFilter(&kfs[1], ag_struct->accel.y);
    ag_struct->accel.z = Common_Filter_KalmanFilter(&kfs[2], ag_struct->accel.z);

    // printf("%d\n", ag_struct->accel.x);
}

Single_PID_Handle_t pitch_outter_pid = {.kp = 5.0f, .ki = 0.0f, .kd = 0.0f, .dt = 0.006};
Single_PID_Handle_t pitch_inner_pid = {.kp = -2.0f, .ki = 0.0f, .kd = -0.09f, .dt = 0.006};
// Single_PID_Handle_t pitch_inner_pid = {.kp = -2.0f, .ki = 0.0f, .kd = -1.0f, .dt = 0.006};

Single_PID_Handle_t roll_outter_pid = {.kp = 5.0f, .ki = 0.0f, .kd = 0.0f, .dt = 0.006};
Single_PID_Handle_t roll_inner_pid = {.kp = 2.0f, .ki = 0.0f, .kd = 0.09f, .dt = 0.006};

Single_PID_Handle_t yaw_outter_pid = {.kp = 2.0f, .ki = 0.0f, .kd = 0.0f, .dt = 0.006};
Single_PID_Handle_t yaw_inner_pid = {.kp = 4.0f, .ki = 0.0f, .kd = 0.0f, .dt = 0.006};

void App_Motor_RunPID(RcData_t *rc_data, EulerAngle_Struct *euler, A_G_Struct_t *ag_struct)
{
    // 运行串级PID
    pitch_outter_pid.target = (rc_data->pitch - 500) * 0.03;
    roll_outter_pid.target = (rc_data->roll - 500) * 0.03;
    yaw_outter_pid.target = (rc_data->yaw - 500) * 0.03;

    pitch_outter_pid.measure = euler->pitch;
    roll_outter_pid.measure = euler->roll;
    yaw_outter_pid.measure = euler->yaw;

    pitch_inner_pid.measure = ag_struct->gyro.y * 4000.0 / 65535; // 转成正常的角速度
    // printf("%f\n", pitch_inner_pid.measure);
    roll_inner_pid.measure = ag_struct->gyro.x * 4000.0 / 65535;
    yaw_inner_pid.measure = ag_struct->gyro.z * 4000.0 / 65535;

    Common_Serial_PID(&pitch_outter_pid, &pitch_inner_pid);
    Common_Serial_PID(&roll_outter_pid, &roll_inner_pid);
    Common_Serial_PID(&yaw_outter_pid, &yaw_inner_pid);
}
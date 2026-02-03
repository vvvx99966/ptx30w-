#ifndef PTX30W_HAL_H
#define PTX30W_HAL_H

#include <stdint.h>
#include <stdbool.h>

// ==========================================
//           硬件引脚定义 (根据实际修改)
// ==========================================
#define PTX_PIN_SDA  6   
#define PTX_PIN_SCL  7   
#define PTX_PIN_EN   26  // SM Pin
#define PTX_PIN_INT  28  // IQR Pin

// ==========================================
//           HAL 开放接口 (Core层调用)
// ==========================================

// 初始化 GPIO 和 I2C 总线
void PTX_HAL_Init(void);

// 毫秒延时
void PTX_HAL_DelayMs(uint32_t ms);

// 控制 Enable/SM 引脚
void PTX_HAL_Set_Enable_Pin(bool enable);

// 读取中断引脚状态
bool PTX_HAL_Get_IRQ_State(void);

// I2C 写事务 (封装好的)
bool PTX_HAL_I2C_Write(uint8_t dev_addr, uint8_t *data, uint16_t len);

// I2C 读事务
bool PTX_HAL_I2C_Read(uint8_t dev_addr, uint8_t *data, uint16_t len);

// I2C 复合写读事务 (Repeated Start)
bool PTX_HAL_I2C_WriteRead(uint8_t dev_addr, uint8_t *tx_data, uint16_t tx_len, uint8_t *rx_data, uint16_t rx_len);

uint8_t _Drv_SoftI2C_ScanDevices(void);//

#endif // PTX30W_HAL_H
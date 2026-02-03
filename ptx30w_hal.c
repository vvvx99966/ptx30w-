#include "ptx30w_hal.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "driver/i2c_types.h"

// PTX30W 硬件引脚定义

#define I2C_MASTER_PORT_NUM         I2C_NUM_0       // 使用 I2C 控制器 0
#define I2C_MASTER_FREQ_HZ          100000          // I2C 时钟频率 100kHz
#define I2C_MASTER_TIMEOUT_MS       100             // 通信超时时间 100ms

//  I2C 设备句柄 
static i2c_master_bus_handle_t  bus_handle = NULL;
static i2c_master_dev_handle_t  ptx_device_handle = NULL;

//============================================================================
//===== I2C 初始化 =====
//============================================================================

/**
 * @brief 初始化硬件 I2C 总线并挂载 PTX30W 设备
 * @note  这是 PTX30W Core 层调用的 HAL 初始化函数
 */

void PTX_HAL_Init(void)
{
    // --- 1. 配置 I2C 总线 （启用iic硬件） ---
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,   //时钟源
        .i2c_port = I2C_MASTER_PORT_NUM,     //使用 I2C0
        .scl_io_num = PTX_PIN_SCL,            // SCL 引脚
        .sda_io_num = PTX_PIN_SDA,           // SDA 引脚
        .glitch_ignore_cnt = 7,               // [抗干扰] 开启硬件滤波，过滤7个系统时钟周期的毛刺
        .flags.enable_internal_pullup = true, // [抗干扰] 启用内部上拉 
    };
    // 关键！创建总线句柄
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &bus_handle));  //第一个参数是输入配置，第二个参数是输出的句柄

    // --- 2. 配置 I2C 从设备  ---
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, //地址长度
        .device_address = 0x4B,              //从 设备地址
        .scl_speed_hz = I2C_MASTER_FREQ_HZ, // 100kHz，标准iic模式
    };

    // 挂载设备，获取操作句柄
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_cfg, &ptx_device_handle));//第一个参数是总线句柄，第二个参数是输入设备配置，第三个参数是输出的设备句柄
}


//============================================================================
//===== I2C 读写接口实现 =====
//============================================================================
/**
 * @brief  I2C 写数据 
 */
bool PTX_HAL_I2C_Write(uint8_t dev_addr, uint8_t *data, uint16_t len)
{
    // 调用 ESP API: i2c_master_transmit
    // 自动处理 Start -> Address(W) -> Data... -> Stop
    esp_err_t ret = i2c_master_transmit(ptx_device_handle, data, len, I2C_MASTER_TIMEOUT_MS);
    return (ret == ESP_OK);  //如果判断成功则返回 true，不同MCU只需修改
}


/**
 * @brief  I2C 读数据
 */
bool PTX_HAL_I2C_Read(uint8_t dev_addr, uint8_t *data, uint16_t len)
{
    // 调用 ESP API: i2c_master_receive
    // 自动处理 Start -> Address(R) -> Read... -> Stop
    esp_err_t ret = i2c_master_receive(ptx_device_handle, data, len, I2C_MASTER_TIMEOUT_MS);
    return (ret == ESP_OK);
}


/**
 * @brief  I2C 复合写读 (Repeated Start)
 * @note   ptx30w 芯片通信必须使用此函数，它都是写完后紧接读操作
 */
bool PTX_HAL_I2C_WriteRead(uint8_t dev_addr, uint8_t *tx_data, uint16_t tx_len, uint8_t *rx_data, uint16_t rx_len)
{
    // 自动处理 Start -> Address(W) -> Write Data -> Repeated Start -> Address(R) -> Read Data -> Stop
    esp_err_t ret = i2c_master_transmit_receive(
        ptx_device_handle, 
        tx_data, tx_len, 
        rx_data, rx_len, 
        I2C_MASTER_TIMEOUT_MS
    );

    return (ret == ESP_OK);
}


//============================================================================
//===== 其他底层函数实现 =====
//============================================================================
void PTX_HAL_DelayMs(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

bool PTX_HAL_Get_IRQ_State(void)
{
    return gpio_get_level(PTX_PIN_INT);
}

void PTX_HAL_Set_Enable_Pin(bool enable)
{
    gpio_set_level(PTX_PIN_EN, enable ? 1 : 0);
}

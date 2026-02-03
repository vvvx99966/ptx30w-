#include "ptx30w_hal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"
#include "driver/gpio.h"
#include "ptx_lite/ptx30w_core.h"
#include <stdio.h>
#define SM_Init_Pin 26
#define IQR_Init_Pin 28

//=========初始化PTX30W辅助引脚=========
void init_PTX30_auxiliary_Pins(void)
{
    // 1. 配置 SM 引脚 (输出，用于控制开关机)
    gpio_config_t sm_conf = {    //
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT, 
        .pin_bit_mask = (1ULL << SM_Init_Pin),
        .pull_down_en = 0,
        .pull_up_en = 0,
    };
    gpio_config(&sm_conf);
    gpio_set_level(SM_Init_Pin, 0); // SM=0 正常工作

    // 2. 配置 IQR 引脚 
    // PTX30W 的 IRQ 通常是开漏或推挽。为了保险，我们开弱上拉。
    gpio_config_t irq_conf = {
        .intr_type = GPIO_INTR_DISABLE, // 不用硬件中断，用软件轮询电平
        .mode = GPIO_MODE_INPUT,        // 必须是输入！
        .pin_bit_mask = (1ULL << IQR_Init_Pin),
        .pull_down_en = 0,
        .pull_up_en = 1,     // 开启上拉，防止悬空乱跳
    };
    gpio_config(&irq_conf);
}

void app_main(void)
{
    init_PTX30_auxiliary_Pins(); 
    ptx_err_t err = PTX_Core_Init();
    
    if (err == ptxStatus_Success) {
        printf("PTX Init SUCCESS. Device is ALIVE & Params Applied.\n");
    } else {
        printf("\n[FATAL] PTX Init FAILED (Err: %d)\n", err);
        // 这里可以根据需要决定是否 return
    }
    
    printf("\n--- Monitoring Loop ---\n");

    while (1) {
        // 1. 执行监控业务 
        PTX_Core_RunMonitor();
        
        // 2. 任务调度延时 
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/*==== 调试日志===== */
//如果电池低于3.3v以下，使用ptx30 config tool中的"NFC-Forum Charging "是无法充电的。
//必须先用Debug键里面“Turn on Rf output”（也是充电）把电池电压冲到3.0v以上，才能开始看到波形
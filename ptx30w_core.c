/**
 * @file ptx30w_core.c
 * @brief Renesas PTX30W 无线充电接收芯片核心驱动
 * @note  基于 Datasheet Figure 29 & 36 开发
 */

/*  一个标准的HIP协议是这样构成的：
    len(2B)  +  FCB (1B) + Payload(NBytes) + CRC(2B)*/

/*  FCB 共8bit 高四位为 OPCODE，低四位为的 1 2 分别为 crc使能 和 RAK请求应答 */

#include "ptx30w_core.h"
#include "ptx30w_hal.h"
#include <string.h>
#include <stdio.h>

/* =========================================================================
 *                              配置与宏定义
 * ========================================================================= */
#define PTX_I2C_ADDR 0x4B
// HIP层   操作码 (Opcodes)
#define FCB_OPCODE_RST 0x01  // 系统复位
#define FCB_OPCODE_RSS 0x02  // 读取系统状态
#define FCB_OPCODE_WMSG 0x07 // 写消息
#define FCB_OPCODE_RMSG 0x08 // 读消息
#define FCB_OPCODE_RML 0x09  // 读消息长度

// NSC 指令操作码
#define PTX_NSC_OPC_EOC 0x00      // 指令结束符 (End of Command也就是 EOC)
#define PTX_NSC_OPC_SETPARAM 0x02 // 设置参数
#define PTX_NSC_OPC_GETPARAM 0x03 // 获取参数

// 协议长度
#define HIP_HEADER_SIZE 3 // 头部长度: Length(2B) + FCB(1B)
#define HIP_CRC_SIZE 2    // CRC长度 : 2 Bytes

// ADC 转换常量 (Datasheet 第 41 页)
// VDBAT 节点的 ADC 值。
// 电压可基于以下公式计算：
// VDBAT（VDDC同理） = 12.5mV × VDBAT_ADC_VAL + 2.4V
// 注：报告的是当前电压值。如果 ADC 无法测量，VDBAT_ADC_VAL 将为 0。
#define VMON_OFFSET_MV 2400

/* ========================== CRC16 计算函数 ========================== */

// CRC16 计算公式
static uint16_t _Crc_Update(uint8_t ch, uint16_t crc)
{
    ch = (ch ^ (uint8_t)(crc & 0x00FF));
    ch = (ch ^ (ch << 4));
    return (crc >> 8) ^ ((uint16_t)ch << 8) ^ ((uint16_t)ch << 3) ^ ((uint16_t)ch >> 4);
}

static void _Crc_Append(uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;                        // 先初始化 CRC 值（计算器归零）
    for (uint16_t i = 0; i < len; i++)            // 遍历数据
        crc = _Crc_Update(data[i], crc);          // 用_Crc_Update函数计算出实际的crc值，假设是 0x1234
    crc = ~crc;                                   // 规定暗号要取反
    data[len] = (uint8_t)(crc & 0xFF);            // 从len结束位置先写入低字节（小端）
    data[len + 1] = (uint8_t)((crc >> 8) & 0xFF); // 再写入高字节
    // 例子：假设之前len是 0x07 0x01 现在经过计算后crc是 0x07 0x01 （0x34 0x12）
}

// 构建 HIP 头部
/**
 *  @brief  总长度 = Payload长度 + 1 (FCB) + 2 (CRC)
 *  @note   该函数就像快递单，里面放着 总长度+操作码
 */

static void BuildHipHeader(uint8_t *buffer, uint16_t payload_len, uint8_t opcode)
{
    uint16_t len_field = payload_len + 1 + HIP_CRC_SIZE;
    buffer[0] = (uint8_t)(len_field >> 8);       // 高位在前（大端）
    buffer[1] = (uint8_t)(len_field);            // 低位在后
    buffer[2] = (uint8_t)(0x06 | (opcode << 4)); // 控制字节: RAK=1, CRC=1
}

// ADC 值转毫伏 (mV)
/**
 *  @brief  公式: 2400mV + (ADC * 12.5mV) 具体见.c开头指引
 *  @note   这里的 *125/10 是为了避免浮点运算
 */
// --- ADC 值转毫伏 (mV) ---
static uint16_t AdcToMv(uint8_t adc)
{
    return (uint16_t)(VMON_OFFSET_MV + ((uint16_t)adc * 125 / 10));
}

/* =========================================================================
 * 底层通信函数 (I2C Transaction)
 * ========================================================================= */

/**
 * @brief 把data包装成为标准 HIP 协议传输
*/

static ptx_err_t Hip_Transaction(uint8_t opcode, uint8_t *payload, uint16_t payloadLen, uint8_t *rxBuf, uint16_t rxMax, bool isRead)
{
    uint8_t txBuf[64];
    uint8_t ackBuf[10];

    // 1. 构建头部 & 拷贝负载
    BuildHipHeader(txBuf, payloadLen, opcode);

    if (payloadLen > 0)
        memcpy(&txBuf[HIP_HEADER_SIZE], payload, payloadLen);

    // 2. 追加 CRC
    uint16_t dataLen = HIP_HEADER_SIZE + payloadLen;
    _Crc_Append(txBuf, dataLen);

    // 3. 执行 I2C 传输
    if (isRead)
    {
        // 读操作: 写头部 -> Restart -> 读数据
        if (!PTX_HAL_I2C_WriteRead(PTX_I2C_ADDR, txBuf, dataLen + HIP_CRC_SIZE, rxBuf, rxMax))
        {
            return ptxStatus_InterfaceError;
        }
    }
    else
    {
        // 写操作: 写数据 -> Restart -> 读 ACK 帧
        if (!PTX_HAL_I2C_WriteRead(PTX_I2C_ADDR, txBuf, dataLen + HIP_CRC_SIZE, ackBuf, 6))
        {
            return ptxStatus_InterfaceError;
        }
        // 检查 ACK 状态 (第3个字节)
        if (ackBuf[3] != 0x00)
        {
            printf("[错误] 指令 0x%02X 被拒绝! NAK代码: 0x%02X\n", opcode, ackBuf[3]);
            return ptxStatus_InterfaceError;
        }
    }
    return ptxStatus_Success;
}


static uint16_t Wait_Data(void)  //等待ptx拉高irq，即有data来了
{
    uint8_t rx[10];

    // 循环 50 次 (约 2.5秒超时)
    for (int i = 0; i < 50; i++)
    {
        // 读取 IRQ 引脚电平
        // 如果 IRQ 是低电平，说明没有数据，继续等待
        if (PTX_HAL_Get_IRQ_State() == 0)
        {
            PTX_HAL_DelayMs(50); // 挂起 50ms，释放 CPU 给其他任务
            continue;            // 直接进入下一次循环
        }

        // 程序跑到这里，说明 IRQ 变高了，有数据了！
        // 发送 I2C RML 指令
        if (Hip_Transaction(FCB_OPCODE_RML, NULL, 0, rx, 10, true) == ptxStatus_Success)
        {
            uint16_t len = (rx[3] << 8) | rx[4];
            if (len > 0 && len < 64)
                return len;
            /*具体流程
            1. 等待 IRQ 引脚被置位。
            2. 使用 HIP 的 RML 命令读取待处理消息的长度。(wait_data函数仅返回长度)
            3. 用户应该追加一个 RMSG 命令读取消息。RMSG 命令的有效载荷包含来自 PTX30W 的 NSC 响应或 NSC 数据消息。（就是需要用户再次调用RMSG的函数）*/
        }
        PTX_HAL_DelayMs(10);
    }
    return 0; // 超时
}

// 清空接收缓冲区
/**
 * @brief 清空芯片接收缓冲区，防止残留数据干扰后续通信
 * @note  该函数会循环读取，直到缓冲区为空
 */
static void Flush_Buffer(void) 
{
    uint8_t rx[10];
    //  循环读取5次，直到缓冲区空为止
    for (int k = 0; k < 5; k++)
    {
        // 先问一下ptx 有没有数据要读
        if (Hip_Transaction(FCB_OPCODE_RML, NULL, 0, rx, 10, true) == ptxStatus_Success)
        {
            // 解析长度，第三个字节放高8位，第四个字节放低8位
            uint16_t len = (rx[3] << 8) | rx[4];
            // 如果有数据，就读掉它
            if (len > 0 && len < 64)
            {
                uint8_t dummy[64], pl[2];
                pl[0] = (len >> 8);
                pl[1] = len & 0xFF; // 告诉芯片我们要读多少字节

                /*这里用一个dummy数组接收，我们读data到一个没用的dummy里，不处理dummy就是丢弃数据*/
                Hip_Transaction(FCB_OPCODE_RMSG, pl, 2, dummy, 64, true);
            }
            else
            {
                break; // 缓冲区已空
            }
        }
        PTX_HAL_DelayMs(20);
    }
}

/* =========================================================================
 *                    核心功能实现 (官方流程)
 * ========================================================================= */

/**
 * @brief 将处理好的寄存器参数 (ID + Value) 发送给芯片
 */
ptx_err_t ptx30wNsc_WriteRuntimeParameters(ptxRuntimeParam_t *parameters, uint8_t paramLen)
{
    if (!parameters || paramLen == 0)
        return ptxStatus_InvalidParameter;

    uint8_t buffer[64];
    uint8_t idx = 0;

    // 1. 构建 WMSG 头部 (地址 + SETPARAM 指令)
    // 使用WMSG时，规定后面数据包为addr+setparmam，而setparam前的addr统一为0x00（datasheet）
    buffer[idx++] = 0x00;
    buffer[idx++] = PTX_NSC_OPC_SETPARAM;

    // 2. 填充参数
    for (uint8_t i = 0; i < paramLen; i++)
    {
        // 直接使用翻译好的 Type (ID) 和 Value (寄存器值)
        buffer[idx++] = (uint8_t)parameters[i].Type;
        buffer[idx++] = parameters[i].Value;

        if (idx >= 60)
            break; // 防止溢出
    }

    // 3. 结束符
    buffer[idx++] = PTX_NSC_OPC_EOC; // 以0x00（EOC）结束

    // 4. 发送
    printf("[INFO] Write NSC Params (%d bytes)...\n", idx);
    if (Hip_Transaction(FCB_OPCODE_WMSG, buffer, idx, NULL, 0, false) != ptxStatus_Success)
    {
        return ptxStatus_InterfaceError;
    }

    Flush_Buffer(); // 官方代码通常会在写完后清理状态
    // 注意，这个函数并不是清理某一块指定的内存，而是直接清理ptx全部的接收缓冲区。因此不需要传入参数。
    return ptxStatus_Success;
}

/**
 * @brief 将用户的高层参数 (ptxParameter_t) 翻译为 寄存器参数 (ptxRuntimeParam_t)
 * @param ptxParameter_t是给人类看的例如 Type = ParamType_ChargeCurrent, Value = 50 (代表 50mA)
 * @param ptxRuntimeParam_t是给芯片看的 例如 Type =0x01 , Value = 0x1F (代表寄存器值)
 * @note  这里仿照官方 switch-case 和位操作逻辑
 */
ptx_err_t PTX_Core_SetRuntimeParams(ptxParameter_t *params, uint8_t paramLen)
{
    ptx_err_t status = ptxStatus_Success;

    if ((NULL != params) && (paramLen > 0) && (paramLen <= PTX30W_SYS_SET_PARAM_CNT))
    {
        // 创建中间层数组，用于存放翻译后的寄存器值
        ptxRuntimeParam_t parameters[PTX30W_SYS_SET_PARAM_CNT];
        memset(parameters, 0, sizeof(ptxRuntimeParam_t) * PTX30W_SYS_SET_PARAM_CNT);

        // 遍历并翻译
        for (uint8_t i = 0; (i < paramLen) && (ptxStatus_Success == status); ++i)
        {
            switch (params[i].Type)
            {
            case ParamType_ChargeCurrent:
                // A. 限制最小值
                // 芯片可能不支持过小的电流（比如小于 10mA），硬设会报错。
                // 所以先做一个“保底”操作。
                params[i].Value.ChargeCurrent = (params[i].Value.ChargeCurrent < PTX30W_MIN_CHARGE_CURRENT ? PTX30W_MIN_CHARGE_CURRENT : params[i].Value.ChargeCurrent);

                // B. 转换 ID
                // 把“ChargeCurrent”这个概念，映射到具体的寄存器 ID：NscParamType_BcIchgCtrl
                parameters[i].Type = NscParamType_BcIchgCtrl;

                // C. 计算寄存器值 (数学魔法)
                // 公式：Value = (Current - 1) / 2
                // 举例：如果你设 51mA。
                // (51 - 1) >> 1  =>  50 / 2  =>  25 (0x19)
                // 为什么要这样算？因为寄存器每增加 1，代表电流增加 2mA (步进值)。
                // MASK 和 POS 是为了把算出来的数放在寄存器的正确比特位上。
                parameters[i].Value = (uint8_t)(MASK_BC_ICHG_CTRL & (((params[i].Value.ChargeCurrent - 1U) >> 1U) << POS_BC_ICHG_CTRL));
                break;

            case ParamType_TerminationVoltage:
                parameters[i].Type = NscParamType_BcVtermCtrl;
                // 直接移位并掩码，不进行算术转换 (已经是枚举值)
                parameters[i].Value = (uint8_t)(MASK_BC_VTERM_CTRL & (params[i].Value.TerminationVoltage << POS_BC_VTERM_CTRL));
                break;

            case ParamType_TrickleVoltage:
                parameters[i].Type = NscParamType_BcVtrckCtrl;
                parameters[i].Value = (uint8_t)(MASK_BC_VTRK_CTRL & (params[i].Value.TrickleVoltage << POS_BC_VTRK_CTRL));
                break;

            case ParamType_RechargeVoltage:
                parameters[i].Type = NscParamType_BcVrchgCtrl;
                parameters[i].Value = (uint8_t)(MASK_BC_VRCHG_CTRL & (params[i].Value.RechargeVoltage << POS_BC_VRCHG_CTRL));
                break;

            case ParamType_ChargerEnable:
                parameters[i].Type = NscParamType_BcEnable;
                parameters[i].Value = (uint8_t)(MASK_BC_ENABLE & (params[i].Value.ChargerEnable << POS_BC_ENABLE));
                break;

            case ParamType_WptDuration:
                parameters[i].Type = NscParamType_HostWptDurationInt;
                // 这里官方代码直接赋值，未见位移，假设输入已经是格式化好的值或枚举
                parameters[i].Value = (uint8_t)params[i].Value.WptDuration;
                break;

            case ParamType_WptRequestSource:
                parameters[i].Type = NscParamType_WptReqSel;
                parameters[i].Value = (uint8_t)(MASK_WPT_REQ_SEL & (params[i].Value.WptRequest << POS_WPT_REQ_SEL));
                break;

            case ParamType_DetuneEnable:
                parameters[i].Type = NscParamType_DetuneEnable;
                parameters[i].Value = params[i].Value.DetuneEnable;
                break;

            case ParamType_NfcEnable:
                parameters[i].Type = NscParamType_NfcEnable;
                parameters[i].Value = params[i].Value.NfcEnable;
                break;

            case ParamType_LimiterVoltage:
                parameters[i].Type = NscParamType_LimThSel;
                parameters[i].Value = (uint8_t)(MASK_LIM_TH_SEL & (params[i].Value.LimiterVoltage << POS_LIM_TH_SEL));
                break;

            default:
                // 如果有暂不支持的参数，跳过或报错
                // status = ptxStatus_InvalidParameter;
                break;
            }
        }

        // 翻译完成后，调用底层写入函数
        if (ptxStatus_Success == status)
        {
            status = ptx30wNsc_WriteRuntimeParameters(parameters, paramLen);
        }
    }
    else
    {
        status = ptxStatus_InvalidParameter;
    }

    return status;
}

/**
 * @brief  初始化流程
 */
ptx_err_t PTX_Core_Init(void)
{
    PTX_HAL_Init();
    PTX_HAL_DelayMs(100);

    // 1. 复位
    printf("[INFO] RST...\n");
    uint8_t rst_pl[1] = {0x01};
    Hip_Transaction(FCB_OPCODE_RST, rst_pl, 1, NULL, 0, false); // 直接调用opcode 让系统复位
    PTX_HAL_DelayMs(100);

    // 2. 握手
    printf("[INFO] Handshake...\n");
    uint8_t rx[32], pl[1] = {21};
    if (Hip_Transaction(FCB_OPCODE_RSS, pl, 1, rx, 32, true) != ptxStatus_Success)
    {
        return ptxStatus_InterfaceError;
    }
    printf("[INFO] Connected. Ver: %02X%02X\n", rx[5], rx[6]);
    Flush_Buffer();

    printf("[INFO] Config Params...\n");

    // --------------------------------------------------------
    // 用户参数表 (注意：数组大小要足够)
    // --------------------------------------------------------
    ptxParameter_t sys_params[11]; // 预分配足够空间

    // 1. NFC
    sys_params[0].Type = ParamType_NfcEnable;
    sys_params[0].Value.NfcEnable = true;

    // 2. GPO Config (N-MOS Fix)
    sys_params[1].Type = ParamType_GpoConfig;
    sys_params[1].Value.Raw = 0x00; // Disabled/Pull-up

    // 3. Current (251mA)
    sys_params[2].Type = ParamType_ChargeCurrent;
    sys_params[2].Value.ChargeCurrent = 251;

    // 4. Termination Voltage
    sys_params[3].Type = ParamType_TerminationVoltage;
    sys_params[3].Value.TerminationVoltage = ptx30wVTerm_4V18;

    // 5. Recharge Voltage
    sys_params[4].Type = ParamType_RechargeVoltage;
    sys_params[4].Value.RechargeVoltage = ptx30wVRecharge_3V87;

    // 6. Trickle Voltage
    sys_params[5].Type = ParamType_TrickleVoltage;
    sys_params[5].Value.TrickleVoltage = ptx30wVTrickle_3V0; // 低于3.0V就用涓流充电，保护锂电池，大于3.0V就用正常充电

    // 7. Limiter
    sys_params[6].Type = ParamType_LimiterVoltage;
    sys_params[6].Value.LimiterVoltage = ptx30wLimiterVoltage_5v2;

    // 8. WPT Request (BC Auto)
    sys_params[7].Type = ParamType_WptRequestSource;
    sys_params[7].Value.WptRequest = ptx30wWptReqSel_BcControlled;

    // 9. Charger Enable (放在最后)
    sys_params[8].Type = ParamType_ChargerEnable;
    sys_params[8].Value.ChargerEnable = true;

    // 下发 9 个参数
    return PTX_Core_SetRuntimeParams(sys_params, 9);
}

ptx_err_t PTX_Core_GetStatus(ptx_status_t *status) // 循环读取ptx30w芯片的状态寄存器，并将结果存储在status结构体中
{
    if (!status)
    {
        return ptxStatus_InvalidParameter;
    }
    memset(status, 0, sizeof(ptx_status_t));

    uint8_t cmd[] = {0x00, PTX_NSC_OPC_GETPARAM}; // 发送WMSG命令，像ptx索要参数信息
    if (Hip_Transaction(FCB_OPCODE_WMSG, cmd, sizeof(cmd), NULL, 0, false) != ptxStatus_Success)
    {
        return ptxStatus_InterfaceError;
    }

    uint16_t len = Wait_Data(); // 等待IRQ引脚变高，表示有数据可读，然后读取数据长度
    if (len == 0)
    {
        return ptxStatus_TimeOut;
    }

    uint8_t rx[64], pl[2];
    pl[0] = (len >> 8);
    pl[1] = len & 0xFF;
    // 发送 RMSG 读取实际数据
    if (Hip_Transaction(FCB_OPCODE_RMSG, pl, 2, rx, len + 5, true) != ptxStatus_Success)
    {
        return ptxStatus_InterfaceError;
    }
    // 校验：回来的数据包里，操作码必须是对的
    if (rx[3] == PTX_NSC_OPC_GETPARAM) // 第4个字节是NSC 操作码
    {
        status->ChargerEnabled = rx[5] & 0x01;
        status->RfFieldDetected = rx[6] & 0x01;
        status->Error = rx[7];
        status->ChargerStatus = rx[8];
        status->VddBat_mV = AdcToMv(rx[9]);
        status->VddC_mV = AdcToMv(rx[10]);
        status->NtcStatus = rx[11];
        status->WlcpStatus = rx[12] & 0x03;
        return ptxStatus_Success;
    }
    return ptxStatus_NscProtocolError;
}


// 状态转字符串 (把机器码翻译成人类可读的文本)
static const char* _GetChargerStateStr(uint8_t status) {
    switch(status) {
        case 0x00: return "Disabled/Undefined";  // 充电功能禁用 / 充电状态未定义
        case 0x01: return "Trickle Charge (TCM)";// 涓流充电阶段（低电流预充，激活电池）
        case 0x02: return "Constant Current (CCM)";// 恒流充电阶段（主充电阶段，大电流快充）
        case 0x03: return "Constant Voltage (CVM)";// 恒压充电阶段（电压恒定，电流逐渐减小）
        case 0x04: return "Fully Charged";       // 电池完全充满
        default:   return "Unknown";             // 未知充电状态（非定义内的状态码）
    }
}


// 错误码转字符串
static const char* _GetErrorStr(uint8_t err) {
    if (err == 0x00) return "None";              // 无任何错误
    if (err & 0x01) return "IC Over-Temp";       // 充电IC过热
    if (err & 0x02) return "Protocol Error";     // 充电通信协议错误
    if (err & 0x04) return "Battery Missing";    // 未检测到电池
    if (err & 0x08) return "Battery Temp Error"; // 电池温度异常
    return "Multiple/Other Error";               // 多个错误同时发生 / 非定义内的错误类型
}

void PTX_Core_RunMonitor(void)
{
    ptx_status_t status;
    
    // 1. 获取状态
    ptx_err_t err = PTX_Core_GetStatus(&status);

    // 2. 根据结果处理显示逻辑
    if (err == ptxStatus_Success) {
        printf("\n--- Status Monitor ---\n");
        printf("Battery : %d mV\n", status.VddBat_mV);
        printf("System  : %d mV (VDDC)\n", status.VddC_mV);
        printf("Charger : [%s]\n", _GetChargerStateStr(status.ChargerStatus));
        printf("RF Field: %s\n", status.RfFieldDetected ? "YES" : "NO");
        printf("Error   : %s\n", _GetErrorStr(status.Error));
        printf("NTC Raw : 0x%02X\n", status.NtcStatus); 

        if(status.ChargerEnabled) printf("Charge  : ENABLED\n");
        else printf("Charge  : DISABLED\n");
        
    } else {
        // 通信错误则打印 "."
        printf("."); 
        fflush(stdout); // 刷新输出缓冲区，确保点立即显示
    }
}
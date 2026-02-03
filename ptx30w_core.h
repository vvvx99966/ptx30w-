#ifndef PTX30W_CORE_H
#define PTX30W_CORE_H

#include <stdint.h>
#include <stdbool.h>

/* =========================================================================
 * PART 1: 官方宏定义 (寄存器位域掩码与偏移)
 * ========================================================================= */
#define PTX30W_VMON_UV_PER_LSB      (125U)      /**< VoltageMonitor 分辨率 (12.5mV per LSB). */
#define PTX30W_VMON_OFFSET_MV       (2400U)     /**< 基础偏移电压 (2.4V). */
#define PTX30W_SYS_GET_PARAM_CNT    (8U)        /**< GET_PARAM 返回的数量 */
#define PTX30W_SYS_SET_PARAM_CNT    (11U)       /**< SET_PARAM 最大支持数量 */
#define PTX30W_HW_VERSION           (0x21)      /**< 硬件版本 */
#define PTX30W_MIN_CHARGE_CURRENT   (5)         /**< 最小允许充电电流 */

// --- 寄存器位域定义 (直接来自官方) ---
#define MASK_BC_ICHG_CTRL           (0x7F)
#define POS_BC_ICHG_CTRL            (0U)

#define MASK_BC_VTERM_CTRL          (0x1F)
#define POS_BC_VTERM_CTRL           (0U)

#define MASK_BC_VTRK_CTRL           (0xE0)
#define POS_BC_VTRK_CTRL            (5U)

#define MASK_BC_VRCHG_CTRL          (0x0F)
#define POS_BC_VRCHG_CTRL           (0U)

#define MASK_BC_ENABLE              (0x01)
#define POS_BC_ENABLE               (0U)

#define MASK_WPT_REQ_SEL            (0x03)
#define POS_WPT_REQ_SEL             (0U)

#define MASK_LIM_TH_SEL             (0x0F)
#define POS_LIM_TH_SEL              (0U)

// 针对 GPO 的宏 (你提到的 GPIO_0_CONFIG)
#define MASK_GPIO_0_CONFIG          (0x0F)
#define POS_GPIO_0_CONFIG           (0U)
/* =========================================================================
 * PART 2: 官方枚举定义
 * ========================================================================= */

// NSC 参数 ID 定义 (对应寄存器地址)
typedef enum 
{
    NscParamType_Eoc                = 0x00,
    NscParamType_BcIchgCtrl         = 0x01,
    NscParamType_BcVtermCtrl        = 0x02,
    NscParamType_BcVtrckCtrl        = 0x03,
    NscParamType_BcVrchgCtrl        = 0x04,
    NscParamType_BcEnable           = 0x05,
    NscParamType_HostWptDurationInt = 0x06,
    NscParamType_CustomNdefMsg      = 0x07,
    NscParamType_ShippingModeEnable = 0x08,
    NscParamType_WptReqSel          = 0x09,
    NscParamType_DetuneEnable       = 0x0A,
    NscParamType_NfcEnable          = 0x0B,
    NscParamType_LimThSel           = 0x0C,
     
} ptxNscParamType_t;
/*
 * ####################################################################################################################
 * TYPES
 * ####################################################################################################################
 */
typedef enum ptx30wIChargePercent
{
    ptx30wIChargePercent_100 = 0x00, /** 100% of the charging current */
    ptx30wIChargePercent_75  = 0x01, /**  75% of the charging current */
    ptx30wIChargePercent_50  = 0x02, /**  50% of the charging current */
    ptx30wIChargePercent_25  = 0x03, /**  25% of the charging current */
    ptx30wIChargePercent_0   = 0x04  /**   0% of the charging current */
} ptx30wIChargePercent_t;

typedef enum ptx30wVTerm
{
    ptx30wVTerm_3V59 = 0x00, /** Termination voltage threshold @ 3.59V */
    ptx30wVTerm_3V62 = 0x01, /** Termination voltage threshold @ 3.62V */
    ptx30wVTerm_3V65 = 0x02, /** Termination voltage threshold @ 3.65V */
    ptx30wVTerm_3V67 = 0x03, /** Termination voltage threshold @ 3.67V */
    ptx30wVTerm_3V70 = 0x04, /** Termination voltage threshold @ 3.70V */
    ptx30wVTerm_3V73 = 0x05, /** Termination voltage threshold @ 3.73V */
    ptx30wVTerm_3V75 = 0x06, /** Termination voltage threshold @ 3.75V */
    ptx30wVTerm_3V81 = 0x07, /** Termination voltage threshold @ 3.81V */
    ptx30wVTerm_3V83 = 0x08, /** Termination voltage threshold @ 3.83V */
    ptx30wVTerm_3V86 = 0x09, /** Termination voltage threshold @ 3.86V */
    ptx30wVTerm_3V91 = 0x0A, /** Termination voltage threshold @ 3.91V */
    ptx30wVTerm_3V94 = 0x0B, /** Termination voltage threshold @ 3.94V */
    ptx30wVTerm_3V97 = 0x0C, /** Termination voltage threshold @ 3.97V */
    ptx30wVTerm_4V02 = 0x0D, /** Termination voltage threshold @ 4.02V */
    ptx30wVTerm_4V08 = 0x0E, /** Termination voltage threshold @ 4.08V */
    ptx30wVTerm_4V13 = 0x0F, /** Termination voltage threshold @ 4.13V */
    ptx30wVTerm_4V16 = 0x10, /** Termination voltage threshold @ 4.16V */
    ptx30wVTerm_4V18 = 0x11, /** Termination voltage threshold @ 4.18V */
    ptx30wVTerm_4V24 = 0x12, /** Termination voltage threshold @ 4.24V */
    ptx30wVTerm_4V26 = 0x13, /** Termination voltage threshold @ 4.26V */
    ptx30wVTerm_4V29 = 0x14, /** Termination voltage threshold @ 4.29V */
    ptx30wVTerm_4V32 = 0x15, /** Termination voltage threshold @ 4.32V */
    ptx30wVTerm_4V34 = 0x16, /** Termination voltage threshold @ 4.34V */
    ptx30wVTerm_4V40 = 0x17, /** Termination voltage threshold @ 4.40V */
    ptx30wVTerm_4V42 = 0x18, /** Termination voltage threshold @ 4.42V */
    ptx30wVTerm_4V45 = 0x19, /** Termination voltage threshold @ 4.45V */
    ptx30wVTerm_4V51 = 0x1A, /** Termination voltage threshold @ 4.51V */
    ptx30wVTerm_4V53 = 0x1B, /** Termination voltage threshold @ 4.53V */
    ptx30wVTerm_4V56 = 0x1C, /** Termination voltage threshold @ 4.56V */
    ptx30wVTerm_4V59 = 0x1D, /** Termination voltage threshold @ 4.59V */
    ptx30wVTerm_4V61 = 0x1E, /** Termination voltage threshold @ 4.61V */
    ptx30wVTerm_4V65 = 0x1F  /** Termination voltage threshold @ 4.65V */
} ptx30wVTerm_t;

typedef enum ptx30wVRecharge
{
   ptx30wVRecharge_2V91 = 0x00, /** Recharge voltage threshold @ 2.91V */
   ptx30wVRecharge_3V02 = 0x01, /** Recharge voltage threshold @ 3.02V */
   ptx30wVRecharge_3V13 = 0x02, /** Recharge voltage threshold @ 3.13V */
   ptx30wVRecharge_3V23 = 0x03, /** Recharge voltage threshold @ 3.23V */
   ptx30wVRecharge_3V34 = 0x04, /** Recharge voltage threshold @ 3.34V */
   ptx30wVRecharge_3V44 = 0x05, /** Recharge voltage threshold @ 3.44V */
   ptx30wVRecharge_3V55 = 0x06, /** Recharge voltage threshold @ 3.55V */
   ptx30wVRecharge_3V66 = 0x07, /** Recharge voltage threshold @ 3.66V */
   ptx30wVRecharge_3V73 = 0x08, /** Recharge voltage threshold @ 3.73V */
   ptx30wVRecharge_3V77 = 0x09, /** Recharge voltage threshold @ 3.77V */
   ptx30wVRecharge_3V82 = 0x0A, /** Recharge voltage threshold @ 3.82V */
   ptx30wVRecharge_3V87 = 0x0B, /** Recharge voltage threshold @ 3.87V */
   ptx30wVRecharge_4V04 = 0x0C, /** Recharge voltage threshold @ 4.04V */
   ptx30wVRecharge_4V20 = 0x0D, /** Recharge voltage threshold @ 4.20V */
   ptx30wVRecharge_4V30 = 0x0E, /** Recharge voltage threshold @ 4.30V */
   ptx30wVRecharge_4V42 = 0x0F  /** Recharge voltage threshold @ 4.42V */
} ptx30wVRecharge_t;

typedef enum ptx30wVTermReduction
{
    ptx30wVTermReduction_None  = 0x00, /** No reduction **/
    ptx30wVTermReduction_1Step = 0x01, /** Reduction of BC_VTERM_CTRL by 1 step (see \ref ptx30wVTerm_t)  **/
    ptx30wVTermReduction_2Step = 0x02, /** Reduction of BC_VTERM_CTRL by 2 steps (see \ref ptx30wVTerm_t) **/
    ptx30wVTermReduction_3Step = 0x03, /** Reduction of BC_VTERM_CTRL by 3 steps (see \ref ptx30wVTerm_t) **/
    ptx30wVTermReduction_4Step = 0x04, /** Reduction of BC_VTERM_CTRL by 4 steps (see \ref ptx30wVTerm_t) **/
    ptx30wVTermReduction_5Step = 0x05, /** Reduction of BC_VTERM_CTRL by 5 steps (see \ref ptx30wVTerm_t) **/
    ptx30wVTermReduction_6Step = 0x06, /** Reduction of BC_VTERM_CTRL by 6 steps (see \ref ptx30wVTerm_t) **/
    ptx30wVTermReduction_7Step = 0x07  /** Reduction of BC_VTERM_CTRL by 7 steps (see \ref ptx30wVTerm_t) **/
} ptx30wVTermReduction_t;

typedef enum ptx30wVTrickle
{
    ptx30wVTrickle_3V0 = 0x00, /** Trickle charge voltage threshold @ 3.0V */
    ptx30wVTrickle_2V5 = 0x01, /** Trickle charge voltage threshold @ 2.5V */
    ptx30wVTrickle_2V6 = 0x02, /** Trickle charge voltage threshold @ 2.6V */
    ptx30wVTrickle_2V7 = 0x03, /** Trickle charge voltage threshold @ 2.7V */
    ptx30wVTrickle_2V8 = 0x04, /** Trickle charge voltage threshold @ 2.8V */
    ptx30wVTrickle_2V9 = 0x05, /** Trickle charge voltage threshold @ 2.9V */
    ptx30wVTrickle_3V1 = 0x06, /** Trickle charge voltage threshold @ 3.1V */
    ptx30wVTrickle_3V2 = 0x07  /** Trickle charge voltage threshold @ 3.2V */
} ptx30wVTrickle_t;

typedef enum ptx30wVdMcuMode
{
    ptx30wVdMcuMode_Output_1V8 = 0x01,  /** VdMcu is an output @ 1.8V */
    ptx30wVdMcuMode_Output_3V3 = 0x02,  /** VdMcu is an output @ 3.3V */
    ptx30wVdMcuMode_Input      = 0x03,  /** VdMcu is an input */
    ptx30wVdMcuMode_RFU                 /** RFU */
} ptx30wVdMcuMode_t;

typedef enum ptx30wIThreshSel
{
    ptx30wIThreshSel_2mA  = 0x00, /** RF-current sensor threshold set to 2 milliamperes. */
    ptx30wIThreshSel_5mA  = 0x01, /** RF-current sensor threshold set to 5 milliamperes. */
    ptx30wIThreshSel_10mA = 0x02, /** RF-current sensor threshold set to 10 milliamperes. */
    ptx30wIThreshSel_20mA = 0x03  /** RF-current sensor threshold set to 20 milliamperes. */
} ptx30wIThreshSel_t;

typedef enum ptx30wGpio0Config
{
    ptx30wGpio0Config_Disabled          = 0x00, /** GPIO disabled               */
    ptx30wGpio0Config_ErrorStatus       = 0x01, /** Error status (out)          */
    ptx30wGpio0Config_ChgStatus         = 0x02, /** Charging status (out)       */
    ptx30wGpio0Config_NfcField          = 0x03, /** NFC field present (out)     */
    ptx30wGpio0Config_WlcpDetected      = 0x04, /** WLC-P device connected (out)*/
    ptx30wGpio0Config_WlcpCtrl          = 0x05, /** WLC-P controlled (out)      */
    ptx30wGpio0Config_StartUpCircuit    = 0x06  /** Startup circuit enable (out)*/
} ptx30wGpio0Config_t;

typedef enum ptx30wGpio1Config
{
    ptx30wGpio1Config_Disabled          = 0x00, /** GPIO disabled               */
    ptx30wGpio1Config_ErrorStatus       = 0x01, /** Error status (out)          */
    ptx30wGpio1Config_ChgStatus         = 0x02, /** Charging status (out)       */
    ptx30wGpio1Config_NfcField          = 0x03, /** NFC field present (out)     */
    ptx30wGpio1Config_WlcpDetected      = 0x04, /** WLC-P device connected (out)*/
    ptx30wGpio1Config_WlcpCtrl          = 0x05  /** WLC-P controlled (out)      */
} ptx30wGpio1Config_t;

typedef enum ptx30wBcUvlo
{
    ptx30wBcUvlo_Disabled = 0x00,   /**  Under-voltage lockout disabled. */
    ptx30wBcUvlo_3V0      = 0x03    /**  Under-voltage lockout threshold @ 3.0V. */
} ptx30wBcUvlo_t;

typedef enum ptx30wWptReqSel
{
    ptx30wWptReqSel_BcControlled = 0x00, /** WPT Request controlled by internal battery charger. */
    ptx30wWptReqSel_Disabled     = 0x01, /** WPT Request permanently disabled. */
    ptx30wWptReqSel_Enabled      = 0x02  /** WPT Request permanently enabled. */
} ptx30wWptReqSel_t;

typedef enum ptx30wNtcMode
{
    ptx30wNtcMode_Period1ms         = 0x00, /** PTX30W shall update the NTC_STATUS parameter with a period of 1ms. */
    ptx30wNtcMode_PeriodOncePerWpt  = 0x01  /** PTX30W shall update the NTC_STATUS parameter once before each WPT cycle. */
} ptx30wNtcMode_t;


typedef enum ptx30wWptDuration
{
    ptx30wWptDuration_64ms      = 0x03, /** WPT Duration 64ms.    */
    ptx30wWptDuration_128ms     = 0x04, /** WPT Duration 128ms.   */
    ptx30wWptDuration_256ms     = 0x05, /** WPT Duration 256ms.   */
    ptx30wWptDuration_512ms     = 0x06, /** WPT Duration 512ms.   */
    ptx30wWptDuration_1024ms    = 0x07, /** WPT Duration 1024ms.  */
    ptx30wWptDuration_2048ms    = 0x08, /** WPT Duration 2048ms.  */
    ptx30wWptDuration_4096ms    = 0x09, /** WPT Duration 4096ms.  */
    ptx30wWptDuration_8192ms    = 0x0A, /** WPT Duration 8192ms.  */
    ptx30wWptDuration_16384ms   = 0x0B, /** WPT Duration 16384ms. */
    ptx30wWptDuration_32768ms   = 0x0C, /** WPT Duration 32768ms. */
    ptx30wWptDuration_65536ms   = 0x0D, /** WPT Duration 65536ms (~1.1 min.).   */
    ptx30wWptDuration_131072ms  = 0x0E, /** WPT Duration 131072ms (~2.2 min.).  */
    ptx30wWptDuration_262144ms  = 0x0F, /** WPT Duration 262144ms (~4.4 min.).  */
    ptx30wWptDuration_524288ms  = 0x10, /** WPT Duration 524288ms (~8.7 min.).  */
    ptx30wWptDuration_1048576ms = 0x11, /** WPT Duration 1048576ms (~17.5 min.).*/
    ptx30wWptDuration_2097152ms = 0x12, /** WPT Duration 2097152ms (~35 min.).  */
    ptx30wWptDuration_4194304ms = 0x13, /** WPT Duration 4194304ms (~70 min.).  */
    ptx30wWptDuration_Reset     = 0x1F  /** Resets the WPT duration back to what's specified in the OEM parameters. */
} ptx30wWptDuration_t;

typedef enum ptx30wIrqPolarity
{
    ptx30wIrqPolarity_ActiveHigh    = 0x00, /** Active high. */
    ptx30wIrqPolarity_ActiveLow     = 0x01  /** Active low. */
} ptx30wIrqPolarity_t;

typedef enum ptx30wResistorSetting
{
    ptx30wResistorSetting_Disabled  = 0x00, /** Resistor value of modulator set to 'open'. */
    ptx30wResistorSetting_170Ohm    = 0x01, /** Resistor value of modulator set to 170 Ohm.*/
    ptx30wResistorSetting_85Ohm     = 0x02, /** Resistor value of modulator set to 85 Ohm. */
    ptx30wResistorSetting_57Ohm     = 0x03, /** Resistor value of modulator set to 57 Ohm. */
    ptx30wResistorSetting_43Ohm     = 0x04, /** Resistor value of modulator set to 43 Ohm. */
    ptx30wResistorSetting_34Ohm     = 0x05, /** Resistor value of modulator set to 34 Ohm. */
    ptx30wResistorSetting_27Ohm     = 0x06, /** Resistor value of modulator set to 27 Ohm. */
    ptx30wResistorSetting_24Ohm     = 0x07, /** Resistor value of modulator set to 24 Ohm. */
    ptx30wResistorSetting_21Ohm     = 0x08, /** Resistor value of modulator set to 21 Ohm. */
    ptx30wResistorSetting_19Ohm     = 0x09, /** Resistor value of modulator set to 19 Ohm. */
    ptx30wResistorSetting_17Ohm     = 0x0A, /** Resistor value of modulator set to 17 Ohm. */
    ptx30wResistorSetting_15Ohm     = 0x0B, /** Resistor value of modulator set to 15 Ohm. */
    ptx30wResistorSetting_14Ohm     = 0x0C, /** Resistor value of modulator set to 14 Ohm. */
    ptx30wResistorSetting_13Ohm     = 0x0D, /** Resistor value of modulator set to 13 Ohm. */
    ptx30wResistorSetting_12Ohm     = 0x0E, /** Resistor value of modulator set to 12 Ohm. */
    ptx30wResistorSetting_11Ohm     = 0x0F  /** Resistor value of modulator set to 11 Ohm. */
} ptx30wResistorSetting_t;

typedef enum ptx30wLimiterVoltage
{
    ptx30wLimiterVoltage_3v2 = 0x02, /** Limiter voltage set to 3.2V. */
    ptx30wLimiterVoltage_3v4 = 0x03, /** Limiter voltage set to 3.4V. */
    ptx30wLimiterVoltage_3v6 = 0x04, /** Limiter voltage set to 3.6V. */
    ptx30wLimiterVoltage_3v8 = 0x05, /** Limiter voltage set to 3.8V. */
    ptx30wLimiterVoltage_4v0 = 0x06, /** Limiter voltage set to 4.0V. */
    ptx30wLimiterVoltage_4v2 = 0x07, /** Limiter voltage set to 4.2V. */
    ptx30wLimiterVoltage_4v4 = 0x08, /** Limiter voltage set to 4.4V. */
    ptx30wLimiterVoltage_4v6 = 0x09, /** Limiter voltage set to 4.6V. */
    ptx30wLimiterVoltage_4v8 = 0x0A, /** Limiter voltage set to 4.8V. */
    ptx30wLimiterVoltage_5v0 = 0x0B, /** Limiter voltage set to 5.0V. */
    ptx30wLimiterVoltage_5v2 = 0x0C  /** Limiter voltage set to 5.2V. */
} ptx30wLimiterVoltage_t;

/* =========================================================================
 * PART 3: 结构体定义
 * ========================================================================= */

// [底层] 运行时参数 (ID + Value) - 对应发送给芯片的原始数据
typedef struct 
{
    ptxNscParamType_t   Type;   /** NSC 参数 ID */
    uint8_t             Value;  /** 参数值 (寄存器值) */
} ptxRuntimeParam_t;


// ---------------- 错误码定义 ----------------


typedef enum {
    ptxStatus_Success = 0,           /* 操作成功 */
    ptxStatus_InvalidParameter,      /* 参数无效 */
    ptxStatus_InternalError,         /* 内部错误 */
    ptxStatus_NotImplemented,        /* 未实现 */
    ptxStatus_TimeOut,               /* 超时 (对方未响应) */
    ptxStatus_InterfaceError,        /* 接口错误 (I2C NAK 或 总线错误) */
    ptxStatus_NotPermitted,          /* 不允许的操作 */
    ptxStatus_NscProtocolError,      /* NSC 协议错误 (指令不对) */
    ptxStatus_InsufficientResources, /* 资源不足 */
    ptxStatus_ProtocolError,         /* HIP 协议错误 (CRC 或 长度) */
    ptxStatus_InvalidCommand,        /* 无效指令 */
    ptxStatus_NvmError,              /* NVM 写入错误 */
    ptxStatus_WrongHardware,         /* 硬件版本不匹配 */
    ptxStatus_NoAcknowledge,         /* 无 ACK */
    ptxStatus_Unrecoverable,         /* 不可恢复错误 */
    ptxStatus_MAX
} ptx_err_t;

#define PTX_OK ptxStatus_Success

// ---------------- 状态监控结构体 ----------------
typedef struct {
    bool     ChargerEnabled;    
    bool     RfFieldDetected;   
    uint8_t  Error;             
    uint8_t  ChargerStatus;     
    uint16_t VddBat_mV;         
    uint16_t VddC_mV;           
    uint8_t  NtcStatus;         
    uint8_t  WlcpStatus;        
} ptx_status_t;

// ----------------  参数配置枚举与结构体 ----------------

// 参数类型枚举 (对应 Datasheet 参数表)
typedef enum {
    ParamType_ChargeCurrent = 0,    /** 设置充电电流 (mA) */
    ParamType_TerminationVoltage,   /** 设置截止电压 (mV) */
    ParamType_TrickleVoltage,       /** 设置涓流起始电压 (mV) */
    ParamType_RechargeVoltage,      /** 设置复充电压 (mV) */
    ParamType_ChargerEnable,        /** 使能/禁用内部充电器 (bool) */
    ParamType_WptDuration,          /** WPT 超时时间 (ms) */
    ParamType_ShippingMode,         /** 进入运输模式 (bool) */
    ParamType_WptRequestSource,     /** WPT 请求源 (0=BC, 1=Host) */
    ParamType_DetuneEnable,         /** 失谐使能 (bool) */
    ParamType_NfcEnable,            /** NFC 使能 (bool) */
    ParamType_LimiterVoltage,       /** 限制器电压 (mV) */
    ParamType_RFU,                   /** Reserved for future use. */
    ParamType_GpoConfig = 0xFF 
} ptxRuntimeParamType_t;


// 参数值联合体 (根据类型选择对应字段)
typedef union {
    bool                   ChargerEnable;      // 充电器开关
    uint16_t               ChargeCurrent;      // 充电电流 (mA, 如 251)
    ptx30wVTerm_t          TerminationVoltage; // 截止电压枚举
    uint16_t               TrickleVoltage;     // 涓流电压 (mV, 如 3000)
    ptx30wVRecharge_t      RechargeVoltage;    // 复充电压枚举
    ptx30wLimiterVoltage_t LimiterVoltage;     // 限制器电压枚举
    ptx30wWptDuration_t    WptDuration;        // WPT时长枚举
    ptx30wWptReqSel_t      WptRequest;         // 请求源枚举
    bool                   DetuneEnable;       // 失谐开关
    bool                   ShippingMode;       // 运输模式开关
    bool                   NfcEnable;          // NFC开关
    uint8_t                Raw;                // 原始值 (用于 GPO 配置)
} ptxRuntimeParamValue_t;

// 单个参数配置项
typedef struct {
    ptxRuntimeParamType_t        Type;
    ptxRuntimeParamValue_t       Value;
} ptxParameter_t;


// ---------------- API 声明 ----------------
ptx_err_t PTX_Core_Init(void);
ptx_err_t PTX_Core_SetChargingCurrent(uint16_t current_mA);
ptx_err_t PTX_Core_GetStatus(ptx_status_t *status);

void PTX_Core_RunMonitor(void);
#endif// PTX30W_CORE_H
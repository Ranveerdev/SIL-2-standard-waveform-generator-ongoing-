#include <stdint.h>

// 1. Declare the external variables from your linker script
extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

// 2. Declare main()
int main(void);

// 3. Default handler for unhandled interrupts
void Default_Handler(void) {
    while (1) {
        // If we end up here, an interrupt fired but wasn't defined.
    }
}

// 4. Define weak aliases for all Cortex-M3 and STM32F103 interrupts
// (If you define these functions in your main.c, the linker will use your version instead).
#define WEAK __attribute__((weak, alias("Default_Handler")))
void NMI_Handler(void)        WEAK;
void HardFault_Handler(void)  WEAK;
void MemManage_Handler(void)  WEAK;
void BusFault_Handler(void)   WEAK;
void UsageFault_Handler(void) WEAK;
void SVC_Handler(void)        WEAK;
void DebugMon_Handler(void)   WEAK;
void PendSV_Handler(void)     WEAK;
void SysTick_Handler(void)    WEAK;
void WWDG_IRQHandler(void)    WEAK;
void PVD_IRQHandler(void)     WEAK;
void TAMPER_IRQHandler(void)  WEAK;
void RTC_IRQHandler(void)     WEAK;
void FLASH_IRQHandler(void)   WEAK;
void RCC_IRQHandler(void)     WEAK;
void EXTI0_IRQHandler(void)   WEAK;
void EXTI1_IRQHandler(void)   WEAK;
void EXTI2_IRQHandler(void)   WEAK;
void EXTI3_IRQHandler(void)   WEAK;
void EXTI4_IRQHandler(void)   WEAK;
void DMA1_Channel1_IRQHandler(void) WEAK;
void DMA1_Channel2_IRQHandler(void) WEAK;
void DMA1_Channel3_IRQHandler(void) WEAK;
void DMA1_Channel4_IRQHandler(void) WEAK;
void DMA1_Channel5_IRQHandler(void) WEAK;
void DMA1_Channel6_IRQHandler(void) WEAK;
void DMA1_Channel7_IRQHandler(void) WEAK;
void ADC1_2_IRQHandler(void)  WEAK;
void USB_HP_CAN1_TX_IRQHandler(void) WEAK;
void USB_LP_CAN1_RX0_IRQHandler(void) WEAK;
void CAN1_RX1_IRQHandler(void) WEAK;
void CAN1_SCE_IRQHandler(void) WEAK;
void EXTI9_5_IRQHandler(void) WEAK;
void TIM1_BRK_IRQHandler(void) WEAK;
void TIM1_UP_IRQHandler(void) WEAK;
void TIM1_TRG_COM_IRQHandler(void) WEAK;
void TIM1_CC_IRQHandler(void) WEAK;
void TIM2_IRQHandler(void)    WEAK;
void TIM3_IRQHandler(void)    WEAK;
void TIM4_IRQHandler(void)    WEAK;
void I2C1_EV_IRQHandler(void) WEAK;
void I2C1_ER_IRQHandler(void) WEAK;
void I2C2_EV_IRQHandler(void) WEAK;
void I2C2_ER_IRQHandler(void) WEAK;
void SPI1_IRQHandler(void)    WEAK;
void SPI2_IRQHandler(void)    WEAK;
void USART1_IRQHandler(void)  WEAK;
void USART2_IRQHandler(void)  WEAK;
void USART3_IRQHandler(void)  WEAK;
void EXTI15_10_IRQHandler(void) WEAK;
void RTC_Alarm_IRQHandler(void) WEAK;
void USBWakeUp_IRQHandler(void) WEAK;

// 5. Define the Reset Handler in C
void Reset_Handler(void) {
    // A. Copy .data from FLASH to RAM
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    // B. Zero out .bss
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0;
    }

    // C. Call main()
    main();

    // D. If main() returns, loop forever
    while (1);
}

// 6. Define the Vector Table
// Placed in the .isr_vector section so the linker puts it at 0x08000000
__attribute__((section(".isr_vector"), used, aligned(128)))
void (* const g_pfnVectors[])(void) = {
    (void (*)(void)) &_estack,   // 0: Initial Stack Pointer
    Reset_Handler,               // 1: Reset
    NMI_Handler,                 // 2: NMI
    HardFault_Handler,           // 3: Hard Fault
    MemManage_Handler,           // 4: Memory Manage Fault
    BusFault_Handler,            // 5: Bus Fault
    UsageFault_Handler,          // 6: Usage Fault
    0, 0, 0, 0,                  // 7-10: Reserved
    SVC_Handler,                 // 11: SVCall
    DebugMon_Handler,            // 12: Debug Monitor
    0,                           // 13: Reserved
    PendSV_Handler,              // 14: PendSV
    SysTick_Handler,             // 15: SysTick

    // STM32F103 Peripheral Interrupts
    WWDG_IRQHandler,             // 16: Window Watchdog
    PVD_IRQHandler,              // 17: PVD through EXTI
    TAMPER_IRQHandler,           // 18: Tamper
    RTC_IRQHandler,              // 19: RTC
    FLASH_IRQHandler,            // 20: Flash
    RCC_IRQHandler,              // 21: RCC
    EXTI0_IRQHandler,            // 22: EXTI Line 0
    EXTI1_IRQHandler,            // 23: EXTI Line 1
    EXTI2_IRQHandler,            // 24: EXTI Line 2
    EXTI3_IRQHandler,            // 25: EXTI Line 3
    EXTI4_IRQHandler,            // 26: EXTI Line 4
    DMA1_Channel1_IRQHandler,    // 27: DMA1 Channel 1
    DMA1_Channel2_IRQHandler,    // 28: DMA1 Channel 2
    DMA1_Channel3_IRQHandler,    // 29: DMA1 Channel 3
    DMA1_Channel4_IRQHandler,    // 30: DMA1 Channel 4
    DMA1_Channel5_IRQHandler,    // 31: DMA1 Channel 5
    DMA1_Channel6_IRQHandler,    // 32: DMA1 Channel 6
    DMA1_Channel7_IRQHandler,    // 33: DMA1 Channel 7
    ADC1_2_IRQHandler,           // 34: ADC1 and ADC2
    USB_HP_CAN1_TX_IRQHandler,   // 35: USB High Priority / CAN TX
    USB_LP_CAN1_RX0_IRQHandler,  // 36: USB Low Priority / CAN RX0
    CAN1_RX1_IRQHandler,         // 37: CAN RX1
    CAN1_SCE_IRQHandler,         // 38: CAN SCE
    EXTI9_5_IRQHandler,          // 39: EXTI Lines 5-9
    TIM1_BRK_IRQHandler,         // 40: TIM1 Break
    TIM1_UP_IRQHandler,          // 41: TIM1 Update
    TIM1_TRG_COM_IRQHandler,     // 42: TIM1 Trigger/Commutation
    TIM1_CC_IRQHandler,          // 43: TIM1 Capture Compare
    TIM2_IRQHandler,             // 44: TIM2
    TIM3_IRQHandler,             // 45: TIM3
    TIM4_IRQHandler,             // 46: TIM4
    I2C1_EV_IRQHandler,          // 47: I2C1 Event
    I2C1_ER_IRQHandler,          // 48: I2C1 Error
    I2C2_EV_IRQHandler,          // 49: I2C2 Event
    I2C2_ER_IRQHandler,          // 50: I2C2 Error
    SPI1_IRQHandler,             // 51: SPI1
    SPI2_IRQHandler,             // 52: SPI2
    USART1_IRQHandler,           // 53: USART1
    USART2_IRQHandler,           // 54: USART2
    USART3_IRQHandler,           // 55: USART3
    EXTI15_10_IRQHandler,        // 56: EXTI Lines 10-15
    RTC_Alarm_IRQHandler,        // 57: RTC Alarm
    USBWakeUp_IRQHandler         // 58: USB Wakeup
};

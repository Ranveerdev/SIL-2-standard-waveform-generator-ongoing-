#include <stdint.h>
#include <stddef.h>

// Register Base Addresses
#define RCC_BASE            0x40021000UL
#define RCC_CR              (*(volatile uint32_t *)(RCC_BASE + 0x00))
#define RCC_CFGR            (*(volatile uint32_t *)(RCC_BASE + 0x04))
#define RCC_APB1ENR         (*(volatile uint32_t *)(RCC_BASE + 0x1C))
#define RCC_APB2ENR         (*(volatile uint32_t *)(RCC_BASE + 0x18))

#define FLASH_BASE          0x40022000UL
#define FLASH_ACR           (*(volatile uint32_t *)(FLASH_BASE + 0x00))

#define GPIOA_BASE          0x40010800UL
#define GPIOA_CRL           (*(volatile uint32_t *)(GPIOA_BASE + 0x00))
#define GPIOA_CRH           (*(volatile uint32_t *)(GPIOA_BASE + 0x04))

// USART1 Registers
#define USART1_BASE         0x40013800UL
#define USART1_SR           (*(volatile uint32_t *)(USART1_BASE + 0x00))
#define USART1_DR           (*(volatile uint32_t *)(USART1_BASE + 0x04))
#define USART1_BRR          (*(volatile uint32_t *)(USART1_BASE + 0x08))
#define USART1_CR1          (*(volatile uint32_t *)(USART1_BASE + 0x0C))

// ADC1 Registers
#define ADC1_BASE           0x40012400UL
#define ADC1_SR             (*(volatile uint32_t *)(ADC1_BASE + 0x00))
#define ADC1_CR1            (*(volatile uint32_t *)(ADC1_BASE + 0x04))
#define ADC1_CR2            (*(volatile uint32_t *)(ADC1_BASE + 0x08))
#define ADC1_SMPR2          (*(volatile uint32_t *)(ADC1_BASE + 0x10))
#define ADC1_HTR            (*(volatile uint32_t *)(ADC1_BASE + 0x24))
#define ADC1_LTR            (*(volatile uint32_t *)(ADC1_BASE + 0x28))
#define ADC1_SQR3           (*(volatile uint32_t *)(ADC1_BASE + 0x34))
#define ADC1_DR             (*(volatile uint32_t *)(ADC1_BASE + 0x4C))

// TIM2 Registers
#define TIM2_BASE           0x40000000UL
#define TIM2_CR1            (*(volatile uint32_t *)(TIM2_BASE + 0x00))
#define TIM2_DIER           (*(volatile uint32_t *)(TIM2_BASE + 0x0C))
#define TIM2_SR             (*(volatile uint32_t *)(TIM2_BASE + 0x10))
#define TIM2_EGR            (*(volatile uint32_t *)(TIM2_BASE + 0x14))
#define TIM2_CNT            (*(volatile uint32_t *)(TIM2_BASE + 0x24))
#define TIM2_PSC            (*(volatile uint32_t *)(TIM2_BASE + 0x28))
#define TIM2_ARR            (*(volatile uint32_t *)(TIM2_BASE + 0x2C))

// NVIC Registers
#define NVIC_BASE           0xE000E100UL
#define NVIC_ISER0          (*(volatile uint32_t *)(NVIC_BASE + 0x00))
#define NVIC_ISER1          (*(volatile uint32_t *)(NVIC_BASE + 0x04))

// --- Configuration Constants ---
#define RAW_ARRAY_SIZE      64
#define UART_BUF_SIZE       512

#define HIGH_VOLTAGE_THRESHOLD  3723
#define LOW_VOLTAGE_THRESHOLD   372

// --- Global Context ---
volatile uint16_t raw_adc_array[RAW_ARRAY_SIZE];
volatile uint32_t raw_array_index = 0;

volatile char     uart_tx_buffer[UART_BUF_SIZE];
volatile uint32_t uart_head = 0;
volatile uint32_t uart_tail = 0;

// --- Critical section helpers (Cortex-M3 PRIMASK) ---
static inline uint32_t irq_save(void) {
    uint32_t pm;
    __asm volatile("mrs %0, primask\n\tcpsid i" : "=r"(pm) :: "memory");
    return pm;
}
static inline void irq_restore(uint32_t pm) {
    __asm volatile("msr primask, %0" :: "r"(pm) : "memory");
}

typedef enum{
	system_init,
	system_ADC_IRQ,
	system_UART_IRQ,
	system_UART_loading,
	system_main,
	system_halt,
	system_recovering,
	system_fault,
	system_kicking_watchdog,
	system_TIM2_IRQ
} system_state;

volatile system_state sys_current_state = system_init;
volatile system_state sys_previous_state = system_init;

// --- Prototypes ---
void clock_init_72mhz_hse(void);
void peripherals_init(void);
void emergency_reboot_peripherals(void);
void kick_watchdog_timer(void);
int  uart_send_framed(const char *s);

// --- Clock ---
void clock_init_72mhz_hse(void) {
    RCC_CR |= (1 << 16);
    while (!(RCC_CR & (1 << 17)));

    FLASH_ACR &= ~0x7;
    FLASH_ACR |= 0x2;

    RCC_CFGR &= ~((0x3 << 14) | (0x7 << 8));
    RCC_CFGR |=  ((0x3 << 14) | (0x4 << 8)); // ADCPRE=/8, PPRE1=/2

    RCC_CFGR &= ~((1 << 16) | (0xF << 18));
    RCC_CFGR |= (1 << 16) | (7 << 18);

    RCC_CR |= (1 << 24);
    while (!(RCC_CR & (1 << 25)));

    RCC_CFGR |= 0x2;
    while (((RCC_CFGR >> 2) & 0x3) != 0x2);
}

// --- Peripherals ---
void peripherals_init(void) {
    RCC_APB2ENR |= (1 << 2) | (1 << 14) | (1 << 9); // GPIOA, USART1, ADC1
    RCC_APB1ENR |= (1 << 0);                        // TIM2
    RCC_APB2ENR &= ~(1 << 10);                      // Isolate ADC2

    // PA9 USART1_TX
    GPIOA_CRH &= ~(0xF << 4);
    GPIOA_CRH |=  (0xB << 4);

    // PA1 ADC1_IN1 analog
    GPIOA_CRL &= ~(0xF << 4);

    // USART1 115200 @ 72MHz APB2
    USART1_BRR = 0x0271;
    USART1_CR1 = (1 << 13) | (1 << 3);

    // ADC1 sample time + watchdog
    ADC1_SMPR2 &= ~(0x7 << 3);
    ADC1_SMPR2 |=  (0x7 << 3);
    ADC1_SQR3 = 1;
    ADC1_HTR = HIGH_VOLTAGE_THRESHOLD;
    ADC1_LTR = LOW_VOLTAGE_THRESHOLD;

    ADC1_CR1 &= ~0x1F;
    ADC1_CR1 |= (1 << 23) | (1 << 9) | (1 << 6) | 1;
    ADC1_CR1 |= (1 << 5);   // EOCIE

    ADC1_CR2 |= (1 << 1);   // continuous
    ADC1_CR2 |= (1 << 0);   // ADON
    for (volatile int i = 0; i < 50000; i++);

    ADC1_CR2 |= (1 << 2);   // start calibration
    while (ADC1_CR2 & (1 << 2));
    for (volatile int i = 0; i < 20000; i++);

    ADC1_CR2 |= (1 << 3);   // reset calibration
    while (ADC1_CR2 & (1 << 3));
    for (volatile int i = 0; i < 20000; i++);

    // TIM2 software watchdog ~500ms
    TIM2_PSC = 7199;
    TIM2_ARR = 5000;
    TIM2_DIER |= (1 << 0);
    TIM2_CR1 |= (1 << 0) | (1 << 3);

    NVIC_ISER0 |= (1 << 18);            // ADC1_2
    NVIC_ISER0 |= (1 << 28);            // TIM2
    NVIC_ISER1 |= (1 << (37 - 32));     // USART1

    ADC1_CR2 |= (1 << 0);
}

// --- Framed, atomic UART enqueue ---
// Whole string or nothing. Never partial. Head published once at end.
int uart_send_framed(const char *s) {
	sys_current_state = system_UART_loading;
    uint32_t len = 0;
    while (s[len]) len++;

    uint32_t pm = irq_save();
    uint32_t used = (uart_head - uart_tail) & (UART_BUF_SIZE - 1);
    uint32_t free = (UART_BUF_SIZE - 1) - used;

    if (len > free) {
        irq_restore(pm);
        return 0;
    }

    uint32_t h = uart_head;
    for (uint32_t i = 0; i < len; i++) {
        uart_tx_buffer[h] = s[i];
        h = (h + 1) & (UART_BUF_SIZE - 1);
    }
    uart_head = h;
    USART1_CR1 |= (1 << 7);   // enable TXEIE
    irq_restore(pm);
    return 1;
}

// --- Recovery / watchdog ---
void emergency_reboot_peripherals(void) {
	sys_current_state = system_recovering;
    USART1_CR1 &= ~((1 << 13) | (1 << 7) | (1 << 3));
    ADC1_CR2  &= ~((1 << 0) | (1 << 1));

    uint32_t pm = irq_save();
    uart_head = 0;
    uart_tail = 0;
    raw_array_index = 0;
    irq_restore(pm);

    sys_previous_state = system_recovering;
    peripherals_init();
    sys_previous_state = system_init;
    uart_send_framed("\r\n[SYSTEM WARNING: WATCHDOG TIMEOUT RECOVERY SUCCESSFUL]\r\n");
}

void kick_watchdog_timer(void) {
	sys_current_state = system_kicking_watchdog;
    TIM2_CNT = 0;
    TIM2_CR1 |= (1 << 0);
}

// --- ISRs ---
void TIM2_IRQHandler(void) {
	sys_current_state = system_TIM2_IRQ;
    if (TIM2_SR & (1 << 0)) {
        TIM2_SR &= ~(1 << 0);
        sys_previous_state = system_TIM2_IRQ;
        emergency_reboot_peripherals();
    }
}

void ADC1_2_IRQHandler(void) {
	sys_current_state = system_ADC_IRQ;
    if (ADC1_SR & (1 << 0)) {
        ADC1_SR &= ~(1 << 0);\
        sys_previous_state = system_ADC_IRQ;
        uart_send_framed("\r\n[CRITICAL ERROR: EXTREME VOLTAGE OUT OF BOUNDS ON PA1]\r\n");
        return;
    }

    if (ADC1_SR & (1 << 1)) {
        uint16_t raw_val = (uint16_t)ADC1_DR;

        sys_previous_state = system_UART_loading;
        kick_watchdog_timer();

        if (raw_array_index < RAW_ARRAY_SIZE) {
            raw_adc_array[raw_array_index++] = raw_val;
        }

        if (raw_array_index >= RAW_ARRAY_SIZE) {
            uint32_t sum = 0;
            for (int i = 0; i < RAW_ARRAY_SIZE; i++) sum += raw_adc_array[i];
            uint32_t avg = sum / RAW_ARRAY_SIZE;
            raw_array_index = 0;

            // Build full frame on stack — no partial writes possible
            char frame[24];
            int n = 0;
            frame[n++] = 'A'; frame[n++] = 'D'; frame[n++] = 'C';
            frame[n++] = ':'; frame[n++] = ' ';

            char tmp[12]; int t = 0;
            if (avg == 0) tmp[t++] = '0';
            while (avg > 0) { tmp[t++] = (char)('0' + (avg % 10)); avg /= 10; }
            while (t > 0) frame[n++] = tmp[--t];

            frame[n++] = '\r'; frame[n++] = '\n';
            frame[n]   = '\0';

            sys_previous_state = system_kicking_watchdog;
            uart_send_framed(frame);
        }
    }
}

void USART1_IRQHandler(void) {
	sys_current_state = system_UART_IRQ;
    if ((USART1_SR & (1 << 7)) && (USART1_CR1 & (1 << 7))) {
    	sys_previous_state = system_UART_IRQ;
        kick_watchdog_timer();

        uint32_t pm = irq_save();
        if (uart_tail != uart_head) {
            USART1_DR = uart_tx_buffer[uart_tail];
            uart_tail = (uart_tail + 1) & (UART_BUF_SIZE - 1);
        } else {
            USART1_CR1 &= ~(1 << 7);
        }
        irq_restore(pm);
    }
}

int main(void) {
    clock_init_72mhz_hse();
    peripherals_init();

    while (1) {
        __asm__("wfi");
    }
}

/**
 * @file matrix.c
 * @brief Keyboard Matrix Scanning Implementation
 *
 * Row-drive / column-read scanning with per-key debounce.
 * Each key has an independent debounce counter.
 *
 * Matrix: 6 rows x 7 columns = 42 key positions
 * Row pins:  PB19, PB20, PB21, PB5, PB6, PB18
 * Col pins:  PB23, PB0, PB1, PB2, PB3, PB4, PA6
 */

#include "matrix.h"
#include "../driver/board_config.h"

/* ============================================================
 * Internal State
 * ============================================================ */

/* Current debounced key state: 1=pressed, 0=released */
static uint64_t matrix_state;

/* Previous state (for edge detection) */
static uint64_t matrix_prev_state;

/* Raw (undebounced) read from the matrix */
static uint64_t matrix_raw;

/* Per-key debounce counters */
static uint8_t debounce_counter[MATRIX_ROWS][MATRIX_COLS];

/* Flag: at least one key changed state */
static volatile uint8_t state_changed;

/* ============================================================
 * Row Pin Definitions (array for iteration)
 * ============================================================ */

/* Row pin bitmasks - all on Port B */
static const uint32_t row_pins[MATRIX_ROWS] = ROW_PINS;

/* ============================================================
 * Column Pin Definitions
 *
 * Columns 0-5 are on Port B, Column 6 is on Port A.
 * We need separate read logic for Port A vs Port B.
 * ============================================================ */

/* Column pin bitmasks on Port B (cols 0-5) */
static const uint32_t col_pins_pb[MATRIX_COLS] = {
    GPIO_Pin_23,  /* Col 0 */
    GPIO_Pin_0,   /* Col 1 */
    GPIO_Pin_1,   /* Col 2 */
    GPIO_Pin_2,   /* Col 3 */
    GPIO_Pin_3,   /* Col 4 */
    GPIO_Pin_4,   /* Col 5 */
    0             /* Col 6 is on Port A, not used here */
};

/* Col 6 is on PA6 */
#define COL6_PIN_MASK  GPIO_Pin_6

/* ============================================================
 * matrix_init
 * ============================================================ */
void matrix_init(void)
{
    /* Configure all row pins as outputs, default HIGH (inactive) */
    R32_PB_DIR |= ROW_PIN_MASK;
    R32_PB_OUT |= ROW_PIN_MASK;   /* All rows HIGH = no key active */

    /* Configure column pins PB23, PB0-4 as inputs with pull-up */
    R32_PB_DIR &= ~COL_PIN_MASK_PB;  /* Input direction */
    R32_PB_PU  |= COL_PIN_MASK_PB;   /* Enable pull-up */

    /* Configure PA6 as input with pull-up */
    R32_PA_DIR &= ~COL_PIN_MASK_PA;
    R32_PA_PU  |= COL_PIN_MASK_PA;

    /* Initialize state */
    matrix_state = 0;
    matrix_prev_state = 0;
    matrix_raw = 0;
    state_changed = 0;

    /* Clear debounce counters */
    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        for (uint8_t c = 0; c < MATRIX_COLS; c++) {
            debounce_counter[r][c] = 0;
        }
    }
}

/* ============================================================
 * Read one column's level
 * ============================================================ */
static inline uint8_t read_col(uint8_t col)
{
    if (col < MATRIX_COLS - 1) {
        /* Columns 0-5: Port B */
        return (R32_PB_PIN & col_pins_pb[col]) ? 1 : 0;
    } else {
        /* Column 6: Port A */
        return (R32_PA_PIN & COL6_PIN_MASK) ? 1 : 0;
    }
}

/* ============================================================
 * matrix_scan
 * ============================================================ */
uint8_t matrix_scan(void)
{
    uint64_t new_raw = 0;

    /*
     * Scan method: drive one row LOW at a time, read all columns.
     * When a key is pressed, it connects the driven row to the column,
     * pulling the column LOW (active low with pull-up).
     *
     * Column reads: 0 = key pressed, 1 = key released
     */

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        /* Drive current row LOW */
        R32_PB_CLR = row_pins[row];

        /* Small delay for signal propagation (~1us) */
        delay_us(1);

        /* Read all columns */
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            uint8_t level = read_col(col);
            uint8_t bit_pos = row * MATRIX_COLS + col;

            /*
             * Invert: read_col returns 1=released (pull-up), 0=pressed
             * We store 1=pressed in the raw bitmask
             */
            if (level == 0) {
                new_raw |= (1ULL << bit_pos);
            }
        }

        /* Release row (drive HIGH) */
        R32_PB_OUT |= row_pins[row];
    }

    matrix_raw = new_raw;

    /* Apply debounce: compare raw with current state */
    state_changed = 0;
    matrix_prev_state = matrix_state;

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            uint8_t bit_pos = row * MATRIX_COLS + col;
            uint8_t raw_pressed = (matrix_raw >> bit_pos) & 1;
            uint8_t cur_pressed = (matrix_state >> bit_pos) & 1;

            if (raw_pressed != cur_pressed) {
                /* Raw differs from debounced state: increment counter */
                debounce_counter[row][col]++;

                if (debounce_counter[row][col] >= DEBOUNCE_TICKS) {
                    /* Debounce threshold reached: accept the change */
                    if (raw_pressed) {
                        matrix_state |= (1ULL << bit_pos);
                    } else {
                        matrix_state &= ~(1ULL << bit_pos);
                    }
                    debounce_counter[row][col] = 0;
                    state_changed = 1;
                }
            } else {
                /* Raw matches debounced: reset counter */
                debounce_counter[row][col] = 0;
            }
        }
    }

    return state_changed;
}

/* ============================================================
 * Accessor Functions
 * ============================================================ */

uint8_t matrix_key_pressed(uint8_t row, uint8_t col)
{
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) return 0;
    uint8_t bit_pos = row * MATRIX_COLS + col;
    return (matrix_state >> bit_pos) & 1;
}

uint64_t matrix_get_state(void)
{
    return matrix_state;
}

uint64_t matrix_get_prev_state(void)
{
    return matrix_prev_state;
}

void matrix_timer_tick(void)
{
    /* Called from SysTick ISR every 1ms.
     * Currently debounce is handled in matrix_scan()
     * which is called from the main loop.
     * This function is reserved for future use
     * (e.g., timer-based debounce).
     */
}

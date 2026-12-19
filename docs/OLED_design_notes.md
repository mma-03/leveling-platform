# OLED Design Notes

## First OLED test program
For the first test (no text yet), main will need these in order:
1. Start the display
2. Clear the picture: set every pixel to off
3. Turn on some pixels: one at a time, each at position (x, y), to draw a shape
4. Send the picture to the screen

**Note:** the "picture" in the steps above is the framebuffer, which is a 1024 byte copy of the screen stored in the STM32's own memory. Changing it does not change the screen, the screen only updates when the framebuffer is sent over the I2C in step 4.

## Functions

### Public

| What main wants | Does it use the I2C bus or STM32's memory | Function name | What info does it need? | What does it return? |
|---|---|---|---|---|
| Start the display | bus | oled_init | nothing | bool |
| Clear the picture | memory | oled_clear | nothing | nothing |
| Turn on one pixel at (x,y) | memory | oled_set_pixel | (x, y) | nothing |
| Send the picture to the screen | bus | oled_update | nothing | bool |
| Send one page to the screen | bus | oled_update_page | page number (0-7) | bool |

```c
bool oled_init(void);
void oled_clear(void);
void oled_set_pixel(uint8_t x, uint8_t y);
bool oled_update(void);
bool oled_update_page(uint8_t page_number);
```

### Private
#### Constants
```c
#define OLED_WIDTH_PX 128
#define OLED_HEIGHT_PX 64
#define OLED_PAGE_HEIGHT_PX 8
#define OLED_PAGE_COUNT (OLED_HEIGHT_PX / OLED_PAGE_HEIGHT_PX)
#define OLED_BUFFER_SIZE (OLED_WIDTH_PX * OLED_PAGE_COUNT)
#define OLED_ADDRESS 0x3C
#define OLED_ADDRESS_SHIFTED (OLED_ADDRESS << 1)
#define OLED_TIMEOUT_MS 50 // Timeout must be longer than the longest transfer (full screen: 23 ms at 400kHz)
#define OLED_CONTROL_COMMANDS 0x00
#define OLED_CONTROL_DATA 0x40
#define OLED_CMD_SET_COL_RANGE 0x21
#define OLED_CMD_SET_PAGE_RANGE 0x22
```
#### framebuffer
```c
static uint8_t s_framebuffer[OLED_BUFFER_SIZE];
```

#### Helpers
```c
static bool oled_send_commands(uint8_t *bytes, uint16_t length);
static bool oled_send_data(uint8_t *bytes, uint16_t length);
```

## Decisions
- I2C bus raised to 400 kHz (Fast Mode), so a single page takes about 3 ms instead of 11.5 ms.
- The display refreshes 5 times a second (every 20 loop passes at 10 ms per pass), and only the page holding the angle is sent, so updates fit inside the 10 ms control loop.
- Off-screen pixels are ignored (clipping). Clamping would write a pixel where the caller never asked for it, and writing outside the 1024 byte framebuffer would cause a memory error.
- oled_update_page returns false for an invalid page number (outside 0-7).
- oled_init failure: main keeps a bool for whether the display started. If it didn't main reports the error once at startup and then skips all display updates.

## Test Results
- Verified a border around all four edges and an 8 x 8 square in the top-left corner. Orientation is correct, no noise left over from the OLED's RAM.



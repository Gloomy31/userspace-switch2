#include "../include/main.h"
#include "hidapi.h"

#include <fcntl.h>
#include <libusb.h>
#include <linux/input-event-codes.h>
#include <linux/input.h>
// #include <linux/uinput.h>
#include <inputtino/input.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <unistd.h>

const unsigned char INITCMD_03 [] = {0x03, 0x91, 0x00, 0x0D, 0x00, 0x08, 0x00, 0x00, 0x01, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const unsigned char SETINPUTREPORT05 [] = {0x03, 0x91, 0x00, 0x0A, 0x00, 0x04, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00,};
const unsigned char UNKNOWNCMD_07 [] = {0x07, 0x91, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
const unsigned char UNKNOWNCMD_16 [] = {0x16, 0x91, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
const unsigned char REQUEST_MAC_1501 [] = {0x15, 0x91, 0x00, 0x01, 0x00, 0x0E, 0x00, 0x02, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; 
const unsigned char LTKREQUEST_1502 [] = {0x15, 0x91, 0x00, 0x02, 0x00, 0x11, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const unsigned char UNKNOWNCMD_1503 [] = {0x15, 0x91, 0x00, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00};
const unsigned char UNKNOWNCMD_09 [] = {0x09, 0x91, 0x00, 0x07, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
const unsigned char IMUCOMMAND_0C02 [] = {0x0C, 0x91, 0x00, 0x02, 0x00, 0x04, 0x00, 0x00, 0x27, 0x00, 0x00, 0x00};
const unsigned char OUTUNKNOWNCMD_1103 [] = {0x11, 0x91, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00};
const unsigned char OUTUNKNOWNCMD_1101 [] = {0x11, 0x91, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
const unsigned char UNKNOWNCMD_0A [] = {0x0A, 0x91, 0x00, 0x08, 0x00, 0x14, 0x00, 0x00, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x35, 0x00, 0x46, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
const unsigned char IMUCOMMAND_0C04 [] = {0x0C, 0x91, 0x00, 0x04, 0x00, 0x04, 0x00, 0x00, 0x27, 0x00, 0x00, 0x00};
const unsigned char ENABLE_HAPTICS_03 [] = {0x03, 0x91, 0x00, 0x0A, 0x00, 0x04, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00};
const unsigned char OUTUNKNOWNCMD_10 [] = {0x10, 0x91, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
const unsigned char OUTUNKNOWNCMD_01 [] = {0x01, 0x91, 0x00, 0x0C, 0x00, 0x00, 0x00, 0x00};
const unsigned char ENABLE_RUMBLE_01 [] = {0x01, 0x91, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00};
const unsigned char OUTUNKNOWNCMD_03 [] = {0x03, 0x91, 0x00, 0x01, 0x00, 0x00, 0x00};
const unsigned char OUTUNKNOWNCMD_0A [] = {0x0A, 0x91, 0x00, 0x02, 0x00, 0x04, 0x00, 0x00, 0x03, 0x00, 0x00};
const unsigned char SET_PLAYER_LED_09 [] = {0x09, 0x91, 0x00, 0x07, 0x00, 0x08, 0x00, 0x00, 0x01 /* led bitfield */, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; 
const unsigned char SET_FEATURE_FLAGS [] = {0x0c, 0x91, 0x01, 0x02, 0x00, 0x04, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00};
const unsigned char CHANGE_FEATURE_FLAGS [] = {0x0c, 0x91, 0x01, 0x04, 0x00, 0x04, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00};
const unsigned char VIBRO [] = {0x0A, 0x91, 0x01, 0x02, 0x00, 0x04, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00};

typedef struct {
    const unsigned char *data;
    size_t length;
} Command;

struct ButtonMapping {
    unsigned char mask;
    int code;
    int payloadByte;
};

struct ButtonMapping buttons[] = {
    {BUTTON_A, B, 5},
    {BUTTON_B, A, 5},
    {BUTTON_X, Y, 5},
    {BUTTON_Y, X, 5},
    {BUTTON_L, LEFT_BUTTON, 7},
    {BUTTON_R, RIGHT_BUTTON, 5},
    // {BUTTON_ZL, BTN_TL2, 7},
    // {BUTTON_ZR, BTN_TR2, 5},
    {BUTTON_STICK_L, LEFT_STICK, 6},
    {BUTTON_STICK_R, RIGHT_STICK, 6},
    {BUTTON_PLUS, START, 6},
    {BUTTON_MINUS, BACK, 6},
    // {BUTTON_CAPTURE, BTN_Z, 6},
    {BUTTON_HOME, HOME, 6},
    {BUTTON_CAPTURE, TOUCHPAD_FLAG, 6},
    {BUTTON_CHAT, MISC_FLAG, 6},
    {BUTTON_GL, PADDLE3_FLAG, 8},
    {BUTTON_GR, PADDLE4_FLAG, 8},
    {BUTTON_DPAD_DOWN, DPAD_DOWN, 7},
    {BUTTON_DPAD_UP, DPAD_UP, 7},
    {BUTTON_DPAD_LEFT, DPAD_LEFT, 7},
    {BUTTON_DPAD_RIGHT, DPAD_RIGHT, 7}
};

struct DigitalTriggers {
    unsigned char mask;
    int payloadByte;
};

struct DigitalTriggers dTriggers[] = {
    {BUTTON_ZL, 7},
    {BUTTON_ZR, 5}
};

// struct PaddleMapping {
//     unsigned char mask;
//     int payloadByte;
// };
//
// struct PaddleMapping paddles[] = {
//     {BUTTON_GL, 8},
//     {BUTTON_GR, 8}
// };

// struct DpadMapping {
//     unsigned char mask;
//     int payloadByte;
// };

// enum {DPAD_DOWN_INDEX = 0, DPAD_UP_INDEX, DPAD_LEFT_INDEX, DPAD_RIGHT_INDEX};

// struct DpadMapping dpad[] = {
//     {BUTTON_DPAD_DOWN, 7, 0},
//     {BUTTON_DPAD_UP, 7, 0},
//     {BUTTON_DPAD_LEFT, 7, 0},
//     {BUTTON_DPAD_RIGHT, 7, 0},
// };

struct AnalogueTriggers {
    int payloadByte;
    int code;
    unsigned char lastState;
};

enum {LEFT_TRIGGER = 0, RIGHT_TRIGGER};
struct AnalogueTriggers aTriggers [] = {
    {LEFT_ANALOGUE_BYTE, ABS_Z, 0},
    {RIGHT_ANALOGUE_BYTE, ABS_RZ, 0}
};

struct AnalogueStick {
    int payloadStart;
    int length;
    int code;
};
// enum {LEFT_STICK = 0, RIGHT_STICK};
struct AnalogueStick sticks [] = {
    {LEFT_STICK_BYTE, 3, LS},
    {RIGHT_STICK_BYTE, 3, RS}
};

struct Imu3Axis {
    int payloadByte;
    int length;
};
struct Imu3Axis accelState[] = {
    {ACCEL_X_BYTE, 2},
    {ACCEL_Y_BYTE, 2},
    {ACCEL_Z_BYTE, 2},
};
struct Imu3Axis gyroState[] = {
    {GYRO_X_BYTE, 2},
    {GYRO_Y_BYTE, 2},
    {GYRO_Z_BYTE, 2}
};

#define NUM_STICKS 2
#define NUM_TRIGGERS 2
#define NUM_PADDLES 2
#define NUM_ACCEL_AXES 3
#define NUM_GYRO_AXES 3

#define NUM_MAPPINGS (sizeof(buttons) / sizeof(buttons[0]))
#define NUM_DPAD 4

int emmitableButtons[] = {
    Y,
    B,
    A,
    X,
    LEFT_BUTTON,
    RIGHT_BUTTON,
    // BTN_TL2,
    // BTN_TR2,
    LEFT_STICK,
    RIGHT_STICK,
    START,
    BACK,
    // BTN_Z,
    HOME,
    TOUCHPAD_FLAG,
    MISC_FLAG,
    PADDLE1_FLAG,
    PADDLE2_FLAG,
    DPAD_DOWN,
    DPAD_UP,
    DPAD_LEFT,
    DPAD_RIGHT
};


Command commands [] = {
    {INITCMD_03, sizeof(INITCMD_03)},
    {UNKNOWNCMD_07, sizeof(UNKNOWNCMD_07)},
    {UNKNOWNCMD_16, sizeof(UNKNOWNCMD_16)},
    // {REQUEST_MAC_1501, sizeof(REQUEST_MAC_1501)},
    // {LTKREQUEST_1502, sizeof(LTKREQUEST_1502)},
    // {UNKNOWNCMD_1503, sizeof(UNKNOWNCMD_1503)},
    // {UNKNOWNCMD_09, sizeof(UNKNOWNCMD_09)},
    //{IMUCOMMAND_0C02, sizeof(IMUCOMMAND_0C02)},
    {OUTUNKNOWNCMD_1103, sizeof(OUTUNKNOWNCMD_1103)},
    {OUTUNKNOWNCMD_1101, sizeof(OUTUNKNOWNCMD_1101)},
    {UNKNOWNCMD_0A, sizeof(UNKNOWNCMD_0A)},
    //{IMUCOMMAND_0C04, sizeof(IMUCOMMAND_0C04)},
    // {ENABLE_HAPTICS_03, sizeof(ENABLE_HAPTICS_03)},
    {OUTUNKNOWNCMD_10, sizeof(OUTUNKNOWNCMD_10)},
    {OUTUNKNOWNCMD_01, sizeof(OUTUNKNOWNCMD_01)},
    {ENABLE_RUMBLE_01, sizeof(ENABLE_RUMBLE_01)},
    // {OUTUNKNOWNCMD_03, sizeof(OUTUNKNOWNCMD_03)},
    // {OUTUNKNOWNCMD_0A, sizeof(OUTUNKNOWNCMD_0A)},
    {SETINPUTREPORT05, sizeof(SETINPUTREPORT05)},
    {SET_PLAYER_LED_09, sizeof(SET_PLAYER_LED_09)},
    {SET_FEATURE_FLAGS, sizeof(SET_FEATURE_FLAGS)},
    {CHANGE_FEATURE_FLAGS, sizeof(CHANGE_FEATURE_FLAGS)},
    // {VIBRO, sizeof(VIBRO)}
};

#define NUM_COMMANDS (sizeof(commands) / sizeof(commands[0]))


uint16_t primary_cal[6];
uint16_t secondary_cal[6];
uint16_t trigger_cal[2];

int controllerType = -1;

int send_init_sequence(libusb_device_handle *devHandle) {
    unsigned char response [64];
    for (size_t i = 0; i < NUM_COMMANDS; i++) {
        Command cmd = commands[i];
        int res = libusb_bulk_transfer(devHandle, INPUT_ENDPOINT,(unsigned char *) cmd.data, cmd.length, NULL, 500);
        if (res != LIBUSB_SUCCESS) {
            printf("Libusb device transfer error %s\n", libusb_strerror(res)); 
            return res;
        }
        
        res = libusb_bulk_transfer(devHandle, OUTPUT_ENDPOINT, response, sizeof(response), NULL, 500);
        if (res < 0 && res != LIBUSB_ERROR_TIMEOUT) {
            printf("Libusb device ack receive error %s\n", libusb_strerror(res)); 
            return res;
        }
    }
    return 0;
}

void unpack_12bit_sequence(
    const uint8_t *in_bytes,
    size_t         byte_len,
    size_t         count,
    uint16_t      *out_vals
) {
    size_t   total_bits = count * 12;
    size_t   needed_bytes = (total_bits + 7) / 8;
    if (byte_len < needed_bytes) {
        fprintf(stderr, "Not enough input bytes: have %zu, need %zu\n",
                byte_len, needed_bytes);
        return;
    }

    for (size_t i = 0; i < count; i++) {
        size_t bit_pos   = i * 12;
        size_t byte_idx  = bit_pos / 8;
        size_t bit_offset= bit_pos % 8;

        // grab the next 3 bytes (we need up to 12 + 7 = 19 bits)
        uint32_t chunk = in_bytes[byte_idx]
                       | (uint32_t)in_bytes[byte_idx + 1] << 8
                       | (uint32_t)in_bytes[byte_idx + 2] << 16;

        // shift down to align the 12-bit word, then mask
        out_vals[i] = (chunk >> bit_offset) & 0x0FFF;
    }
}

int read_spi_memory(libusb_device_handle *devHandle, int address, unsigned char size, uint16_t *output_cal) {
    unsigned char read_command [] = {0x02, 0x91, 0x01, 0x04, 0x00, 0x08, 0x00, 0x00, size, 0x7E, 0x00, 0x00, address & 0xFF, (address >> 8) & 0xFF, (address >> 16) & 0xFF, (address >> 24) & 0xFF};
    int res = libusb_bulk_transfer(devHandle, INPUT_ENDPOINT, read_command, sizeof(read_command) / sizeof(unsigned char), NULL, 500);
    if (res != LIBUSB_SUCCESS) {
        printf("Libusb device transfer error %s\n", libusb_strerror(res));
        return res;
    }
    
    unsigned char data[512];
    int actual_length;

    res = libusb_bulk_transfer(devHandle, OUTPUT_ENDPOINT, data, sizeof(data), &actual_length, 500);
    if (res == 0 && actual_length > 0) {
        const uint8_t *payload   = data + 16;
        size_t         payload_len = actual_length - 16;
        if (address == 0x13140) {
            output_cal[0] = payload[0];
            output_cal[1] = payload[1];
        } else {
            if (payload_len >= 0x28 + 9) {
                const uint8_t *cal_bytes = payload + 0x28;
                unpack_12bit_sequence(cal_bytes, /*=*/ 9, /*=*/ 6, output_cal);
            } else {
                printf("wrong payload len. \n");
                return 100;
            }
        }
        
    } else {
        printf("Error in bulk receive: %s\n", libusb_strerror(res));
        return res;
    }
    
    return 0;
}


int init_usb_state(libusb_device *dev) { 
    libusb_device_handle *devHandle = NULL;

    int res = libusb_open(dev, &devHandle);
    if (res != 0) {
        printf("Libusb device open error %s\n", libusb_strerror(res));
        return res;
    }
    printf("Opened device handle\n");
    
    res = libusb_set_auto_detach_kernel_driver(devHandle, 1);
    if (res != LIBUSB_SUCCESS) {
        printf("Libusb auto detach error %s\n", libusb_strerror(res));
        return res; 
    }

    res = libusb_claim_interface(devHandle, USBINT_NUM);
    if (res != 0) {
        printf("Libusb device claim error %s\n", libusb_strerror(res));
        return res;
    }
    printf("Claimed device interface\n");

    res = send_init_sequence(devHandle);
    if (res != 0) {
        return res;
    }

    printf("Sent Init command sequence\n");

    // read primary stick calibration
    read_spi_memory(devHandle, 0x13080, 0x40, primary_cal);
    // read secondary stick calibration
    read_spi_memory(devHandle, 0x130C0, 0x40, secondary_cal);

    if (controllerType == SW2GCN_PID) {
        read_spi_memory(devHandle, 0x13140, 0x2, trigger_cal);
    }


    res = libusb_release_interface(devHandle, USBINT_NUM);
    if (res != 0) {
        printf("Libusb device release error %s\n", libusb_strerror(res));
        return res;
    }
    printf("Released device interface\n");

     
    libusb_close(devHandle);
    printf("Closed device handle\n");
    return 0;
}

bool is_switch2(struct libusb_device_descriptor *desc) {
    if (desc->idVendor != NINTENDO_VENID)
        return false;

    switch (desc->idProduct) {
        case SW2PRO_PID:
            printf("Found Nintendo Switch 2 Pro Controller\n");
            controllerType = SW2PRO_PID;
            return true;
        case SW2GCN_PID:
            printf("Found Nintendo Switch 2 NSO Gamecube Controller\n");
            controllerType = SW2GCN_PID;
            return true;
    }
    return false; 
}

// int emit_event(int fd, int type, int code, int value) {
//     struct input_event ev;
//     memset(&ev, 0, sizeof(ev));
//     gettimeofday(&ev.time, NULL);
//     ev.type = type;
//     ev.code = code;
//     ev.value = value;
//     return write(fd, &ev, sizeof(ev));
// }

// int emit_sync(int fd) {
//     return emit_event(fd, EV_SYN, SYN_REPORT, 0);
// }

void apply_stick_calibration(int16_t *xval, int16_t *yval, uint16_t *calvals) {
    int32_t x = *xval - calvals[0];
    if (x < 0) {
        x = (x * 32767) / calvals[4];
        if (x < -32768) {
            *xval = -32768;
        } else {
            *xval = x;
        }
    }
    else {
        x = (x * 32767) / calvals[2];
        if (x > 32767) {
            *xval = 32767;
        } else {
            *xval = x;
        }
    }

    int32_t y = *yval - calvals[1];
    if (y < 0){
        y = (y * 32767) / calvals[5];
        if (y < -32768) {
            *yval = -32768;
        } else {
            *yval = y;
        }
    }
    else {
        y = (y * 32767) / calvals[3];
        if (y > 32767) {
            *yval = 32767;
        } else {
            *yval = y;
        }
    }
}

void handle_error(const char *message, void *_data) {
    printf("From Inputtino Error Handler: %s\n", message);
}

int handle_controller_inputs() {
    int res = hid_init();
    if (res != 0) {
        wprintf(L"HID init error: %ls\n", hid_error(NULL));
        return 1;
    }
    printf("Init HID\n");

    hid_device* handle = hid_open(NINTENDO_VENID, controllerType, NULL);
    if (!handle) { 
        wprintf(L"HID init error: %ls\n", hid_error(NULL));
        return 1;
    }

    unsigned char data[64];


    InputtinoErrorHandler error_handler = {.eh = handle_error, .user_data = NULL};
    InputtinoDeviceDefinition def = {.name = "Switch 2 Procon Virtual Controller", .vendor_id = 0x054c, .product_id = 0x0df2, .version = 0x8111, "00:11:22:33:44:55", "00:11:22:33:44:55"};
    // vid 0x054c for Sony
    // pid 0x0ce6 for ds
    // pid 0x0df2 for dsedge
    InputtinoPS5Joypad *vdualsense = inputtino_joypad_ps5_create(&def, &error_handler);

    while(true){
        res = hid_read(handle, data, sizeof(data));

        if (res == -1) {
            wprintf(L"HID init error: %ls\n", hid_error(NULL));
            inputtino_joypad_ps5_destroy(vdualsense);
            return 1;
        }

        int buttons_pressed = 0x00000000;
        for (size_t i = 0; i < NUM_MAPPINGS; i++) {
            struct ButtonMapping mapping = buttons[i];
            int pressed = !!(data[mapping.payloadByte] & mapping.mask);
            if (pressed != 0) {
                buttons_pressed |= mapping.code;
            }
        }
        inputtino_joypad_ps5_set_pressed_buttons(vdualsense, buttons_pressed);

        short triggers[] = {0, 0};
        for (size_t i = 0; i < NUM_TRIGGERS; i++) {
            struct DigitalTriggers mapping = dTriggers[i];
            int pressed = !!(data[mapping.payloadByte] & mapping.mask);
            if (pressed != 0) {
                triggers[i] = 32767;
            } else {
                triggers[i] = 0;
            }
        }
        inputtino_joypad_ps5_set_triggers(vdualsense, triggers[0], triggers[1]);

        // for (size_t i = 0; i < NUM_PADDLES; i++) {
        //     struct PaddleMapping mapping = paddles[i];
        //     int pressed = !!(data[mapping.payloadByte] & mapping.mask);
        //     if (pressed != 0) {
        //         inputtino_joypad_ps5_place_finger(vdualsense, i, 480 + (i * 960), 540);
        //     } else {
        //         inputtino_joypad_ps5_release_finger(vdualsense, i);
        //     }
        // }

        for (size_t i = 0; i < NUM_STICKS; i++) {
            struct AnalogueStick map = sticks[i];
            uint8_t *stickData = data + map.payloadStart;
            // get 2 12 bit values out of 3 bytes
            uint16_t xval = stickData[0] | ((stickData[1] & 0x0F) << 8);
            uint16_t yval = (stickData[1] >> 4) | (stickData[2] << 4);
            
            
            int16_t xcal = xval;
            int16_t ycal = yval;
            
            // apply calibration
            if (i == 0) {
                apply_stick_calibration(&xcal, &ycal, primary_cal);
            } else { 
                apply_stick_calibration(&xcal, &ycal, secondary_cal);
            }

            //int32_t x_scaled = (int32_t)(xval - 2048) * 32767 / 2047;
            // int32_t x_scaled = xcal;
            // int32_t y_scaled = ycal;
            // y_scaled = -1 * y_scaled;
            inputtino_joypad_ps5_set_stick(vdualsense, map.code, xcal, ycal);
        }

        float imuAxes[] = {0, 0, 0};
        for (size_t i = 0; i < NUM_ACCEL_AXES; i++) {
            struct Imu3Axis map = accelState[i];
            uint8_t *imuData = data + map.payloadByte;
            int16_t val = imuData[0] | (imuData[1] << 8);

            // char axis;
            // if (i == 0) {axis = 'x';}
            // else if (i == 1) {axis = 'y';}
            // else {axis = 'z';}

            // Accel mode: +/- 8 g (i think)
            // float scaled = val / 4096.f;

            // printf("accel %c hex: 0x%hx\n", axis, val);
            // printf("accel %c raw: %hi\n", axis, val);
            // printf("accel %c scaled: %f\n", axis, scaled);

            // 980.6f gets values to be the same
            // float out = ((float)val / 980.6f) * 2;
            float out = ((float)val * 2) / 1024;
            imuAxes[i] = out;
            // if (i == 2) {imuAxes[i] = 8192 / 980.6f;}
        }
        inputtino_joypad_ps5_set_motion(vdualsense, ACCELERATION, imuAxes[0], imuAxes[2], -imuAxes[1]);

        // for (int i = 0; i < 3; i++) {imuAxes[i] = 0;}

        for (size_t i = 0; i < NUM_GYRO_AXES; i++) {
            struct Imu3Axis map = gyroState[i];
            uint8_t *imuData = data + map.payloadByte;
            int16_t val = imuData[0] | (imuData[1] << 8);

            // char axis;
            // if (i == 0) {axis = 'x';}
            // else if (i == 1) {axis = 'y';}
            // else {axis = 'z';}

            // Gyro mode: +/- 2000 deg/s (I'm fairly certain)
            // float scaled = val / 14.2842f;

            // printf("gyro %c raw: %i\n", axis, val);
            // printf("gyro %c scaled: %f\n", axis, scaled);

            float out = (float)val / 1024;
            imuAxes[i] = out;
        }
        inputtino_joypad_ps5_set_motion(vdualsense, GYROSCOPE, imuAxes[0], imuAxes[2], -imuAxes[1]);

        // For gamecube controller
        if (controllerType == SW2GCN_PID) {
            for (size_t i = 0; i < NUM_TRIGGERS; i++) {
                struct AnalogueTriggers map = aTriggers[i];
                unsigned char pressedAmount = data[map.payloadByte];
                if (pressedAmount != map.lastState) {
                    aTriggers[i].lastState = pressedAmount;
                    
                    printf("%d\n", trigger_cal[0]);
                    printf("%d\n", trigger_cal[1]);
                    printf("press %d\n", pressedAmount);

                    float scale = (float)(pressedAmount - trigger_cal[i]) / (255 - trigger_cal[i]);
                    scale = scale < 0 ? 0 : scale;
                    int32_t cal = (int32_t)(scale * 255);
                    
                    printf("cal %d\n", cal);
                    // Remap 36-190 to 0-255
                    //int clamped = pressedAmount;
                    //if (pressedAmount < TRIGGER_RANGE_MIN) clamped = TRIGGER_RANGE_MIN;
                    //if (pressedAmount > TRIGGER_RANGE_MAX) clamped = TRIGGER_RANGE_MAX;
                    //int mapped = (clamped - TRIGGER_RANGE_MIN) * 255 / (TRIGGER_RANGE_MAX - TRIGGER_RANGE_MIN);
                    // emit_event(fd, EV_ABS, map.code, cal);
                }
            }
        }
        // usleep(1 * 1000);
    }

    return 0;
}


int main() {
    libusb_init_context(NULL, NULL, 0);

    libusb_device **devs;
    ssize_t count = libusb_get_device_list(NULL, &devs);


    libusb_device *found = NULL;

    for (ssize_t i = 0; i < count; i++) {
        libusb_device *dev = devs[i];
        struct libusb_device_descriptor desc;

        libusb_get_device_descriptor(dev, &desc);

        if (is_switch2(&desc)){
            found = dev;
            break;
        }
    }

    if(found) {
        int res = init_usb_state(found);
        if (res != 0) {
            libusb_free_device_list(devs, 1);
            libusb_exit(NULL);
            return res;
        }
    }

    libusb_free_device_list(devs, 1);
    libusb_exit(NULL);

    if(controllerType != -1) {
        int res = handle_controller_inputs(); 
        if (res != 0) {
            return res;
        }
    } else {
        printf("No controller found\n");
    }
    return 0;
}

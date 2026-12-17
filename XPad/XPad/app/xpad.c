#include <fcntl.h>
#include <linux/uinput.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define BITS(n) unsigned long n[KEY_MAX / (8 * sizeof(long)) + 1] = {0}
static int has(const unsigned long *b, int i) {
    return (b[i / (8 * sizeof(long))] >> (i % (8 * sizeof(long)))) & 1;
}
static int out;
static void emit(int type, int code, int value) {
    struct input_event e = {0};
    e.type = type; e.code = code; e.value = value;
    write(out, &e, sizeof e);
}
static int fail(const char *msg) { puts(msg); fflush(stdout); return 1; }

static int find_pad(char *name, int len) {
    char path[32];
    for (int i = 0; i < 64; i++) {
        snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY);
        if (fd < 0) continue;
        BITS(keys); BITS(axes);
        struct input_id id = {0};
        ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
        ioctl(fd, EVIOCGBIT(EV_ABS, sizeof axes), axes);
        ioctl(fd, EVIOCGID, &id);
        if ((has(keys, BTN_SOUTH) || has(keys, BTN_TRIGGER)) && has(axes, ABS_X)
                && !(id.vendor == 0x045e && id.product == 0x028e)) {
            ioctl(fd, EVIOCGNAME(len), name);
            return fd;
        }
        close(fd);
    }
    return -1;
}

static int map_button(int c) {
    switch (c) {
    case BTN_A: case BTN_B: case BTN_X: case BTN_Y: case BTN_TL: case BTN_TR:
    case BTN_SELECT: case BTN_START: case BTN_MODE: case BTN_THUMBL: case BTN_THUMBR:
        return c;
    /* joysticks USB com botões numerados de 1 a 12 */
    case 0x120: return BTN_Y;      case 0x121: return BTN_B;
    case 0x122: return BTN_A;      case 0x123: return BTN_X;
    case 0x126: return BTN_TL;     case 0x127: return BTN_TR;
    case 0x128: return BTN_SELECT; case 0x129: return BTN_START;
    case 0x12a: return BTN_THUMBL; case 0x12b: return BTN_THUMBR;
    }
    return 0;
}

static void axis(int code, int min, int max) {
    struct uinput_abs_setup a = {.code = code, .absinfo = {.minimum = min, .maximum = max}};
    ioctl(out, UI_SET_ABSBIT, code);
    ioctl(out, UI_ABS_SETUP, &a);
}

int main(void) {
    char name[128] = "controle";
    int in = find_pad(name, sizeof name);
    if (in < 0) return fail("Nenhum controle encontrado. Conecte e tente de novo.");
    out = open("/dev/uinput", O_WRONLY);
    if (out < 0) return fail("Este aparelho bloqueia o acesso ao /dev/uinput.");

    ioctl(out, UI_SET_EVBIT, EV_KEY);
    ioctl(out, UI_SET_EVBIT, EV_ABS);
    int buttons[] = {BTN_A, BTN_B, BTN_X, BTN_Y, BTN_TL, BTN_TR, BTN_SELECT,
                     BTN_START, BTN_MODE, BTN_THUMBL, BTN_THUMBR};
    for (int i = 0; i < 11; i++) ioctl(out, UI_SET_KEYBIT, buttons[i]);
    int sticks[] = {ABS_X, ABS_Y, ABS_RX, ABS_RY};
    for (int i = 0; i < 4; i++) axis(sticks[i], -32768, 32767);
    axis(ABS_Z, 0, 255); axis(ABS_RZ, 0, 255);
    axis(ABS_HAT0X, -1, 1); axis(ABS_HAT0Y, -1, 1);

    struct uinput_setup s = {.id = {BUS_USB, 0x045e, 0x028e, 0x110}};
    strcpy(s.name, "Microsoft X-Box 360 pad");
    if (ioctl(out, UI_DEV_SETUP, &s) < 0 || ioctl(out, UI_DEV_CREATE) < 0)
        return fail("Falha ao criar o controle virtual.");
    if (ioctl(in, EVIOCGRAB, 1) < 0) return fail("O controle está em uso por outro app.");

    BITS(axes);
    ioctl(in, EVIOCGBIT(EV_ABS, sizeof axes), axes);
    struct input_absinfo info[ABS_CNT] = {0};
    int map[ABS_CNT];
    for (int i = 0; i < ABS_CNT; i++) {
        map[i] = -1;
        if (has(axes, i)) ioctl(in, EVIOCGABS(i), &info[i]);
    }
    map[ABS_X] = ABS_X; map[ABS_Y] = ABS_Y;
    map[ABS_HAT0X] = ABS_HAT0X; map[ABS_HAT0Y] = ABS_HAT0Y;
    int pedals = has(axes, ABS_GAS) || has(axes, ABS_BRAKE);
    int analog;
    if (!pedals && has(axes, ABS_RX) && has(axes, ABS_RY)) {   /* layout XInput */
        map[ABS_RX] = ABS_RX; map[ABS_RY] = ABS_RY;
        map[ABS_Z] = ABS_Z; map[ABS_RZ] = ABS_RZ;
        analog = has(axes, ABS_Z) && has(axes, ABS_RZ);
    } else {                                                   /* layout HID/Android */
        map[ABS_Z] = ABS_RX; map[ABS_RZ] = ABS_RY;
        map[ABS_BRAKE] = ABS_Z; map[ABS_GAS] = ABS_RZ;
        analog = pedals;
    }

    printf("Ativo: %s agora é um controle de Xbox 360.\n", name);
    fflush(stdout);

    struct input_event e;
    while (read(in, &e, sizeof e) == sizeof e) {
        if (e.type == EV_SYN && e.code == SYN_REPORT) emit(EV_SYN, SYN_REPORT, 0);
        else if (e.type == EV_KEY) {
            int lt = e.code == BTN_TL2 || e.code == 0x124;
            int rt = e.code == BTN_TR2 || e.code == 0x125;
            if (lt || rt) { if (!analog) emit(EV_ABS, lt ? ABS_Z : ABS_RZ, e.value ? 255 : 0); }
            else if (map_button(e.code)) emit(EV_KEY, map_button(e.code), e.value);
        } else if (e.type == EV_ABS && e.code < ABS_CNT && map[e.code] >= 0) {
            int d = map[e.code], v = e.value;
            struct input_absinfo *a = &info[e.code];
            if (d != ABS_HAT0X && d != ABS_HAT0Y && a->maximum > a->minimum) {
                int trig = d == ABS_Z || d == ABS_RZ;
                long long lo = trig ? 0 : -32768, hi = trig ? 255 : 32767;
                v = lo + (e.value - a->minimum) * (hi - lo) / (a->maximum - a->minimum);
            }
            emit(EV_ABS, d, v);
        }
    }
    return 0;
}

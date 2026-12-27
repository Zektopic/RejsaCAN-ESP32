// Tests of the parts of the examples that need no ESP32. Run with: sh host_tests/run.sh
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "auto_off.h"
#include "fake_car.h"
#include "obd2_rpm.h"
#include "print_directory.h"

static int s_failed;
static int s_checks;

#define CHECK(condition) do { \
        s_checks++; \
        if (!(condition)) { \
            s_failed++; \
            printf("FAILED line %d: %s\n", __LINE__, #condition); \
        } \
    } while (0)

static can_frame_t reply(uint32_t id, uint8_t mode, uint8_t pid, uint8_t a, uint8_t b)
{
    return (can_frame_t) {.id = id, .length = 8, .data = {4, mode, pid, a, b}};
}

static void test_request(void)
{
    can_frame_t frame;
    obd2_make_request(&frame, OBD2_PID_RPM, 0xAA);
    const uint8_t expected[8] = {0x02, 0x01, 0x0C, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA};
    CHECK(frame.id == 0x7DF && frame.length == 8 && !frame.extended && !frame.remote);
    CHECK(memcmp(frame.data, expected, 8) == 0);
}

static void test_rpm(void)
{
    // Every possible value, against the formula of the Arduino sketches
    bool same = true;
    for (int raw = 0; raw <= 0xFFFF; raw++) {
        const can_frame_t frame = reply(0x7E8, 0x41, 0x0C, raw >> 8, raw & 0xFF);
        uint16_t rpm = 0;
        const uint16_t sketch = (uint16_t)((256 * (raw >> 8)) + (raw & 0xFF)) / (float)4;
        same = same && obd2_read_rpm(&frame, &rpm) && rpm == sketch;
    }
    CHECK(same);

    // Frames that are not an answer about rpm leave the old value alone
    uint16_t rpm = 1234;
    can_frame_t frame = reply(0x123, 0x41, 0x0C, 0x1A, 0xF8);   // Some other frame in the car
    CHECK(!obd2_read_rpm(&frame, &rpm));
    frame = reply(0x7E8, 0x41, 0x0D, 0x1A, 0xF8);               // Speed
    CHECK(!obd2_read_rpm(&frame, &rpm));
    frame = reply(0x7E8, 0x7F, 0x0C, 0x1A, 0xF8);               // Refused
    CHECK(!obd2_read_rpm(&frame, &rpm));
    frame = reply(0x7E8, 0x41, 0x0C, 0x1A, 0xF8);
    frame.extended = true;
    CHECK(!obd2_read_rpm(&frame, &rpm));
    frame.extended = false;
    frame.remote = true;
    CHECK(!obd2_read_rpm(&frame, &rpm));
    frame.remote = false;
    frame.length = 4;
    CHECK(!obd2_read_rpm(&frame, &rpm));
    CHECK(rpm == 1234);
}

static void test_auto_off(uint32_t start)
{
    auto_off_t state = {.stay_on_ms = 5000};
    CHECK(auto_off_keep_on(&state, true, start));
    CHECK(!state.counting);
    CHECK(auto_off_keep_on(&state, false, start + 1000));   // Engine stops
    CHECK(state.counting);
    CHECK(auto_off_keep_on(&state, false, start + 5999));
    CHECK(auto_off_keep_on(&state, true, start + 6000));    // Starts again just in time
    CHECK(!state.counting);
    CHECK(auto_off_keep_on(&state, false, start + 7000));   // Stops again: five new seconds
    CHECK(auto_off_keep_on(&state, false, start + 11999));
    CHECK(!auto_off_keep_on(&state, false, start + 12000));
    CHECK(!auto_off_keep_on(&state, false, start + 60000));
    CHECK(auto_off_keep_on(&state, true, start + 61000));   // Still powered, and the engine starts
}

static void test_fake_car(void)
{
    fake_car_t car = {0};
    can_frame_t request;
    can_frame_t answer;

    obd2_make_request(&request, VEHICLE_SPEED, 0);
    fake_car_answer(&car, &request, &answer);
    const uint8_t speed[8] = {0x03, 0x41, 0x0D, 0x00};
    CHECK(answer.id == 0x7E8 && answer.length == 8 && !answer.extended && !answer.remote);
    CHECK(memcmp(answer.data, speed, 8) == 0);

    const uint8_t support_pids[] = {0x00, 0x20, 0x40};
    for (int i = 0; i < 3; i++) {
        obd2_make_request(&request, support_pids[i], 0);
        fake_car_answer(&car, &request, &answer);
        const uint8_t support[8] = {0x06, 0x41, support_pids[i], 0xFF, 0xFF, 0xFF, 0xFF, 0x00};
        CHECK(memcmp(answer.data, support, 8) == 0);
    }

    for (int i = 4; i < 300; i++) {
        fake_car_answer(&car, &request, &answer);
    }
    obd2_make_request(&request, ENGINE_RPM, 0);     // Answer number 300 = 0x12C
    fake_car_answer(&car, &request, &answer);
    const uint8_t rpm_answer[8] = {0x04, 0x41, 0x0C, 0x01, 0x2C, 0xFF, 0xFF, 0x00};
    CHECK(memcmp(answer.data, rpm_answer, 8) == 0);

    // The shift light understands what the emulated car says
    uint16_t rpm = 0;
    CHECK(obd2_read_rpm(&answer, &rpm) && rpm == 300 / 4);
}

static void write_file(const char *folder, const char *name, int size)
{
    char path[256];
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    FILE *file = fopen(path, "w");
    for (int i = 0; i < size; i++) {
        fputc('x', file);
    }
    fclose(file);
}

static void test_print_directory(void)
{
    char root[] = "/tmp/rejsacan_XXXXXX";
    CHECK(mkdtemp(root) != NULL);
    char folder[128];
    snprintf(folder, sizeof(folder), "%s/logs", root);
    mkdir(folder, 0700);
    write_file(folder, "drive with a long name.csv", 1234);

    char path[128];
    strcpy(path, root);
    char *text = NULL;
    size_t text_size = 0;
    FILE *out = open_memstream(&text, &text_size);
    print_directory(out, path, sizeof(path), 0);
    fclose(out);
    CHECK(strcmp(text, "logs/\n\tdrive with a long name.csv\t\t1234\n") == 0);
    CHECK(strcmp(path, root) == 0);
    free(text);

    // A path that does not fit in the buffer is reported, not written past the end
    char tight[sizeof(root) + 6];
    strcpy(tight, root);
    out = open_memstream(&text, &text_size);
    print_directory(out, tight, sizeof(tight), 0);
    fclose(out);
    CHECK(strcmp(text, "logs/\n\tdrive with a long name.csv\t\t(path too long)\n") == 0);
    free(text);

    char file[256];
    snprintf(file, sizeof(file), "%s/drive with a long name.csv", folder);
    remove(file);
    rmdir(folder);
    rmdir(root);
}

int main(void)
{
    test_request();
    test_rpm();
    test_auto_off(0);
    test_auto_off(0xFFFFF000);  // The millisecond counter wraps around during the test
    test_fake_car();
    test_print_directory();
    printf("%d checks, %d failed\n", s_checks, s_failed);
    return s_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

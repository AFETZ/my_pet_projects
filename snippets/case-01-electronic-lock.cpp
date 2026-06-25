#include "mbed.h"

DigitalIn button1(A4);
DigitalIn button2(A5);
DigitalIn button3(D2);
DigitalIn button4(D7);

DigitalOut relay(D4);
DigitalOut led(LED1);

const int PASSWORD[] = {1, 2, 3, 4};
int buffer[] = {0, 0, 0, 0};
int cursor = 0;

int read_key()
{
    if (button1 == 0) return 1;
    if (button2 == 0) return 2;
    if (button3 == 0) return 3;
    if (button4 == 0) return 4;
    return 0;
}

bool password_matches()
{
    for (int i = 0; i < 4; ++i) {
        if (buffer[i] != PASSWORD[i]) {
            return false;
        }
    }
    return true;
}

void reset_buffer()
{
    cursor = 0;
    for (int i = 0; i < 4; ++i) {
        buffer[i] = 0;
    }
}

void open_lock()
{
    relay = 1;
    for (int i = 0; i < 10; ++i) {
        thread_sleep_for(1000);
        led = !led;
    }
    relay = 0;
    led = 1;
}

int main()
{
    button1.mode(PullNone);
    button2.mode(PullNone);
    button3.mode(PullNone);
    button4.mode(PullNone);

    led = 1;
    relay = 0;

    while (true) {
        const int key = read_key();
        if (key == 0) {
            continue;
        }

        buffer[cursor++ % 4] = key;
        thread_sleep_for(400);

        if (password_matches()) {
            open_lock();
            reset_buffer();
        }
    }
}

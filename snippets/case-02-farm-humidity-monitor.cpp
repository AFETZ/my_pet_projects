#include "mbed.h"
#include "Sht31.h"

#define NORMAL_BLINK_RATE 600ms
#define ALERT_BLINK_RATE 100ms

Thread sensor_thread;
Thread led_thread;

DigitalOut led(LED1);
Sht31 sensor(I2C_SDA, I2C_SCL);

volatile int humidity = 0;

void read_humidity()
{
    while (true) {
        humidity = static_cast<int>(sensor.readHumidity());

        if (humidity > 50) {
            printf("Humidity is out of range: %d%%\n\r", humidity);
        } else {
            printf("Humidity: %d%%\n\r", humidity);
        }

        ThisThread::sleep_for(1000ms);
    }
}

void blink_status()
{
    while (true) {
        const auto rate = humidity <= 50 ? NORMAL_BLINK_RATE : ALERT_BLINK_RATE;

        led = true;
        ThisThread::sleep_for(rate);
        led = false;
        ThisThread::sleep_for(rate);
    }
}

int main()
{
    sensor_thread.start(read_humidity);
    led_thread.start(blink_status);

    while (true) {
        ThisThread::sleep_for(1000ms);
    }
}

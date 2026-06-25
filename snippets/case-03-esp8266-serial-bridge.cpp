#include "mbed.h"

#define ESP_TX D8
#define ESP_RX D2

RawSerial pc(USBTX, USBRX);
RawSerial esp(ESP_TX, ESP_RX);
DigitalOut led(LED1);

void esp_to_pc()
{
    led = !led;
    while (esp.readable()) {
        pc.putc(esp.getc());
    }
}

void pc_to_esp()
{
    while (pc.readable()) {
        esp.putc(pc.getc());
    }
}

int main()
{
    pc.baud(115200);
    esp.baud(115200);

    pc.attach(&pc_to_esp, Serial::RxIrq);
    esp.attach(&esp_to_pc, Serial::RxIrq);

    while (true) {
        sleep();
    }
}

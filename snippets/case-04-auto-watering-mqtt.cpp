#include "mbed.h"
#include "MQTTClientMbedOs.h"
#include "MQTTmbed.h"

#define CLIENT_NAME "SMART_SYSTEM"
#define BROKER_HOST "192.168.1.92"
#define BROKER_PORT 1883

#define HUMIDITY_TOPIC "/class/stand4/humidity"
#define PUMP_TOPIC "/class/stand4/pump"
#define COMMAND_DO "do"

AnalogIn soil_moisture_sensor(A0);
DigitalOut relay(D10);

Thread moisture_thread;
Thread mqtt_thread;
Mutex watering_mutex;

NetworkInterface *network;

struct TopicMessage {
    char topic[64];
    char payload[32];
    MQTT::QoS qos;
};

MemoryPool<TopicMessage, 16> message_pool;
Queue<TopicMessage, 16> message_queue;

TopicMessage *create_message(const char *payload, const char *topic, MQTT::QoS qos = MQTT::QOS0)
{
    TopicMessage *message = message_pool.alloc();
    if (message == nullptr) {
        return nullptr;
    }

    snprintf(message->topic, sizeof(message->topic), "%s", topic);
    snprintf(message->payload, sizeof(message->payload), "%s", payload);
    message->qos = qos;
    return message;
}

void queue_message(const char *payload, const char *topic)
{
    TopicMessage *message = create_message(payload, topic);
    if (message != nullptr) {
        message_queue.put(message);
    }
}

char *trim(char *value)
{
    while (*value == ' ' || *value == '\n' || *value == '\r') {
        value++;
    }

    if (*value == '\0') {
        return value;
    }

    char *end = value + strlen(value) - 1;
    while (end > value && (*end == ' ' || *end == '\n' || *end == '\r')) {
        end--;
    }

    *(end + 1) = '\0';
    return value;
}

void do_watering()
{
    watering_mutex.lock();
    printf("Watering started\n");
    relay = 1;
    thread_sleep_for(1000);
    relay = 0;
    printf("Watering finished\n");
    watering_mutex.unlock();
}

void on_pump_message(MQTT::MessageData &message_data)
{
    MQTT::Message &message = message_data.message;

    char payload[32];
    const size_t bytes_to_copy = message.payloadlen < sizeof(payload) - 1
        ? message.payloadlen
        : sizeof(payload) - 1;
    memcpy(payload, message.payload, bytes_to_copy);
    payload[bytes_to_copy] = '\0';

    char *command = trim(payload);
    printf("MQTT command received: %s\n", command);

    if (strcmp(command, COMMAND_DO) == 0) {
        do_watering();
    }
}

float read_humidity_percent()
{
    const float dry_value = 0.0075f;
    const float wet_value = 0.0000f;

    float raw_value = soil_moisture_sensor.read();
    float value = (raw_value - wet_value) / (dry_value - wet_value) * 100.0f;

    if (value < 0.0f) value = 0.0f;
    if (value > 100.0f) value = 100.0f;
    return value;
}

void monitor_moisture()
{
    while (true) {
        float humidity = read_humidity_percent();
        char value[16];
        snprintf(value, sizeof(value), "%.2f", humidity);

        printf("Soil humidity: %s%%\n", value);
        queue_message(value, HUMIDITY_TOPIC);

        if (humidity < 15.0f) {
            queue_message("watering", PUMP_TOPIC);
            do_watering();
        }

        thread_sleep_for(3000);
    }
}

void run_mqtt_client()
{
    TCPSocket socket;
    MQTTClient client(&socket);
    SocketAddress broker_address;

    network->gethostbyname(BROKER_HOST, &broker_address);
    broker_address.set_port(BROKER_PORT);

    socket.open(network);
    int rc = socket.connect(broker_address);
    if (rc != 0) {
        printf("Socket connection failed: %d\n", rc);
        return;
    }

    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
    data.MQTTVersion = 3;
    data.keepAliveInterval = 600;
    data.clientID.cstring = (char *)CLIENT_NAME;

    rc = client.connect(data);
    if (rc != 0) {
        printf("MQTT connection failed: %d\n", rc);
        return;
    }

    client.subscribe(PUMP_TOPIC, MQTT::QOS2, on_pump_message);

    while (true) {
        while (message_queue.count() != 0) {
            osEvent event = message_queue.get();
            if (event.status != osEventMessage) {
                continue;
            }

            TopicMessage *queued = static_cast<TopicMessage *>(event.value.p);

            MQTT::Message message;
            message.qos = queued->qos;
            message.retained = false;
            message.dup = false;
            message.payload = queued->payload;
            message.payloadlen = strlen(queued->payload);

            rc = client.publish(queued->topic, message);
            printf("Publish %s -> %s, rc=%d\n", queued->topic, queued->payload, rc);
            message_pool.free(queued);
        }

        client.yield();
        thread_sleep_for(300);
    }
}

int main()
{
    relay = 0;

    network = NetworkInterface::get_default_instance();
    if (network == nullptr) {
        printf("Network interface is not initialized\n");
        return -1;
    }

    nsapi_size_or_error_t result = network->connect();
    if (result != NSAPI_ERROR_OK) {
        printf("Network connection failed: %d\n", result);
        return -1;
    }

    mqtt_thread.start(run_mqtt_client);
    moisture_thread.start(monitor_moisture);

    while (true) {
        thread_sleep_for(1000);
    }
}

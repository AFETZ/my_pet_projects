# Rightech IoT Cloud workflow

This workflow summarizes case 05: monitoring and modeling a temperature-control process for a pharmaceutical warehouse through Rightech IoT Cloud and MQTT.

## Model

1. Create a Rightech account and project.
2. Create an MQTT model.
3. Create an object from the model.
4. Publish temperature values to the object state.
5. Add automation states:
   - `normal` for temperature below the threshold.
   - `high` for temperature above the threshold.
6. Attach actions to state transitions:
   - change object status;
   - send email notifications through SMTP settings.

## Test publish

```bash
mosquitto_pub \
  -d \
  -h dev.rightech.io \
  -i "<client-id>" \
  -t base/state/temperature \
  -m 36.6
```

## State logic

```mermaid
stateDiagram-v2
    [*] --> normal
    normal --> high: temperature > 30
    high --> normal: temperature <= 30
    normal: status = normal
    high: status = high
    high: send email notification
```

The full report is available in [`../reports/case-05-rightech-iot-cloud.pdf`](../reports/case-05-rightech-iot-cloud.pdf).

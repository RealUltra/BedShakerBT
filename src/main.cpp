#include <Arduino.h>
#include "AudioTools.h"
#include "BluetoothA2DPSink.h"
#include "pins_arduino.h"

void read_data_stream(const uint8_t *data, const uint32_t length);
void on_connection_changed(esp_a2d_connection_state_t state, void* obj);

const int MOSFET_PIN = LED_BUILTIN;

I2SStream i2s;
BluetoothA2DPSink a2dp_sink(i2s);
uint16_t rate = a2dp_sink.sample_rate();

const int16_t AMPLITUDE_THRESHOLD = 200;
bool printed_zero_amplitude = false;

uint32_t crossed_threshold_first_at = 0;
uint32_t crossed_threshold_at;

// How long there must be loud sound before the bed shaker is turned on.
// Loud Sound: Amplitude exceeds AMPLITUDE_THRESHOLD
const uint32_t SOUND_TRIGGER_DURATION_MS = 200;

// How long there must be silence before the bed shaker is turned off.
// Silence: Amplitude is less than AMPLITUDE_THRESHOLD
const uint32_t SILENCE_TIMEOUT_MS = 1000;

// -1 -> Disconnected; 0 -> Connecting or Disconnecting; 1 -> Connected
// Use for connection LED later.
int connection_status = -1;

void setup() {
    pinMode(MOSFET_PIN, OUTPUT);
    digitalWrite(MOSFET_PIN, LOW);

    a2dp_sink.set_stream_reader(read_data_stream);
    a2dp_sink.set_on_connection_state_changed(on_connection_changed);
    a2dp_sink.start("BedShakerBT");

    Serial.begin(115200);
}
 
void loop() {

}

void read_data_stream(const uint8_t* data, const uint32_t length) {
  int16_t *samples = (int16_t*) data;
  uint32_t sample_count = length / 2;

  int16_t amplitude = samples[0];

  for (int i = 0; i < sample_count; i++) {
    if (samples[i] > amplitude) {
        amplitude = samples[i];
    }
  }

  if (amplitude == 0) {
    if (!printed_zero_amplitude) {
        printed_zero_amplitude = true;
        Serial.println("----------");
    }
  } 
  
  else {
    Serial.printf("Amplitude: %d\n", amplitude);
    printed_zero_amplitude = false;
  }

  if (amplitude > AMPLITUDE_THRESHOLD) {
    if (crossed_threshold_first_at == 0) {
        crossed_threshold_first_at = millis();
        Serial.printf("ctfa was 0. now it is %d\n", crossed_threshold_first_at);
    }

    if ((millis() - crossed_threshold_first_at) > SOUND_TRIGGER_DURATION_MS) {
        digitalWrite(MOSFET_PIN, HIGH);
        crossed_threshold_at = millis();
    }
  }
  
  else { 
    if ((millis() - crossed_threshold_at) > SILENCE_TIMEOUT_MS) {
      digitalWrite(MOSFET_PIN, LOW);
      crossed_threshold_first_at = 0;
    }
  }
}

void on_connection_changed(esp_a2d_connection_state_t state, void* obj) {
    if (state == ESP_A2D_CONNECTION_STATE_DISCONNECTED) {
        connection_status = -1;
        digitalWrite(MOSFET_PIN, LOW);
    }

    else if (state == ESP_A2D_CONNECTION_STATE_CONNECTED) {
        connection_status = 1;
    }

    else {
        connection_status = 0;
    }
}
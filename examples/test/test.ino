#include "robust_frame.h"

namespace {
constexpr size_t kMaxPayloadSize = 20;
robust_frame::Parser g_parser(kMaxPayloadSize);
}  // namespace

void setup() {
  Serial.begin(115200);
  randomSeed(analogRead(0));
}

void loop() {
  static int s_count = 0;
  Serial.println(s_count++);

  const size_t data_length = random(1, kMaxPayloadSize);
  uint8_t data[data_length];
  for (size_t i = 0; i < data_length; ++i) {
    data[i] = random(0xFF);
  }

  uint8_t frame_buffer[robust_frame::MaxSerializedLength(sizeof(data))] = {0};
  size_t frame_length = 0;
  robust_frame::Serialize(data, data_length, frame_buffer, &frame_length);

  for (size_t i = 0; i < frame_length; i++) {
    g_parser.Process(frame_buffer[i]);

    if (g_parser.is_complete()) {
      if (g_parser.data_length() != data_length) {
        Serial.println("data length mismatch");
        while (true);
      }
      if (0 != memcmp(data, g_parser.data(), g_parser.data_length())) {
        Serial.println("data mismatch");
        while (true);
      }
    }
  }

  if (!g_parser.is_complete()) {
    Serial.println("parse incomplete");
    while (true);
  }
}
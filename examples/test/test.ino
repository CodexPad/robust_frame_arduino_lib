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
  static uint32_t s_count = 0;
  Serial.println(s_count++);

  const size_t data_length = random(1, kMaxPayloadSize);
  uint8_t data[data_length];
  for (size_t i = 0; i < data_length; ++i) {
    data[i] = random(0xFF);
  }

  auto buffer = robust_frame::Serialize(data, data_length);

  for (size_t i = 0; i < buffer.length(); i++) {
    g_parser.Process(buffer[i]);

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
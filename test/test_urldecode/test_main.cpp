#include <Arduino.h>
#include <SerialCommand.h>
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_decodes_space() {
  TEST_ASSERT_EQUAL_STRING("My Home #2",
                           SerialCommand::urlDecode("My%20Home%20#2").c_str());
}

void test_keeps_plain_and_plus() {
  TEST_ASSERT_EQUAL_STRING("a+b#c", SerialCommand::urlDecode("a+b#c").c_str());
}

void test_keeps_invalid_escapes() {
  TEST_ASSERT_EQUAL_STRING("100%", SerialCommand::urlDecode("100%").c_str());
  TEST_ASSERT_EQUAL_STRING("%2", SerialCommand::urlDecode("%2").c_str());
  TEST_ASSERT_EQUAL_STRING("%zz", SerialCommand::urlDecode("%zz").c_str());
}

void test_decodes_percent_itself() {
  TEST_ASSERT_EQUAL_STRING("50%", SerialCommand::urlDecode("50%25").c_str());
}

void test_encodes_space_and_percent() {
  TEST_ASSERT_EQUAL_STRING("My%20Home%20#2",
                           SerialCommand::urlEncode("My Home #2").c_str());
  TEST_ASSERT_EQUAL_STRING("50%25", SerialCommand::urlEncode("50%").c_str());
}

void test_encodes_control_chars() {  // a newline in an SSID would forge a reply line
  TEST_ASSERT_EQUAL_STRING("a%0Ab%0Dc", SerialCommand::urlEncode("a\nb\rc").c_str());
}

void test_encode_decode_roundtrip() {
  const char* raw = "a b%c\nd";
  TEST_ASSERT_EQUAL_STRING(raw,
                           SerialCommand::urlDecode(SerialCommand::urlEncode(raw)).c_str());
}

void setup() {
  delay(2000);  // wait for USB CDC
  UNITY_BEGIN();
  RUN_TEST(test_decodes_space);
  RUN_TEST(test_keeps_plain_and_plus);
  RUN_TEST(test_keeps_invalid_escapes);
  RUN_TEST(test_decodes_percent_itself);
  RUN_TEST(test_encodes_space_and_percent);
  RUN_TEST(test_encodes_control_chars);
  RUN_TEST(test_encode_decode_roundtrip);
  UNITY_END();
}

void loop() {}

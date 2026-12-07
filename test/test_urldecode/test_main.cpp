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

void setup() {
  delay(2000);  // wait for USB CDC
  UNITY_BEGIN();
  RUN_TEST(test_decodes_space);
  RUN_TEST(test_keeps_plain_and_plus);
  RUN_TEST(test_keeps_invalid_escapes);
  RUN_TEST(test_decodes_percent_itself);
  UNITY_END();
}

void loop() {}

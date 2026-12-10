#include <Arduino.h>
#include <BoardCommunication.h>
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_decodes_space() {
  TEST_ASSERT_EQUAL_STRING("My Home #2", BoardCommunication::urlDecode("My%20Home%20#2").c_str());
}

void test_keeps_plain_and_plus() {
  TEST_ASSERT_EQUAL_STRING("a+b#c", BoardCommunication::urlDecode("a+b#c").c_str());
}

void test_keeps_invalid_escapes() {
  TEST_ASSERT_EQUAL_STRING("100%", BoardCommunication::urlDecode("100%").c_str());
  TEST_ASSERT_EQUAL_STRING("%2", BoardCommunication::urlDecode("%2").c_str());
  TEST_ASSERT_EQUAL_STRING("%zz", BoardCommunication::urlDecode("%zz").c_str());
}

void test_decodes_percent_itself() {
  TEST_ASSERT_EQUAL_STRING("50%", BoardCommunication::urlDecode("50%25").c_str());
}

void test_encodes_space_and_percent() {
  TEST_ASSERT_EQUAL_STRING("My%20Home%20#2", BoardCommunication::urlEncode("My Home #2").c_str());
  TEST_ASSERT_EQUAL_STRING("50%25", BoardCommunication::urlEncode("50%").c_str());
}

void test_encodes_control_chars() {  // a newline in an SSID would forge a reply line
  TEST_ASSERT_EQUAL_STRING("a%0Ab%0Dc", BoardCommunication::urlEncode("a\nb\rc").c_str());
}

void test_encode_decode_roundtrip() {
  const char* raw = "a b%c\nd";
  TEST_ASSERT_EQUAL_STRING(
      raw, BoardCommunication::urlDecode(BoardCommunication::urlEncode(raw)).c_str());
}

class FakeUart : public Stream {
 public:
  String out;
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  size_t write(uint8_t c) override {
    out += (char)c;
    return 1;
  }
};

static int handled = 0;
static void count(const String&) { handled++; }

void test_uart_only_command_is_rejected_over_mqtt() {
  FakeUart uart;
  BoardCommunication board(uart);
  board.on("PUMP", count);
  board.on("WIFI_CONNECT", count, true);
  handled = 0;

  board.handleLine("PUMP ON", true);
  board.handleLine("WIFI_CONNECT a", false);
  TEST_ASSERT_EQUAL(2, handled);
  TEST_ASSERT_EQUAL_STRING("", uart.out.c_str());

  board.handleLine("WIFI_CONNECT a", true);
  TEST_ASSERT_EQUAL(2, handled);
  TEST_ASSERT_EQUAL_STRING("ACTION_ACK WIFI_CONNECT ERROR\n", uart.out.c_str());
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
  RUN_TEST(test_uart_only_command_is_rejected_over_mqtt);
  UNITY_END();
}

void loop() {}

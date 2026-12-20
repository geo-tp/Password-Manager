#pragma once
namespace m5 {
enum class board_t { board_M5Cardputer, board_M5CardputerADV };
struct I2C_Device {};
struct I2C_Class {};
inline I2C_Class In_I2C;
}
struct FakeM5 {
    m5::board_t getBoard() { return m5::board_t::board_M5Cardputer; }
};
inline FakeM5 M5;

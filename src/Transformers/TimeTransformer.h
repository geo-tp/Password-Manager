#ifndef TIME_TRANSFORMER_H
#define TIME_TRANSFORMER_H

#include <cstdint>
#include <string>
#include <vector>

class TimeTransformer {
public:
    TimeTransformer();

    std::string toLabel(std::uint32_t timeMs) const;
    std::uint32_t toMilliseconds(const std::string& label) const;
    const std::vector<std::string>& getAllTimeLabels() const;
    const std::vector<std::uint32_t>& getAllTimeValues() const;

private:
    std::vector<std::string> timeLabels;
    std::vector<std::uint32_t> timeValues;
};

#endif // TIME_TRANSFORMER_H

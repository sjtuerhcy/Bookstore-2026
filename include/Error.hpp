#pragma once

#include<stdexcept>

class Error : public std::runtime_error{
public:
    Error() : std::runtime_error("Invalid") {};
};
#pragma once

#include <string>
#include <unordered_map>

class INIParser
{
  public:
    using Section = std::unordered_map<std::string, std::string>;

  private:
    std::unordered_map<std::string, Section> data;
};

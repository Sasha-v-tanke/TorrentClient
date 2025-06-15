#pragma once

#include <string>
#include <openssl/sha.h>
#include <cassert>

int BytesToInt(std::string_view bytes);

std::string CalculateSHA1(const std::string &msg);

std::string HexEncode(const std::string &input);
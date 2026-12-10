#pragma once
#include <winsock2.h>
#include <string>

bool startWinsock();
void stopWinsock();
std::string socketError(const std::string& action);
#pragma once
#include <string>
namespace LocalHost
{
bool Open();
void Send(const std::string &text);
bool Poll(std::string &data);
void Close();
std::string Speech();
bool BeginSpeech();
std::string Clipboard();
void PauseGame(bool pause);
} // namespace LocalHost

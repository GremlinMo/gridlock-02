// Prints the lines of gridlock_lines.hpp and the small talk, one a line: who <tab> text. who: you = the player, street = anybody.
//   g++ -std=c++17 -static tools/list_lines.cpp -o list_lines.exe -lole32 -loleaut32
#include <windows.h>
#include <cstdio>
#include "../gridlock_speech.hpp"
#include "../gridlock_lines.hpp"
int main() {
  auto out = [](const char *who, const char *s) {
    if (s) printf("%s\t%s\n", who, s);
  };
  for (auto &c : CHATS) {
    for (auto *q : {c.nice, c.rude, c.nice2, c.rude2}) out("you", q);
    for (auto *q : {c.open, c.niceA, c.rudeA, c.nice2A, c.rude2A}) out("street", q);
  }
  for (auto &c : SORRY) out("you", c.you), out("street", c.them);
  for (auto &c : PUSH) out("you", c.you), out("street", c.them);
  for (auto *q : FIGHTING) out("street", q);
  for (auto *q : WAITED) out("street", q);
  for (auto &g : GOSSIP)
    for (auto *q : g) {
      if (!q) break;
      out("street", q);
    }
  for (auto *q : gridvoice::SMALLTALK) out("street", q);
}

#include "gridlock_radio.hpp"
#include <cassert>
int main(){assert(gridradio::currentStation()==0);gridradio::setVolume(.25f);gridradio::setStation(1);std::this_thread::sleep_for(std::chrono::milliseconds(100));gridradio::setStation(0);assert(gridradio::currentStation()==0);gridradio::shutdown();return 0;}

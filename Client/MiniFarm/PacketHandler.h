#pragma once

// 헤더를 포함한 완성된 패킷 하나를 처리한다. 알 수 없는 타입이거나 잘못된 패킷이면 false
bool HandlePacket(const char* packet);
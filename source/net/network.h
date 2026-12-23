#pragma once

namespace network {

void initialize();
void shutdown();

// Both are blocking: call them only from a worker thread, never from the main loop.
bool connect();

// Waits for the attempt in progress, if there is one, and for the system to connect again after the
// connection was lost.
bool waitForConnection();

bool isConnected();

// Call it once per frame. Returns true when the connection comes back.
bool update();

// How many times the connection was lost, also because the console was asleep. What was open before
// the last time does not work anymore.
int lossCount();

} // namespace network

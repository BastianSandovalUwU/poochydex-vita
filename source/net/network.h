#pragma once

namespace network {

void initialize();
void shutdown();

// Both are blocking: call them only from a worker thread, never from the main loop.
bool connect();

// Only waits for the attempt in progress, if there is one, and returns its result.
bool waitForConnection();

bool isConnected();

} // namespace network

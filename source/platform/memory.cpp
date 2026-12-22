// VitaSDK reads these variables when the app starts.
extern "C" {

extern const unsigned int _newlib_heap_size_user;
extern const unsigned int _pthread_stack_default_user;

const unsigned int _newlib_heap_size_user = 128 * 1024 * 1024;

// std::thread cannot choose its stack, and the default one is too small for TLS and for the image
// decoders.
const unsigned int _pthread_stack_default_user = 256 * 1024;

}

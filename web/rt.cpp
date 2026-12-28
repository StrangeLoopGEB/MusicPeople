// What the C++ library wants for exceptions, which this build doesn't use.
#include <cstdlib>
extern "C" { void* __cxa_allocate_exception (size_t) { std::abort(); } void __cxa_throw (void*, void*, void*) { std::abort(); } }

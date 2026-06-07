#pragma once

/**
 * @file thread_safety.h
 * @brief Thread safety annotations for compile-time checking
 * 
 * This header provides thread safety annotations for compile-time checking with Clang's
 * -Wthread-safety flag. On other compilers, these annotations expand to nothing.
 * 
 * Usage example:
 * @code
 *   Mutex m_mu;
 *   int foo TS_GUARDED_BY(m_mu);
 *   void bar() TS_REQUIRES(m_mu);
 * @endcode
 */

#if defined(__clang__)
    #if __has_attribute(guarded_by)
        /** @brief Variable is guarded by the specified mutex */
        #define TS_GUARDED_BY(x)        __attribute__((guarded_by(x)))
        /** @brief Function requires the specified capability (mutex) */
        #define TS_REQUIRES(x)          __attribute__((requires_capability(x)))
        /** @brief Function acquires the specified capability */
        #define TS_ACQUIRE(...)         __attribute__((acquire_capability(__VA_ARGS__)))
        /** @brief Function releases the specified capability */
        #define TS_RELEASE(...)         __attribute__((release_capability(__VA_ARGS__)))
        /** @brief Disable thread safety analysis for this function */
        #define TS_NO_THREAD_SAFETY     __attribute__((no_thread_safety_analysis))
    #endif
#endif

#ifndef TS_GUARDED_BY
    /** @brief Variable is guarded by the specified mutex (no-op on non-Clang) */
    #define TS_GUARDED_BY(x)
    /** @brief Function requires the specified capability (no-op on non-Clang) */
    #define TS_REQUIRES(x)
    /** @brief Function acquires the specified capability (no-op on non-Clang) */
    #define TS_ACQUIRE(...)
    /** @brief Function releases the specified capability (no-op on non-Clang) */
    #define TS_RELEASE(...)
    /** @brief Disable thread safety analysis (no-op on non-Clang) */
    #define TS_NO_THREAD_SAFETY
#endif

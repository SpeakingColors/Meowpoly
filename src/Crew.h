// Helpers for big sounds: a few threads that share the voices and layers of one audio block.
// The audio thread works along and never waits for a thread that has not started a piece. No locks, no allocations.
#pragma once
#include <atomic>
#include <cstdint>
#if defined (_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #undef near
 #undef far
 #undef small
#elif defined (__APPLE__)
 #include <dispatch/dispatch.h>
#else
 #include <semaphore.h>
 #include <cerrno>
#endif
#include "../core/engine.h"
namespace purr
{
struct Sema
{
   #if defined (_WIN32)
    HANDLE h; Sema() : h (CreateSemaphoreW (nullptr, 0, 0x7fffffff, nullptr)) {} ~Sema() { CloseHandle (h); } void post() { ReleaseSemaphore (h, 1, nullptr); } void wait() { WaitForSingleObject (h, INFINITE); }
   #elif defined (__APPLE__)
    dispatch_semaphore_t h; Sema() : h (dispatch_semaphore_create (0)) {} ~Sema() { dispatch_release (h); } void post() { dispatch_semaphore_signal (h); } void wait() { dispatch_semaphore_wait (h, DISPATCH_TIME_FOREVER); }
   #else
    sem_t h; Sema() { sem_init (&h, 0, 0); } ~Sema() { sem_destroy (&h); } void post() { sem_post (&h); } void wait() { while (sem_wait (&h) != 0 && errno == EINTR) {} }
   #endif
    Sema (const Sema&) = delete; Sema& operator= (const Sema&) = delete;
};
inline void breathe()
{
   #if defined (__x86_64__) || defined (_M_X64) || defined (__i386__)
    __builtin_ia32_pause();
   #elif defined (__aarch64__) || defined (_M_ARM64)
    __asm__ __volatile__ ("yield");
   #endif
}
struct CrewPool : Crew
{
    enum { MAX = 7 };
    using Fn = void (*) (void*, int);
    // ticket: which round (32 bits), how many pieces (16), next piece (16). One value, so a late helper can never take a piece of a newer round by mistake
    std::atomic<uint64_t> ticket { 0 }; std::atomic<Fn> fn { nullptr }; std::atomic<void*> ctx { nullptr }; std::atomic<int> done { 0 }; std::atomic<bool> stop { false }; std::atomic<int> size { 0 };
    struct Seat { Sema bell; std::atomic<bool> asleep { false }; } seat[MAX];
    bool piece()
    {
        uint64_t t = ticket.load (std::memory_order_acquire);
        for (;;)
        {
            const uint32_t n = (uint32_t) (t >> 16) & 0xffffu, i = (uint32_t) t & 0xffffu; if (i >= n) return false;
            const Fn f = fn.load (std::memory_order_relaxed); void* const c = ctx.load (std::memory_order_relaxed);
            if (ticket.compare_exchange_weak (t, t + 1, std::memory_order_acq_rel, std::memory_order_acquire)) { f (c, (int) i); done.fetch_add (1, std::memory_order_acq_rel); return true; }
        }
    }
    void run (Fn f, void* c, int n) override
    {
        if (n <= 0) return; const int k = size.load (std::memory_order_acquire); if (n == 1 || k == 0) { for (int i = 0; i < n; ++i) f (c, i); return; }
        fn.store (f, std::memory_order_relaxed); ctx.store (c, std::memory_order_relaxed); done.store (0, std::memory_order_relaxed);
        const uint64_t round = ((ticket.load (std::memory_order_relaxed) >> 32) + 1) << 32; ticket.store (round | (uint64_t) n << 16, std::memory_order_seq_cst);
        for (int i = 0, w = n - 1; i < k && w > 0; ++i, --w) if (seat[i].asleep.exchange (false, std::memory_order_seq_cst)) seat[i].bell.post();
        while (piece()) {} while (done.load (std::memory_order_acquire) < n) breathe();
    }
    // a helper lives in here until quit()
    std::atomic<int> epoch { 0 };   // goes up when helpers have to look at their surroundings again (the audio workgroup of a Mac)
    template <class F> void work (int i, F&& look)
    {
        auto& s = seat[i]; int seen = -1;
        while (! stop.load (std::memory_order_acquire))
        {
            if (const int e = epoch.load (std::memory_order_acquire); e != seen) { seen = e; look(); }
            bool any = false; while (piece()) any = true;
            if (any) for (int q = 0; q < 200; ++q) { breathe(); const uint64_t t = ticket.load (std::memory_order_acquire); if (((t >> 16) & 0xffffu) > (t & 0xffffu)) break; }   // the next round often follows at once
            s.asleep.store (true, std::memory_order_seq_cst); const uint64_t t = ticket.load (std::memory_order_seq_cst);
            if ((((t >> 16) & 0xffffu) > (t & 0xffffu) || stop.load (std::memory_order_seq_cst)) && s.asleep.exchange (false, std::memory_order_seq_cst)) continue;
            s.bell.wait();
        }
    }
    void work (int i) { work (i, [] {}); }
    void quit() { stop.store (true, std::memory_order_seq_cst); for (auto& s : seat) if (s.asleep.exchange (false, std::memory_order_seq_cst)) s.bell.post(); }
    void open (int n) { stop.store (false, std::memory_order_release); size.store (n, std::memory_order_release); }
};
}

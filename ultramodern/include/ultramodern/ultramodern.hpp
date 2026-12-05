#ifndef __ultramodern_HPP__
#define __ultramodern_HPP__

#include <thread>
#include <cassert>
#include <stdexcept>
#include <span>
#include <chrono>
#include <filesystem>

#undef MOODYCAMEL_DELETE_FUNCTION
#define MOODYCAMEL_DELETE_FUNCTION = delete
#include "lightweightsemaphore.h"

#include "ultra64.h"

#include "ultramodern/error_handling.hpp"
#include "ultramodern/events.hpp"
#include "ultramodern/input.hpp"
#include "ultramodern/renderer_context.hpp"
#include "ultramodern/rsp.hpp"
#include "ultramodern/threads.hpp"

struct UltraThreadContext {
    std::thread host_thread;
    moodycamel::LightweightSemaphore running;
    moodycamel::LightweightSemaphore initialized;
};

#ifdef N64_COSIM
struct ultramodern_cosim_quiescence_state {
    uint32_t vi_queue;
    uint32_t running_head;
    uint32_t known_threads;
    uint32_t blocked_on_vi;
    uint32_t blocked_on_other;
    uint32_t idle_running;
    uint32_t runnable_or_unknown;
    uint32_t external_pending;
    uint32_t scheduler_active;
    uint32_t quiescent;
};

struct ultramodern_cosim_rcp_event_stats {
    uint64_t now_cycle;
    uint64_t next_due_cycle;
    uint64_t next_seq;
    uint64_t pending_total;
    uint64_t pending_sp;
    uint64_t pending_dp;
    uint64_t pending_vi;
    uint64_t pending_ai;
    uint64_t pending_sp_gfx;
    uint64_t pending_sp_audio;
    uint64_t pending_sp_other;
    uint64_t scheduled_sp;
    uint64_t scheduled_dp;
    uint64_t scheduled_vi;
    uint64_t scheduled_ai;
    uint64_t scheduled_sp_gfx;
    uint64_t scheduled_sp_audio;
    uint64_t scheduled_sp_other;
    uint64_t delivered_sp;
    uint64_t delivered_dp;
    uint64_t delivered_vi;
    uint64_t delivered_ai;
    uint64_t delivered_sp_gfx;
    uint64_t delivered_sp_audio;
    uint64_t delivered_sp_other;
    uint32_t has_next_due;
    uint32_t vi_advancing;
};

extern "C" void ultramodern_cosim_get_quiescence(ultramodern_cosim_quiescence_state* out);
extern "C" void ultramodern_cosim_thread_quiescence(uint8_t* rdram, uint32_t vi_queue, ultramodern_cosim_quiescence_state* out);
extern "C" uint32_t ultramodern_cosim_request_vi(uint32_t count);
extern "C" void ultramodern_cosim_reset_vi_counter(void);
extern "C" uint32_t ultramodern_cosim_advance_due_vi(uint8_t* rdram, uint32_t allow_time_advance);
extern "C" void ultramodern_cosim_reset_time(void);
extern "C" uint64_t ultramodern_cosim_get_time_ticks(void);
extern "C" void ultramodern_cosim_advance_time_ticks(uint64_t ticks);
extern "C" void ultramodern_cosim_advance_cpu_cycles(uint64_t retired, uint64_t cycles);
extern "C" uint64_t ultramodern_cosim_get_cpu_retired(void);
extern "C" uint64_t ultramodern_cosim_get_cpu_model_events(void);
extern "C" void ultramodern_cosim_reset_rcp_events(void);
extern "C" uint32_t ultramodern_cosim_rcp_event_pending(void);
extern "C" uint32_t ultramodern_cosim_rcp_event_due(void);
extern "C" uint32_t ultramodern_cosim_checkpoint_external_pending(void);
extern "C" uint32_t ultramodern_cosim_deliver_due_rcp_events(uint8_t* rdram);
extern "C" uint32_t ultramodern_cosim_advance_to_next_rcp_event(uint8_t* rdram);
extern "C" void ultramodern_cosim_get_rcp_event_stats(ultramodern_cosim_rcp_event_stats* out);
extern "C" void ultramodern_cosim_trace_entry(void);
extern "C" void ultramodern_cosim_trace_return(void);
extern "C" void ultramodern_cosim_trace_loop(void);
extern "C" void ultramodern_cosim_scheduler_mutation_begin(void);
extern "C" void ultramodern_cosim_scheduler_mutation_end(void);
extern "C" void ultramodern_cosim_scheduler_handoff_begin(void);
extern "C" void ultramodern_cosim_scheduler_handoff_end(void);
extern "C" uint64_t ultramodern_cosim_scheduler_epoch(void);
#endif

namespace ultramodern {

#ifdef N64_COSIM
struct CosimSchedulerMutation {
    CosimSchedulerMutation() { ultramodern_cosim_scheduler_mutation_begin(); }
    ~CosimSchedulerMutation() { ultramodern_cosim_scheduler_mutation_end(); }

    CosimSchedulerMutation(const CosimSchedulerMutation&) = delete;
    CosimSchedulerMutation& operator=(const CosimSchedulerMutation&) = delete;
};
#endif

constexpr uint32_t save_size = 1024 * 1024 / 8; // Maximum save size, 1Mbit for flash

// Initialization.
void preinit(RDRAM_ARG renderer::WindowHandle window_handle);
void init_saving(RDRAM_ARG1);
void init_events(RDRAM_ARG renderer::WindowHandle window_handle);
void init_timers(RDRAM_ARG1);
void init_thread_cleanup();

// Saving
void change_save_file(const std::u8string& subfolder, const std::u8string& name);
std::filesystem::path get_save_file_path();
// Uses exactly this file instead of one in the config path. No backup is left next to it. Call before start_game.
void set_external_save_file(const std::filesystem::path& path);
// Writes what the game saved so far, if it isn't on disk yet. Returns false if that failed.
// With final_flush nothing is written after this call, so the file can't change any more.
bool flush_save_file(bool final_flush = false);
// When the game last changed its save, and how often it did so far.
int64_t ms_since_save_change();
uint64_t save_changes();

// Thread queues.
constexpr PTR(PTR(OSThread)) running_queue = (PTR(PTR(OSThread)))-1;

void thread_queue_insert(RDRAM_ARG PTR(PTR(OSThread)) queue, PTR(OSThread) toadd);
PTR(OSThread) thread_queue_pop(RDRAM_ARG PTR(PTR(OSThread)) queue);
bool thread_queue_remove(RDRAM_ARG PTR(PTR(OSThread)) queue_, PTR(OSThread) t_);
bool thread_queue_empty(RDRAM_ARG PTR(PTR(OSThread)) queue);
PTR(OSThread) thread_queue_peek(RDRAM_ARG PTR(PTR(OSThread)) queue);

// Message queues.
void wait_for_external_message(RDRAM_ARG1);
void wait_for_external_message_timed(RDRAM_ARG1, u32 millis);
bool external_message_pending();
void send_external_message_after(RDRAM_ARG PTR(OSMesgQueue) mq, OSMesg msg, u32 delay_us);

// RCP hardware-event delivery (host -> guest), with a reliability class.
// Runtime threads (RSP/RDP/VI/SI/AI emulation) post RCP events here instead of
// calling osSendMesg directly, so the runtime can guarantee the right delivery
// semantics per event kind:
//   - RELIABLE   (coalescible == false): SP/DP/SI/AI/PI completion edges. These
//     release blocked tasks/threads; losing one lost-wakeups the guest. They are
//     NEVER dropped — if the guest queue is full they are re-queued until they
//     land (delivered late is fine; lost is not).
//   - COALESCIBLE (coalescible == true): VI retrace, PRENMI. Periodic/level-ish
//     notifications; a missed one is just a missed frame tick. These MAY be
//     dropped on a full queue, exactly like real hardware.
// This is the general fix for the lost-wakeup where a 60Hz VI retrace flood on a
// queue shared with SP/DP (the osScheduler interruptQ, when a game points
// OS_EVENT_SP/DP/VI at the same OSMesgQueue) starves the gfx task-completion
// events and parks the boot pipeline. Guest osSendMesg semantics are unchanged
// (a guest cap-1 latch queue that ignores failed NOBLOCK sends still coalesces).
s32 post_rcp_event(RDRAM_ARG PTR(OSMesgQueue) mq, OSMesg msg, bool coalescible);

// Thread scheduling.
void check_running_queue(RDRAM_ARG1);
void run_next_thread_and_wait(RDRAM_ARG1);
void resume_thread_and_wait(RDRAM_ARG OSThread* t);
void schedule_running_thread(RDRAM_ARG PTR(OSThread) t);
void scheduler_trace_mark(RDRAM_ARG uint32_t op, PTR(PTR(OSThread)) queue, PTR(OSThread) t);
void cleanup_thread(UltraThreadContext* thread_context);
struct thread_terminated : std::exception {};

enum class ThreadPriority {
    Low,
    Normal,
    High,
    VeryHigh,
    Critical
};

void set_native_thread_name(const std::string& name);
void set_native_thread_priority(ThreadPriority pri);
PTR(OSThread) this_thread();
void set_main_thread();
bool is_game_thread();
void submit_rsp_task(RDRAM_ARG PTR(OSTask) task);
void send_si_message(RDRAM_ARG1);
uint32_t get_speed_multiplier();

// Time
std::chrono::high_resolution_clock::time_point get_start();
std::chrono::high_resolution_clock::duration time_since_start();
void measure_input_latency();
void sleep_milliseconds(uint32_t millis);
void sleep_until(const std::chrono::high_resolution_clock::time_point& time_point);

// Graphics
uint32_t get_target_framerate(uint32_t original);
uint32_t get_display_refresh_rate();
float get_resolution_scale();
void trigger_config_action();

// Audio
void init_audio();
void set_audio_frequency(uint32_t freq);
void queue_audio_buffer(RDRAM_ARG PTR(s16) audio_data, uint32_t byte_count);
uint32_t get_remaining_audio_bytes();

struct audio_callbacks_t {
    using queue_samples_t = void(int16_t*, size_t);
    using get_samples_remaining_t = size_t();
    using set_frequency_t = void(uint32_t);
    queue_samples_t* queue_samples;
    get_samples_remaining_t* get_frames_remaining;
    set_frequency_t* set_frequency;
};

// TODO: Most of the members of this struct are not used by ultramodern. Should we move them to librecomp instead?
struct gfx_callbacks_t {
    using gfx_data_t = void*;
    using create_gfx_t = gfx_data_t();
    using create_window_t = renderer::WindowHandle(gfx_data_t);
    using update_gfx_t = void(gfx_data_t);

    create_gfx_t* create_gfx;
    create_window_t* create_window;
    update_gfx_t* update_gfx;
};

bool is_game_started();
void quit();
void join_event_threads();
void join_thread_cleaner_thread();
void join_saving_thread();

void set_audio_callbacks(const audio_callbacks_t& callbacks);

/**
 * Register all the callbacks used by `ultramodern`, most of them being optional.
 *
 * The following arguments contain mandatory callbacks that need to be registered (i.e., can't be `nullptr`):
 * - `rsp_callbacks`
 * - `renderer_callbacks`
 *
 * It must be called only once and it must be called before `ultramodern::preinit`.
 */
void set_callbacks(
    const rsp::callbacks_t& rsp_callbacks,
    const renderer::callbacks_t& renderer_callbacks,
    const audio_callbacks_t& audio_callbacks,
    const input::callbacks_t& input_callbacks,
    const gfx_callbacks_t& gfx_callbacks,
    const events::callbacks_t& events_callbacks,
    const error_handling::callbacks_t& error_handling_callbacks,
    const threads::callbacks_t& threads_callbacks
);
} // namespace ultramodern

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define debug_printf(...)
//#define debug_printf(...) printf(__VA_ARGS__);

#endif

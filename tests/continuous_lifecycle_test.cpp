#include "runtime_lifecycle.hpp"
#include "librecomp/game.hpp"
#include "librecomp/overlays.hpp"
#include "ultramodern/ultramodern.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
extern std::atomic_bool exited;
extern "C" void osYieldThread_recomp(uint8_t*, recomp_context*);

namespace {
constexpr int workers=40;
constexpr uint32_t object_base=0x80001000,entry=0x80400000;
std::atomic_int entries{0};
bool inject_failure=false;
bool external_wait=false;
std::atomic_bool entering_external_wait{false},external_wait_returned{false};
bool real_yield = false;
bool restart_waiters = false;
std::atomic_bool restart_done{false}, restart_terminal_wait{false};
std::atomic_int restart_receives{0}, restart_sends{0};
constexpr int32_t restart_queue = int32_t(0x80005000u);
constexpr int32_t restart_storage = int32_t(0x80005100u);
constexpr int32_t restart_output = int32_t(0x80005200u);
constexpr int32_t yield_queue = int32_t(0x80004000u);
constexpr int32_t yield_storage = int32_t(0x80004100u);
constexpr int32_t yield_message = int32_t(0x80004200u);
std::atomic_int received_token{0}, fifo_count{0};
std::atomic_bool higher_ran{false}, lower_ran{false}, terminal_peer_running{false};

int32_t thread_addr(int index) {
    return int32_t(object_base + index * 0x80);
}

void require(bool, const char*);

void yield_case(uint8_t* rdram, recomp_context* ctx) {
    const auto self = ultramodern::this_thread();
    const OSId id = osGetThreadId(rdram, self);
    require(self == thread_addr(id), "yield fixture thread identity mismatch");
    switch (id) {
    case 1:
    case 5: {
        const int expected = id == 1 ? 73 : 91;
        require(osRecvMesg(rdram, yield_queue, yield_message, OS_MESG_BLOCK) == 0 &&
                *TO_PTR(OSMesg, yield_message) == expected, "yield receiver lost its token");
        received_token.store(expected);
        return;
    }
    case 2:
    case 3:
        require(fifo_count.fetch_add(1) == id - 2, "equal peers ran out of FIFO order");
        return;
    case 4:
        higher_ran.store(true);
        return;
    case 6:
        lower_ran.store(true);
        return;
    case 7:
        terminal_peer_running.store(true);
        ultramodern::wait_for_external_message(rdram);
        throw std::runtime_error("terminal peer returned through an empty external wait");
    case 0:
        break;
    default:
        throw std::runtime_error("unexpected yield fixture worker");
    }

    auto* const owner = TO_PTR(OSThread, self)->context;
    const auto sp = ctx->r29;
    require(owner && sp, "yield controller has no context or stack");
    const auto returned_to_owner = [&] {
        require(ultramodern::this_thread() == self && TO_PTR(OSThread, self)->context == owner &&
                ctx->r29 == sp && TO_PTR(OSThread, self)->queue == NULLPTR,
                "yield did not return to the unqueued caller on its own stack");
        require(!owner->running.tryWait(), "yield left a surplus resume credit");
    };
    const auto yield_and_return = [&] {
        osYieldThread_recomp(rdram, ctx);
        returned_to_owner();
    };
    const auto ready_head = [&] {
        return ultramodern::thread_queue_peek(rdram, ultramodern::running_queue);
    };
    for (int i = 0; i < 2; ++i) {
        yield_and_return();
        require(ultramodern::thread_queue_empty(rdram, ultramodern::running_queue),
                "isolated yield left a runnable entry");
    }
    osStartThread(rdram, thread_addr(6));
    for (int i = 0; i < 2; ++i) {
        yield_and_return();
        require(!lower_ran.load() && ready_head() == thread_addr(6) &&
                TO_PTR(OSThread, thread_addr(6))->queue == ultramodern::running_queue,
                "lower-only yield ran or lost the lower peer");
    }

    osCreateMesgQueue(rdram, yield_queue, yield_storage, 2);
    const auto* const queue = TO_PTR(OSMesgQueue, yield_queue);
    const auto park_receiver = [&](int id) {
        // A setup-only priority change lets the actual receiver run and block.
        osSetThreadPri(rdram, self, 20);
        osStartThread(rdram, thread_addr(id));
        osSetThreadPri(rdram, self, 35);
        require(queue->validCount == 0 && queue->blocked_on_recv == thread_addr(id) &&
                TO_PTR(OSThread, thread_addr(id))->queue == GET_MEMBER(OSMesgQueue, yield_queue, blocked_on_recv),
                "receiver did not park on the prepared message queue");
    };
    park_receiver(1);
    require(osSendMesg(rdram, yield_queue, 73, OS_MESG_NOBLOCK) == 0 &&
            queue->validCount == 1 && queue->blocked_on_recv == 0 &&
            ready_head() == thread_addr(1) && received_token.load() == 0,
            "equal peer ran early or was not ready at yield");
    yield_and_return();
    require(received_token.load() == 73 && queue->validCount == 0,
            "ready equal peer did not consume its token inside osYieldThread");

    osStartThread(rdram, thread_addr(2));
    osStartThread(rdram, thread_addr(3));
    require(fifo_count.load() == 0 && ready_head() == thread_addr(2), "equal FIFO setup failed");
    yield_and_return();
    require(fifo_count.load() == 2, "yield returned before both equal peers ran");

    // Stage a higher ready peer without invoking ordinary osStartThread preemption.
    ultramodern::schedule_running_thread(rdram, thread_addr(4));
    require(ready_head() == thread_addr(4) && !higher_ran.load(), "higher peer setup failed");
    yield_and_return();
    require(higher_ran.load(), "yield passed over the higher ready peer");

    park_receiver(5);
    ultramodern::enqueue_external_message(yield_queue, 91, false, false);
    require(queue->validCount == 0 && queue->blocked_on_recv == thread_addr(5),
            "external token entered the guest queue before yield");
    yield_and_return();
    require(received_token.load() == 91 && queue->validCount == 0 && queue->blocked_on_recv == 0,
            "yield did not drain the external token and run the newly ready equal peer");

    require(!lower_ran.load() && ready_head() == thread_addr(6), "lost the lower sentinel");
    osSetThreadPri(rdram, self, 5);
    require(lower_ran.load(), "normal preemption did not run the lower sentinel after demotion");
    osSetThreadPri(rdram, self, 35);
    osStartThread(rdram, thread_addr(7));
    osYieldThread_recomp(rdram, ctx);
    throw std::runtime_error("suspended yield returned normally during terminal shutdown");
}

// These workers use the same selected thread/message queue code as the player.
// Restart must reinsert the stopped waiter before choosing the saved queue's priority/FIFO head.
void restart_case(uint8_t* rdram, recomp_context* ctx) {
    const auto self = ultramodern::this_thread();
    const OSId id = osGetThreadId(rdram, self);
    if (id == 1 || id == 2) {
        const auto out = restart_output + id * 4;
        require(osRecvMesg(rdram, restart_queue, out, OS_MESG_BLOCK) == 0,
                "restarted receiver did not return successfully");
        require(*TO_PTR(OSMesg, out) == 100 + id, "receive waiter lost or stole the other token");
        restart_receives.fetch_add(1);
        return;
    }
    if (id == 3 || id == 4) {
        require(osSendMesg(rdram, restart_queue, 100 + id, OS_MESG_BLOCK) == 0,
                "restarted sender did not return successfully");
        restart_sends.fetch_add(1);
        return;
    }
    if (id == 5) {
        osStopThread(rdram, NULLPTR);
        require(TO_PTR(OSThread, self)->queue == NULLPTR, "self restart retained a queue entry");
        restart_done.store(true);
        return;
    }
    if (id == 6 || id == 7) {
        // Terminal cleanup must unwind a restarted receiver and the competing receiver without returning a token.
        osRecvMesg(rdram, restart_queue, restart_output + id * 4, OS_MESG_BLOCK);
        throw std::runtime_error("terminal receive returned without a message");
    }
    require(id == 0, "unexpected restart worker");
    const auto recv_queue = GET_MEMBER(OSMesgQueue, restart_queue, blocked_on_recv);
    const auto send_queue = GET_MEMBER(OSMesgQueue, restart_queue, blocked_on_send);
    const auto check_pair = [&](int32_t queue, int first, int second) {
        require(ultramodern::thread_queue_peek(rdram, queue) == thread_addr(first) &&
                TO_PTR(OSThread, thread_addr(first))->next == thread_addr(second) &&
                TO_PTR(OSThread, thread_addr(second))->next == NULLPTR &&
                TO_PTR(OSThread, thread_addr(first))->queue == queue &&
                TO_PTR(OSThread, thread_addr(second))->queue == queue,
                "restart lost, duplicated or reordered a message waiter");
    };
    osCreateMesgQueue(rdram, restart_queue, restart_storage, 1);
    osStartThread(rdram, thread_addr(1));
    osStartThread(rdram, thread_addr(2));
    check_pair(recv_queue, 1, 2);
    osStopThread(rdram, thread_addr(2));
    require(TO_PTR(OSThread, thread_addr(2))->state == OSThreadState::STOPPED &&
            ultramodern::thread_queue_peek(rdram, recv_queue) == thread_addr(1) &&
            TO_PTR(OSThread, thread_addr(1))->next == NULLPTR,
            "stop did not remove only the selected receiver");
    osStartThread(rdram, thread_addr(2)); // Existing old provider throws here.
    check_pair(recv_queue, 1, 2); // Higher existing waiter wakes, rechecks empty and rejoins ahead of lower waiter.
    require(osSendMesg(rdram, restart_queue, 101, OS_MESG_NOBLOCK) == 0 && restart_receives.load() == 1,
            "higher receiver did not consume the first token");
    require(osSendMesg(rdram, restart_queue, 102, OS_MESG_NOBLOCK) == 0 && restart_receives.load() == 2,
            "restarted receiver did not consume the second token");
    require(ultramodern::thread_queue_empty(rdram, recv_queue), "receive queue retained a completed waiter");

    require(osSendMesg(rdram, restart_queue, 99, OS_MESG_NOBLOCK) == 0, "send setup failed");
    osStartThread(rdram, thread_addr(3));
    osStartThread(rdram, thread_addr(4));
    check_pair(send_queue, 3, 4);
    osStopThread(rdram, thread_addr(4));
    osStartThread(rdram, thread_addr(4));
    check_pair(send_queue, 3, 4);
    for (const OSMesg expected : {OSMesg(99), OSMesg(103), OSMesg(104)}) {
        require(osRecvMesg(rdram, restart_queue, restart_output, OS_MESG_NOBLOCK) == 0 &&
                *TO_PTR(OSMesg, restart_output) == expected, "send waiter lost, duplicated or reordered a token");
    }
    require(restart_sends.load() == 2 && ultramodern::thread_queue_empty(rdram, send_queue),
            "send queue retained a completed waiter");

    osStartThread(rdram, thread_addr(5));
    require(TO_PTR(OSThread, thread_addr(5))->state == OSThreadState::STOPPED && !restart_done.load(),
            "self stop did not preserve stopped state");
    osStartThread(rdram, thread_addr(5));
    require(restart_done.load(), "self-stopped worker did not resume");
    osStartThread(rdram, thread_addr(6));
    osStartThread(rdram, thread_addr(7));
    check_pair(recv_queue, 6, 7);
    osStopThread(rdram, thread_addr(7));
    osStartThread(rdram, thread_addr(7));
    check_pair(recv_queue, 6, 7);
    restart_terminal_wait.store(true);
    ultramodern::wait_for_external_message(rdram);
    throw std::runtime_error("restart controller returned during terminal stop");
}

void guest_entry(uint8_t* rdram,recomp_context* ctx) {
    if (restart_waiters) { restart_case(rdram, ctx); return; }
    if (real_yield) {
        yield_case(rdram, ctx);
        return;
    }
    entries.fetch_add(1);
    if (inject_failure) throw std::runtime_error("Injected continuous guest failure");
    if (osGetThreadId(rdram,0)==workers-1) {
        if (external_wait) {
            entering_external_wait.store(true);
            ultramodern::wait_for_external_message(rdram);
            external_wait_returned.store(true);
            return;
        }
        while (true) {
            tooie::lifecycle::poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
}
void require(bool value,const char* message) { if (!value) throw std::runtime_error(message); }
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::string mode=argv[1];
    real_yield = mode == "real-yield";
    restart_waiters = mode == "restart-waiters";
    if (!real_yield && !restart_waiters && mode!="normal" && mode!="parked" && mode!="failure" && mode!="create-stop" && mode!="external-wait"
#ifndef TOOIE_BASELINE_LIFECYCLE_NO_TIMERS
        && mode!="timer-empty" && mode!="timer-long"
#endif
    ) return 2;
    inject_failure=mode=="failure";
    external_wait=mode=="external-wait";
    std::vector<uint8_t> memory(8*1024*1024);
    auto* rdram=memory.data();
#ifndef TOOIE_BASELINE_LIFECYCLE_NO_TIMERS
    if (mode=="timer-empty" || mode=="timer-long") {
        tooie::lifecycle::enable();
        ultramodern::init_timers(rdram);
        if (mode=="timer-long") {
            osCreateMesgQueue(rdram,int32_t(0x80003000),int32_t(0x80003100),4);
            osSetTimer(rdram,int32_t(0x80002000),100000000000ULL,0,int32_t(0x80003000),123);
        }
        // Let the producer enter its empty wait or multi-minute timed wait.
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        auto before=std::chrono::steady_clock::now();
        tooie::lifecycle::request_stop();
        tooie::lifecycle::stop_and_join_timer();
        auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-before);
        require(elapsed<std::chrono::seconds(1),"Timer stop failed to interrupt native wait");
        std::cout<<"PASS continuous lifecycle "<<mode<<": producer joined in "<<elapsed.count()<<"ms\n";
        return 0;
    }
#endif
    recomp::register_game({.rom_hash=0,.internal_name="TEST",.display_name="Continuous lifecycle test",.game_id=u8"continuous.test"});
    recomp::start_game(u8"continuous.test","");
    recomp::overlays::add_loaded_function(int32_t(entry),guest_entry);
    tooie::lifecycle::enable();
    ultramodern::init_thread_cleanup();
    std::exception_ptr test_failure;
    try {
    for (int i=0;i<workers;i++) {
        OSPri pri = 1;
        if (real_yield) {
            pri = 35;
            if (i == 4) pri = 50;
            if (i == 6) pri = 10;
        }
        if (restart_waiters) {
            pri = 10;
            if (i == 1 || i == 3 || i == 6) pri = 30;
            if (i == 2 || i == 4 || i == 5 || i == 7) pri = 20;
        }
        osCreateThread(rdram,int32_t(object_base+i*0x80),i,int32_t(entry),0,int32_t(0x80010000+i*0x100),pri);
    }
    if (restart_waiters) {
        osStartThread(rdram, thread_addr(0));
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        while (!restart_terminal_wait.load() && !tooie::lifecycle::stopping() &&
               std::chrono::steady_clock::now() < deadline)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        if (auto failure = tooie::lifecycle::failure()) std::rethrow_exception(failure);
        require(restart_terminal_wait.load(), "restart cases did not reach terminal cleanup");
    } else if (real_yield) {
        osStartThread(rdram, thread_addr(0));
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
        while (!terminal_peer_running.load() && !tooie::lifecycle::stopping() &&
               std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if (auto failure = tooie::lifecycle::failure()) std::rethrow_exception(failure);
        require(terminal_peer_running.load(), "yield did not reach the parked terminal case");
    } else if (mode=="normal" || external_wait) {
        // Original libultra preserves insertion order among equal priorities.
        // Start worker0 directly; the final queued worker39 is the poller.
        for (int i=1;i<workers;i++) ultramodern::schedule_running_thread(rdram,int32_t(object_base+i*0x80));
        osStartThread(rdram,int32_t(object_base));
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while ((entries.load()!=workers || (external_wait && !entering_external_wait.load()))
               && std::chrono::steady_clock::now()<deadline)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        require(entries.load()==workers,"Natural scheduler chain did not run every worker");
        if (external_wait) require(entering_external_wait.load(),"External wait call was not reached");
    } else if (inject_failure) {
        osStartThread(rdram,int32_t(object_base));
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        while (!tooie::lifecycle::stopping() && std::chrono::steady_clock::now()<deadline)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        require(bool(tooie::lifecycle::failure()),"Guest exception escaped or was lost");
    }
    tooie::lifecycle::request_stop();
    if (mode=="create-stop") {
        bool rejected=false;
        try { osCreateThread(rdram,int32_t(object_base+workers*0x80),workers,int32_t(entry),0,int32_t(0x80020000),1); }
        catch (const ultramodern::thread_terminated&) { rejected=true; }
        require(rejected,"Worker creation after shutdown admission close was accepted");
    }
    } catch (...) { test_failure=std::current_exception(); }
    // Even a failed assertion must close the real native resources it created.
    tooie::lifecycle::request_stop();
    if (!tooie::lifecycle::wait_for_producers(std::chrono::seconds(3))) {
        std::cerr<<"FAIL: Guest producers did not unwind; memory retained until process exit\n";
        if (external_wait) std::cerr<<"external-wait enter="<<entering_external_wait.load()
            <<" return="<<external_wait_returned.load()<<" failure="<<bool(tooie::lifecycle::failure())
            <<" producers="<<tooie::lifecycle::counts().producers<<" entries="<<entries.load()
            <<" test_failure="<<bool(test_failure)<<"\n";
        std::_Exit(70);
    }
    exited.store(true);
    ultramodern::join_thread_cleaner_thread();
    bool active_retained=recomp::current_game_id()==u8"continuous.test";
    ultramodern::quit();
    auto counts=tooie::lifecycle::counts();
    if (test_failure) {
        try { std::rethrow_exception(test_failure); }
        catch (const std::exception& error) { std::cerr<<"FAIL after safe cleanup: "<<error.what()<<"\n"; }
        return 1;
    }
    require(active_retained,"Active game reset before native worker joins");
    require(counts.created==workers && counts.producers==0 && counts.enqueued==workers && counts.deleted==workers,
            "Scalable lifecycle did not reclaim every worker exactly once");
    require(inject_failure==bool(tooie::lifecycle::failure()),"Unexpected exception status");
    if (external_wait) {
        require(entering_external_wait.load() && !external_wait_returned.load(),"Empty external wait returned normally");
        std::cout<<"external-wait enter=1 return=0 failure=0 producers="<<counts.producers<<"\n";
    }
    std::cout<<"PASS continuous lifecycle "<<mode<<": created="<<counts.created<<" enqueued="<<counts.enqueued
             <<" deleted="<<counts.deleted<<" entries="<<entries.load()<<"\n";
}
